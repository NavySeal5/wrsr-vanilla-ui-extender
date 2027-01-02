// Copyright (C) 2026 NavySeal5
// SPDX-License-Identifier: GPL-3.0-only
#include <windows.h>
#include <bcrypt.h>
#include <cstdio>
#include <cmath>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <tuple>
#include <vector>
#include "tesmio_api.h"
#include "grml_chain.hpp"
#include "version.h"
#include "panels/places.h"
#include "topbar/speed.h"
struct ListSite {
    void* entry;
    unsigned heading,call;
    unsigned char length,bytes[23];
};
static_assert(sizeof(ListSite)==40);
extern "C" {
    extern const ListSite listSites[71];
    void* listResume[std::size(listSites)]{};
    void* sectionResume[4]{};
    void officesVisible();
    void maintenanceVisible();
    void garbageVisible();
    void vehiclesVisible();
}
namespace {
using namespace menu;
constexpr size_t worldRva=0xA1EF20;
Registry registry;
Sidebar sidebar;
thread_local Hover sidebarHover;
const TsmHost* host;
bool verboseLogging{};
void readLogSetting(){
    // TsmPluginInit checks the host table through provide, which follows configString.
    // Read the full value so that an invalid value such as "1x" cannot enable the log.
    char value[64]="0";
    if(host->configString)
        host->configString("plugins\\VanillaUIExtender.ini","Logging","VerboseLogging",value,sizeof value,"0");
    verboseLogging=!strcmp(value,"1");
    if(!verboseLogging&&strcmp(value,"0"))
        host->log("Vanilla UI Extender invalid VerboseLogging=\"%s\". Using VerboseLogging=0.",value);
    else host->log("Vanilla UI Extender VerboseLogging=%d",int(verboseLogging));
}
inline unsigned char* engine;
// A part of the extender cannot start. Defined in problems.inl.
void selfProblem(const wchar_t* reason,const void* site=nullptr);
inline bool matches(void* module,const char* expected) {
    wchar_t path[MAX_PATH];
    DWORD size=GetModuleFileNameW(static_cast<HMODULE>(module),path,MAX_PATH);
    if(!size||size>=MAX_PATH)return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                            nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
    bool ok=!BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)&&
            !BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0);
    unsigned char buf[16384],digest[32];DWORD got;
    while(ok) {
        ok=ReadFile(file,buf,sizeof(buf),&got,nullptr)!=0;
        if(!ok||!got)break;
        ok=!BCryptHashData(hash,buf,got,0);
    }
    ok=ok&&!BCryptFinishHash(hash,digest,32,0);
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(file);
    if(!ok)return false;
    char text[65]{};
    for(int i=0;i<32;++i)std::snprintf(text+i*2,3,"%02x",digest[i]);
    return !std::strcmp(text,expected);
}
inline bool known(void* target,const char* name) {
    HMODULE mod=nullptr;wchar_t path[MAX_PATH]{};
    MEMORY_BASIC_INFORMATION m{};
    if(!target||!VirtualQuery(target,&m,sizeof(m))||m.Type!=MEM_IMAGE||
       !(m.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))||
       !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          reinterpret_cast<LPCWSTR>(target),&mod)||!GetModuleFileNameW(mod,path,MAX_PATH))return false;
    host->log("Vanilla UI Extender %s chains to %ls at %p",name,path,target);return true;
}
inline bool bind(void* module,const char* symbol,size_t rva) {
    return reinterpret_cast<unsigned char*>(GetProcAddress(static_cast<HMODULE>(module),symbol))==engine+rva;
}

inline bool hook(const char* symbol,size_t rva,size_t slot,void* fn,void** original,const char* label){
    void** p=host->findIatSlot(host->exeModule,"C3DDLL64.dll",symbol);
    return bind(engine,symbol,rva)&&p==reinterpret_cast<void**>(host->exeBase+slot)&&
        known(*p,label)&&host->patchIat(host->exeModule,"C3DDLL64.dll",symbol,fn,original,label);
}
bool readField(uintptr_t address,void* dest,size_t size){
    __try{
        std::memcpy(dest,reinterpret_cast<const void*>(address),size);
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
void* originalDraw=nullptr;
using Root=float(*)(float);
Root previousRoot=nullptr;
// The menu record whose group of choices is open, or null.
Item* openItem(){
    Item* item=nullptr;Tool* tool=nullptr;
    if(!readField(reinterpret_cast<uintptr_t>(host->exeBase+worldRva)+0xc988,&item,sizeof item)||!item||
       !readField(reinterpret_cast<uintptr_t>(item),&tool,sizeof tool))return nullptr;
    return item;
}
// The tool on the button of the open group, or null.
const Tool* openGroup(){
    auto item=openItem();
    return item?item->tool:nullptr;
}
// The group builder divides the number of choices by this value to get the columns.
float groupRoot(float choiceCount){
    auto open=openGroup();
    registry.beginGroup(open,choiceCount);
    int rows=registry.groupRows(open,choiceCount);
    return rows?float(rows):previousRoot(choiceCount);
}
void* previousText=nullptr;
wchar_t* sectionText(void* language,int id){
    auto action=sidebar.find(id);

    if(action)return action->title;
    if(id>=categoryBase&&id<categoryBase+registry.customCount)return registry.custom[id-categoryBase].title;
    if(registry.sealed&&id>=titleBase&&size_t(id-titleBase)<registry.buttons.size()){
        auto& button=registry.buttons[id-titleBase];
        if(!button.nativeTitle)return button.title;
    }
    return reinterpret_cast<decltype(&sectionText)>(previousText)(language,id);
}
using Finish=void(*)(void*);
Finish previousFinish;
void clearRepublicUi();
struct MenuListeners {
    struct Listener {char id[64];void (*callback)(void*);void* data;} listeners[32]{};
    int count{};
    bool add(const char* id,void (*callback)(void*),void* data){
        if(!id||!*id||strnlen(id,64)==64||!callback||count==int(std::size(listeners))||registry.sealed)return false;
        for(int i=0;i<count;++i)if(!strcmp(listeners[i].id,id))return false;
        auto& listener=listeners[count++];
        strcpy_s(listener.id,id);
        listener.callback=callback;
        listener.data=data;
        return true;
    }
    void notify(){
        const auto serial=registry.menuSerial;
        for(int i=0;i<count&&serial==registry.menuSerial;++i){
            auto& listener=listeners[i];
            callbacks::click(listener.id,listener.callback,listener.data);
        }
    }
};
struct RepublicEvents : MenuListeners {
    bool inRepublic{};
    void change(bool loading){
        // The game rebuilds the construction menu on direct loads. The main
        // menu builder runs every frame, so dispatch only on the first frame.
        if(!loading&&!inRepublic)return;
        clearRepublicUi();
        if(!loading)registry.resetMenu();
        inRepublic=loading;
        notify();
    }
} republic;
struct RebuildEvents : MenuListeners {
    bool running{},again{};
    void publish(){
        // A callback can start a new load. Deliver only the newest completed
        // menu after it returns. Bound the retry if it starts a load every time.
        if(running){again=true;return;}
        running=true;
        again=false;
        notify();
        if(again&&republic.inRepublic){
            again=false;
            notify();
            if(again)host->log("Vanilla UI Extender stopped repeated menu rebuild notifications.");
        }
        running=false;
    }
} menuListeners;
DestroyItem itemDestructor(){
    // The game calls this after the append at 0x552D8. It frees the choices vector.
    auto code=host->exeBase+0x910c0;
    constexpr char signature[]="\x40\x53\x48\x83\xec\x20\x48\x8b\xd9\x48\x8b\x49\x08\x48\x85\xc9"
        "\x74\x24\x48\x8b\x53\x18\x41\xb8\x08\x00\x00\x00\x48\x2b\xd1\x48\xc1\xfa\x03"
        "\xe8\xa8\x09\xf7\xff\x33\xc0\x48\x89\x43\x08\x48\x89\x43\x10\x48\x89\x43\x18\x48\x83\xc4\x20\x5b\xc3";
    return !memcmp(code,signature,sizeof signature-1)?reinterpret_cast<DestroyItem>(code):nullptr;
}
bool categoryList(void* world,List& categories){
    auto base=host->exeBase;
    if(world!=base+worldRva||
       !readField(reinterpret_cast<uintptr_t>(world)+0xc968,&categories,sizeof categories)||
       !categories.begin||categories.begin%8||categories.end<=categories.begin||
       categories.end>categories.limit||(categories.end-categories.begin)%0xb0||
       categories.end-categories.begin>128*0xb0||
       !host->readablePtr(reinterpret_cast<void*>(categories.begin),categories.end-categories.begin)){
        host->log("Vanilla UI Extender invalid category list. Skipped menu extensions.");return false;
    }
    return true;
}
void extend(void* world){
    registry.beginMenu();
    auto base=host->exeBase;
    List categories{};
    if(!categoryList(world,categories))return;
    auto readable=[](List v,size_t stride){
        return v.begin&&v.end>v.begin&&v.end<=v.limit&&v.end-v.begin<=maxCategoryItems*stride&&
               host->readablePtr(reinterpret_cast<void*>(v.begin),v.end-v.begin);
    };
    int total=0;
    for(auto at=categories.begin;at<categories.end;at+=0xb0){
        auto key=reinterpret_cast<const char*>(at);
        if(!memchr(key,0,64))continue;
        auto category=lookup(key);
        if(!category)continue;
        int expected=registry.buttonsIn(*category);
        int hidden=registry.hiddenIn(*category);
        if(!expected&&!hidden)continue;
        auto& items=*reinterpret_cast<List*>(at+0x50);
        auto& titles=*reinterpret_cast<List*>(at+0x68);
        auto& ends=*reinterpret_cast<List*>(at+0x80);
        if(!readable(items,sizeof(Item))||!readable(titles,4)||!readable(ends,4)){
            host->log("Vanilla UI Extender unreadable or empty menu %s. Skipped.",key);continue;
        }
        if(expected){
            int added=registry.apply(*category,items,titles,ends,reinterpret_cast<Append>(base+0xa62a0),
                                     reinterpret_cast<Bind>(base+0x54df0),reinterpret_cast<PushInt>(base+0x20d70));
            if(added<0)host->log("Vanilla UI Extender skipped %s. Check the layout and the limit of %d items per category.",key,maxCategoryItems);
            else {
                if(verboseLogging||added!=expected)
                    host->log("Vanilla UI Extender %s inserted %d of %d buttons",key,added,expected);
                total+=added;
            }
        }
        if(hidden){
            int removed=registry.hide(*category,items,titles,ends,itemDestructor(),[](const char* name,const char* id){
                host->log("Vanilla UI Extender replacement %s in %s is unavailable or busy. Kept native buttons.",id,name);
            });
            if(removed==-2)continue;
            if(removed<0)host->log("Vanilla UI Extender invalid layout or item destructor for %s. No button is hidden.",key);
            else if(verboseLogging||removed!=hidden)
                host->log("Vanilla UI Extender hid %d of %d native buttons in %s",removed,hidden,key);
        }
    }
    if(registry.customCount){
        auto live=reinterpret_cast<List*>(base+worldRva+0xc968);
        if(memcmp(live,&categories,sizeof categories)||
           *reinterpret_cast<void**>(base+worldRva+0xc980)||
           *reinterpret_cast<void**>(base+worldRva+0xc988)){
            host->log("Vanilla UI Extender skipped new categories. The category list is in use.");
            return;
        }
        Builders builders{reinterpret_cast<Create>(base+0x90fd0),reinterpret_cast<Destroy>(base+0x91010),
            reinterpret_cast<PushCategory>(base+0xa6160),reinterpret_cast<Initialize>(base+0x54f20),
            reinterpret_cast<Append>(base+0xa62a0),reinterpret_cast<Bind>(base+0x54df0),
            reinterpret_cast<PushInt>(base+0x20d70)};
        int added=appendCategories(registry,*live,builders);
        if(added<0)host->log("Vanilla UI Extender skipped new categories. Check the last editor slot and capacity.");
        else {
            total+=added;
            if(verboseLogging)host->log("Vanilla UI Extender inserted %d buttons in new categories",added);
        }
    }
    if(total!=int(registry.buttons.size()))host->log("Vanilla UI Extender applied %d of %zu requests. Check available categories and sections.",total,registry.buttons.size());
}
// A choice array can cross a page boundary. Check each region without changing its protection.
bool writableChoices(uintptr_t at,size_t size){
    if(!at||!size||size>UINTPTR_MAX-at)return false;
    const auto end=at+size;
    while(at<end){
        MEMORY_BASIC_INFORMATION m{};
        if(!VirtualQuery(reinterpret_cast<const void*>(at),&m,sizeof m)||m.State!=MEM_COMMIT||
           (m.Protect&PAGE_GUARD)||!(m.Protect&(PAGE_READWRITE|PAGE_WRITECOPY|
                                                 PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return false;
        const auto next=reinterpret_cast<uintptr_t>(m.BaseAddress)+m.RegionSize;
        if(next<=at)return false;
        at=next;
    }
    return true;
}
void filterBuildings(void* world){
    List categories{};
    if(registry.exclusions.empty()||!categoryList(world,categories))return;
    auto readable=[](uintptr_t at,size_t size){
        return host->readablePtr(reinterpret_cast<void*>(at),size);
    };
    bool unreadable=false;
    auto asset=[&](Tool* tool,char (&id)[128]){
        uintptr_t def{};
        if(!readField(reinterpret_cast<uintptr_t>(tool)+0x48,&def,sizeof def)||
           (def&&(!readField(def,id,sizeof id)||!memchr(id,0,sizeof id)))){
            unreadable=true;
            return false;
        }
        return def!=0;
    };
    for(auto at=categories.begin;at<categories.end;at+=0xb0){
        auto key=reinterpret_cast<const char*>(at);
        auto category=memchr(key,0,64)?lookup(key):nullptr;
        if(!category||!registry.filters(*category))continue;
        auto list=*reinterpret_cast<const List*>(at+0x50);
        if(!list.begin||list.begin%8||list.end<=list.begin||list.end>list.limit||
           (list.end-list.begin)%sizeof(Item)||list.end-list.begin>maxCategoryItems*sizeof(Item)||
           !readable(list.begin,list.end-list.begin)){
            registry.filterFailed(*category);
            host->log("Vanilla UI Extender invalid building list in %s. Skipped.",key);
            continue;
        }
        unreadable=false;
        int removed=0,invalid=0;
        for(auto pos=list.begin;pos<list.end;pos+=sizeof(Item)){
            int result=registry.filterChoices(*category,*reinterpret_cast<Item*>(pos),readable,writableChoices,asset);
            if(result<0)++invalid;
            else removed+=result;
        }
        if(invalid||unreadable)registry.filterFailed(*category);
        host->log("Vanilla UI Extender hid %d building choices in %s. Invalid groups skipped: %d",removed,key,invalid);
    }
}
namespace nativeChoices {void rebuild(void*); bool verified();}
namespace nativeTools {void rebuild(void*); void notify(bool); extern bool inAction;}
namespace menuResults {void complete(void*);}
void finishMenu(void* world){
    if(world!=host->exeBase+worldRva){previousFinish(world);return;}
    registry.seal();
    const auto prior=registry.menuSerial;
    republic.change(true);
    if(prior!=registry.menuSerial){previousFinish(world);return;}
    extend(world);
    const auto serial=registry.menuSerial;
    previousFinish(world);
    if(serial!=registry.menuSerial)return;
    filterBuildings(world);
    nativeChoices::rebuild(world);
    nativeTools::rebuild(world);
    menuResults::complete(world);
    menuListeners.publish();
}
// A jump to fn near an E8 call at site. delta is the new operand of the call.
bool makeRelay(unsigned char* site,const void* fn,LONG& delta){
    auto relay=host->allocNear(site,14);
    if(!relay)return false;
    auto distance=reinterpret_cast<intptr_t>(relay)-reinterpret_cast<intptr_t>(site+5);
    if(distance<INT32_MIN||distance>INT32_MAX)return false;
    memcpy(relay,"\xff\x25\x00\x00\x00\x00",6);
    memcpy(relay+6,&fn,sizeof fn);
    DWORD ignored;
    delta=LONG(distance);
    return VirtualProtect(relay,14,PAGE_EXECUTE_READ,&ignored)&&
           FlushInstructionCache(GetCurrentProcess(),relay,14);
}
bool installRelay(unsigned char* site,Finish fn,LONG old){
    LONG delta;
    DWORD ignored,protection;
    if(!makeRelay(site,reinterpret_cast<const void*>(fn),delta)||
       !VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&protection))return false;

    bool ok=site[0]==0xe8&&InterlockedCompareExchange(reinterpret_cast<LONG*>(site+1),delta,old)==old;
    VirtualProtect(site,5,protection,&ignored);
    FlushInstructionCache(GetCurrentProcess(),site,5);
    return ok;
}
bool routeBuilder(unsigned char* site,Finish fn,Finish& previous,const char* label){
    if(!host->allocNear||site[0]!=0xe8||reinterpret_cast<uintptr_t>(site+1)%4)return false;
    LONG old;
    memcpy(&old,site+1,4);
    auto target=reinterpret_cast<void*>(reinterpret_cast<intptr_t>(site+5)+old);
    if(!known(target,label))return false;
    previous=reinterpret_cast<Finish>(target);
    return installRelay(site,fn,old);
}
// Change an E8 call whose operand is not aligned. An atomic exchange is not possible, thus
// use this only during startup. previous gets the current target of the call.
template<class Fn>
bool routeStartupCall(unsigned char* site,Fn fn,Fn& previous,const char* label){
    if(!host->allocNear||site[0]!=0xe8)return false;
    LONG old,delta;
    memcpy(&old,site+1,4);
    auto target=reinterpret_cast<void*>(reinterpret_cast<intptr_t>(site+5)+old);
    if(!known(target,label))return false;
    previous=reinterpret_cast<Fn>(target);
    DWORD ignored,protection;
    if(!makeRelay(site,reinterpret_cast<const void*>(fn),delta)||
       !VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&protection))return false;
    bool ok=site[0]==0xe8&&!memcmp(site+1,&old,4);
    if(ok)memcpy(site+1,&delta,4);
    VirtualProtect(site,5,protection,&ignored);
    FlushInstructionCache(GetCurrentProcess(),site,5);
    return ok;
}
// The call of sqrtf in the group builder.
bool installGroupColumns(){
    auto base=host->exeBase;
    return !memcmp(base+0x9bb6c,"\xf3\x0f\x58\x05",4)&&
           !memcmp(base+0x9bb79,"\xf3\x0f\x2c\xc0\x48\x63\xc8",7)&&
           routeStartupCall<Root>(base+0x9bb74,groupRoot,previousRoot,"menu group columns");
}
// The final call of the native menu builder follows the last section end.
// Redirect only this call. Preserve a previous module's E8 destination.
bool installFinish(){
    auto site=host->exeBase+0x90fa7;
    if(!host->allocNear||site[0]!=0xe8||memcmp(site-8,"\x48\x8b\x8c\x24\x50\xac\x00\x00",8)||
       memcmp(site+5,"\x48\x8b\x8c\x24\x28\xac\x00\x00",8))return false;
    return routeBuilder(site,finishMenu,previousFinish,"menu completion");
}
Finish previousConstruction{};
// Only the thread that entered the menu draw can reuse its page checks.
struct TexturePages {
    uint64_t serial{};
    uintptr_t pages[32]{};
};
thread_local TexturePages texturePages;
thread_local bool drawingConstruction{};
bool processingConstruction{};
void drawConstruction(void* world){
    if(world!=host->exeBase+worldRva||processingConstruction){
        texturePages={};
        previousConstruction(world);
        texturePages={};
        return;
    }
    registry.cancelDraw();
    const auto serial=registry.menuSerial;
    processingConstruction=true;
    struct EndDraw {~EndDraw(){drawingConstruction=processingConstruction=false;}} endDraw;
    nativeTools::notify(true);
    if(serial!=registry.menuSerial)return;
    texturePages={serial};
    drawingConstruction=true;
    previousConstruction(world);
    drawingConstruction=false;
    if(serial!=registry.menuSerial){
        registry.cancelDraw();
        return;
    }
    // Both native choice loops have returned. No loop can use an old count
    // with the choices of a group that the callback opens.
    auto& selected=*reinterpret_cast<Tool**>(host->exeBase+worldRva+0xd4c8);
    nativeTools::inAction=true;
    const bool close=registry.finishClick(selected,openItem);
    nativeTools::inAction=false;
    if(serial!=registry.menuSerial)return;
    if(close)host->exeBase[worldRva+0xc9a4]=0;
    nativeTools::notify(false);
}
bool installConstruction(){
    // The game calls the construction menu at 0x94020 with the world in RCX.
    auto site=host->exeBase+0x33a5c2;
    return !memcmp(site-3,"\x49\x8b\xce",3)&&
           !memcmp(site+5,"\x41\x80\xbe\xea\x0f\x00\x00\x00",8)&&
           routeStartupCall<Finish>(site,drawConstruction,previousConstruction,"construction menu draw");
}
namespace nativeControl {bool draw(Draw,void*,Tool*,Tool**,float,float,float,int,bool,bool);}
bool drawItem(void* world,Tool* tool,Tool** hover,float x,float y,float scale,int state,bool inputEnabled,bool detail){
    const bool menu=world==host->exeBase+worldRva;
    auto& selected=*reinterpret_cast<Tool**>(host->exeBase+worldRva+0xd4c8);
    bool inGroup=false;
    Tool* before=nullptr;
    if(menu){
        inGroup=registry.takeGroupDraw();
        // Only choices of the open group move. A group that opens up starts below this height.
        float edge=0;
        if(inGroup&&readField(reinterpret_cast<uintptr_t>(world)+0xc990,&edge,sizeof edge))
            tool=registry.placedChoice(tool,openGroup(),y<edge);
        before=selected;
        if(!inGroup){
            tool=registry.buttonFace(tool,openItem);
            registry.updateIcon(tool);
        }
    }
    auto draw=reinterpret_cast<Draw>(originalDraw);
    if(!menu)return draw(world,tool,hover,x,y,scale,state,inputEnabled,detail);
    bool clicked=nativeControl::draw(draw,world,tool,hover,x,y,scale,state,inputEnabled,detail);
    return registry.dispatch(tool,selected,clicked,inGroup,before);
}
bool verifiedModules(){
    engine=static_cast<unsigned char*>(host->engineModule);
    if(host->exeSize<0xA9EF90||!matches(host->exeModule,"3eb4649c01c6a4e01f86ace3bd8135d6359ec3774cf93e17ab69c0f1b65e6d28")
       ||!matches(engine,"3cda80ab81ba3f30acfb972c3c71caf460fdc618548f9f87e88d0aab2b96fa26"))return false;
    return true;
}
#include "icons.inl"
bool finishReady(){
    static const bool ready=verifiedModules()&&installFinish();
    return ready;
}
bool installText(){
    if(!verifiedModules())return false;
    return hook("?GetString@C3D_LANGUAGE@@QEAAPEA_WH@Z",0x97ff0,0x8b1930,
                   reinterpret_cast<void*>(sectionText),&previousText,"Vanilla UI Extender section title");
 }
bool ensureText(){
    static const bool ready=installText();
    return ready;
}
#include "construction/preview.inl"
namespace nativeControl {bool checkTextures{};}
bool install(){
    if(!ensureText())return false;
    auto base=host->exeBase;
    static constexpr unsigned char bindBytes[]={0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x18,0x49,0x89,0x6b,0x20,0x49,0x89,0x53,0x10};
    static constexpr unsigned char drawBytes[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
    auto fail=[&](unsigned rva){
        host->log("Vanilla UI Extender construction menu check failed at RVA %X (first byte %02X)",rva,unsigned(base[rva]));
        return false;
    };
    if(!host->installInlineHook)return fail(0x3a15a0);
    if(std::memcmp(base+0x20d70,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x41\x08\x48\x8b\xfa",17))return fail(0x20d70);
    if(std::memcmp(base+0x9afc4,"\xe8\xd7\x65\x30\x00",5))return fail(0x9afc4);
    if(std::memcmp(base+0xa62a0,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x8b\xfa",16))return fail(0xa62a0);
    if(std::memcmp(base+0x54df0,bindBytes,sizeof bindBytes))return fail(0x54df0);
    auto site=base+0x3a15a0;
    unsigned char actual[sizeof drawBytes];
    memcpy(actual,site,sizeof actual);
    size_t length=sizeof actual;
    if(memcmp(actual,drawBytes,length)){
        void* target=nullptr;
        if(!memcmp(actual,"\xff\x25\0\0\0\0",6)){
            length=14;
            size_t i=length;
            while(i<sizeof actual&&actual[i]==0x90)++i;
            if(memcmp(actual+i,drawBytes+i,sizeof actual-i))return fail(0x3a15a0);
            memcpy(&target,actual+6,sizeof target);
        }else if(grml_chain::bridge(reinterpret_cast<const void*>(host->installInlineHook))){
            target=grml_chain::destination(site,actual,drawBytes);
        }
        if(!target||target==reinterpret_cast<void*>(drawItem)||!known(target,"menu selection"))return fail(0x3a15a0);
    }
    if(!finishReady())return fail(0x90fa7);
    if(!installConstruction())return fail(0x33a5c2);
    if(!host->installInlineHook(site,reinterpret_cast<void*>(drawItem),&originalDraw,
                actual,length,"Vanilla UI Extender menu selection"))return fail(0x3a15a0);
    nativeControl::checkTextures=!memcmp(base+0x3a165c,"\x45\x38\xa6\xb5\x02\x00\x00\x74\x09",9)&&
        !memcmp(base+0x3a166e,"\x49\x8b\x4e\x58\x48\x8b\x01\xff\x50\x70",10);
    if(!nativeControl::checkTextures)host->log("Vanilla UI Extender texture check disabled. Tool draw differs.");
    if(!preview::install())host->log("Vanilla UI Extender network model check disabled. Check game bindings and other hooks.");
    return true;
}
using Press=bool(*)(void*);
using Text=wchar_t*(*)(void*,int);
void* originalTabs=nullptr;
// Keep the live IAT slots. Plugins that load later can wrap these functions.
struct Chain {
    void** slot{};
    void* last{};
    const char* label{};
    bool resolve(const char* name,size_t rva,size_t offset,const char* description){
        label=description;
        slot=host->findIatSlot(host->exeModule,"C3DDLL64.dll",name);
        return bind(engine,name,rva)&&slot==reinterpret_cast<void**>(host->exeBase+offset)&&get();
    }
    void* get(){
        auto target=*slot;
        if(target!=last){
            if(!known(target,label))return nullptr;
            last=target;
        }
        return target;
    }
};
Chain textChain,pressChain,consumeChain;
wchar_t* sidebarTitle(void* language,int id){
    auto text=reinterpret_cast<Text>(textChain.get());
    auto result=text?text(language,id):nullptr;
    sidebarHover.current=sidebar.find(id);
    static wchar_t empty[]=L"";
    if(sidebarHover.current)return sidebarHover.current->title;
    return result?result:empty;
}
bool sidebarPress(void* input){
    auto press=reinterpret_cast<Press>(pressChain.get());
    bool pressed=press&&press(input);
    if(!sidebarHover.current)return pressed;
    auto consume=reinterpret_cast<Press>(consumeChain.get());
    if(!consume){sidebarHover.current=nullptr;return false;}
    return sidebarHover.press(pressed,host->exeBase[worldRva+0xff3]!=0,input,consume);
}
// During loader startup change only the RIP-relative slot of a verified
// indirect call. Leave the import table and all other callers untouched.
bool routeSidebarCall(unsigned char* site,void** expected,void* fn){
    if(site[0]!=0xff||site[1]!=0x15)return false;
    int32_t old;
    memcpy(&old,site+2,sizeof old);
    if(site+6+old!=reinterpret_cast<unsigned char*>(expected))return false;
    auto slot=host->allocNear(site,sizeof fn);
    if(!slot)return false;
    auto delta=reinterpret_cast<intptr_t>(slot)-reinterpret_cast<intptr_t>(site+6);
    if(delta<INT32_MIN||delta>INT32_MAX)return false;
    int32_t disp=int32_t(delta);
    memcpy(slot,&fn,sizeof fn);
    DWORD previous,ignored;
    if(!VirtualProtect(slot,sizeof fn,PAGE_READONLY,&ignored)||
       !VirtualProtect(site,6,PAGE_EXECUTE_READWRITE,&previous))return false;
    bool ok=site[0]==0xff&&site[1]==0x15&&!memcmp(site+2,&old,sizeof old);
    if(ok)memcpy(site+2,&disp,sizeof disp);
    VirtualProtect(site,6,previous,&ignored);
    FlushInstructionCache(GetCurrentProcess(),site,6);
    return ok;
}
void buildTabs(void* world){
    reinterpret_cast<void(*)(void*)>(originalTabs)(world);
    auto base=host->exeBase;
    if(world!=base+worldRva)return;
    auto& list=*reinterpret_cast<List*>(base+worldRva+0xc6a8);
    if(list.end<=list.begin||list.end-list.begin>128*sizeof(Tab)||
       !host->readablePtr(reinterpret_cast<void*>(list.begin),list.end-list.begin)){
        host->log("Vanilla UI Extender skipped unreadable sidebar");return;
    }
    // An open panel holds a pointer into the list, so the list must not move. A second load from
    // the Settings panel does this. The game keeps the capacity, thus the buttons have room.
    bool fixed=*reinterpret_cast<void**>(base+worldRva+0xc6f0)!=nullptr;
    int added=sidebar.append(list,reinterpret_cast<PushTab>(base+0x46dc10),fixed);
    if(added==-2){
        host->log("Vanilla UI Extender skipped sidebar. A panel is open and the list has no room.");return;
    }
    if(added<0){
        host->log("Vanilla UI Extender skipped sidebar. The list is invalid or full.");return;
    }
    const int expected=sidebar.enabledCount();
    if(verboseLogging||added!=expected)
        host->log("Vanilla UI Extender sidebar inserted %d of %d actions",added,expected);
}
bool installSidebar(){
    if(!ensureText()||!host->installInlineHook)return false;
    auto b=host->exeBase;
    static constexpr unsigned char prologue[]={0x48,0x8b,0xc4,0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8d,0x68,0xc8};
    if(memcmp(b+0x303850,prologue,sizeof prologue)||
       memcmp(b+0x46dc10,"\x40\x57\x48\x83\xec\x30\x48\xc7\x44\x24\x20\xfe\xff\xff\xff",15)||
       memcmp(b+0x33e383,"\xff\x15\xa7\x35\x57\x00",6)||
       memcmp(b+0x33e3db,"\xff\x15\x77\x35\x57\x00\x84\xc0",8)||
       memcmp(b+0x33e3e9,"\x41\x80\xbe\xf3\x0f\x00\x00\x00",8))return false;
    if(!host->allocNear||
       !textChain.resolve("?GetString@C3D_LANGUAGE@@QEAAPEA_WH@Z",0x97ff0,0x8b1930,"sidebar text")||
       !pressChain.resolve("?GetMouseLeftPress@C3D_INPUT@@QEAA_NXZ",0x4d410,0x8b1958,"sidebar press")||
       !consumeChain.resolve("?GetMouseLeftPressAOff@C3D_INPUT@@QEAA_NXZ",0x4d530,0x8b1950,"sidebar consume")||
       !routeSidebarCall(b+0x33e383,textChain.slot,reinterpret_cast<void*>(sidebarTitle))||
       !routeSidebarCall(b+0x33e3db,pressChain.slot,reinterpret_cast<void*>(sidebarPress)))return false;
    return host->installInlineHook(b+0x303850,reinterpret_cast<void*>(buildTabs),&originalTabs,
                                   prologue,sizeof prologue,"Vanilla UI Extender sidebar builder")!=0;
}
int registerSidebarAction(const TsmSidebarAction* action){
    if(!sidebar.add(action)){
        host->log("Vanilla UI Extender rejected invalid, duplicate or late sidebar action");return 0;
    }
    static const bool ready=installSidebar();
    if(!ready){
        --sidebar.count;
        host->log("Vanilla UI Extender sidebar unavailable. Check game bindings and other hooks.");
        selfProblem(L"Buttons in the left sidebar are off. The game version or another mod does not match.");
        return 0;
    }
    if(!iconReady(action->id,L"maintab")){
        --sidebar.count;return 0;
    }
    if(verboseLogging)host->log("Vanilla UI Extender accepted sidebar action %s",action->id);
    return 1;
}
bool categoryReady(const char* key){
    auto b=host->exeBase;
    if(memcmp(b+0x90fd0,"\x33\xc0\x48\x89\x41\x50\x48\x89\x41\x58\x48\x89\x41\x60",14)||
       memcmp(b+0x91010,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x33\xff",15)||
       memcmp(b+0xa6160,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x8b\xfa",16)||
       memcmp(b+0x54f20,"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18\x57\x48\x81\xec\x50\x01",16)){
        host->log("Vanilla UI Extender category bindings changed. Skipped %s",key);
        selfProblem(L"New construction categories are off. The game version or another mod does not match.");
        return false;
    }
    return iconReady(key,L"bottomtab");
}
// Install once, only when a consumer needs the service. Never unload
// this provider after a partial hook installation.
bool menuReady(){
    static const bool ready=install();
    return ready;
}
int registerButton(const TsmVanillaUIExtenderItem* item,int title,int position,const wchar_t* categoryTitle=nullptr){
    int before=registry.customCount;
    if(!(categoryTitle?registry.addCategoryItem(item,categoryTitle):registry.add(item,title,position))){
        host->log("Vanilla UI Extender rejected invalid, duplicate, late or unsupported registration");
        return 0;
    }
    const bool ready=menuReady();
    // A missing PNG permits a direct click, but blocks removal of native tools.
    if(!ready||!icons::validPath(item->icon)||
       icons::resolve(item->icon,item->icon)==icons::Unavailable||
       (categoryTitle&&!categoryReady(item->category))){
        if(!icons::validPath(item->icon))host->log("Vanilla UI Extender invalid icon for %s",item->id);
        registry.customCount=before;
        registry.buttons.pop_back();
        if(!ready)host->log("Vanilla UI Extender disabled. Check game version and conflicting menu hooks.");
        if(!ready)selfProblem(L"Construction menu buttons are off. The game version or another mod does not match.");
        return 0;
    }
    if(verboseLogging)host->log("Vanilla UI Extender accepted %s in %s",item->id,item->category);
    return 1;
}
int registerItem(const TsmVanillaUIExtenderItem* item){return registerButton(item,0,-1);}
int registerNative(const TsmVanillaUIExtenderItem* item,int title,int position){
    return title>0?registerButton(item,title,position):0;
}
int registerCategoryItem(const TsmVanillaUIExtenderItem* item,const wchar_t* title){
    return title?registerButton(item,0,-1,title):0;
}
int registerChoices(const char* parent,const TsmVanillaUIExtenderChoice* options,unsigned count){
    auto base=host->exeBase;
    // The verified executable uses this pointer-vector push in the native
    // builder. Both orientations draw choices through the same item hook.
    if(registry.buttons.empty()||!nativeChoices::verified()){
        host->log("Vanilla UI Extender choices require a registered parent and verified game bindings");
        if(!registry.buttons.empty())selfProblem(L"Button choices are off. The game version or another mod does not match.");
        return 0;
    }
    if(!registry.attach(parent,options,count,reinterpret_cast<PushChoice>(base+0x20c00))){
        host->log("Vanilla UI Extender could not register %u choices (2 to %u per button).",
                  count,Registry::maxChoicesPerButton);return 0;
    }
    // Reject a bad path before the texture hook can use any icon from this group.
    for(unsigned i=0;i<count;++i)if(!icons::validPath(options[i].icon)){
        host->log("Vanilla UI Extender rejected the icon path for %s",options[i].id);
        registry.detach(parent);
        return 0;
    }
    for(unsigned i=0;i<count;++i)if(icons::resolve(options[i].icon,options[i].icon)==icons::Unavailable){
        host->log("Vanilla UI Extender rejected choice icon for %s",options[i].id);
        registry.detach(parent);
        return 0;
    }
    if(verboseLogging)host->log("Vanilla UI Extender accepted %u choices for %s",count,parent);
    return 1;
}
// Columns and the last used choice need the same hook. Install it once.
bool groupRootReady(){
    static const bool ready=installGroupColumns();
    return ready;
}
int setChoiceColumns(const char* parent,unsigned columns){
    if(!registry.columnTarget(parent,columns)){
        host->log("Vanilla UI Extender rejected invalid or late choice columns");return 0;
    }
    if(!groupRootReady()){
        host->log("Vanilla UI Extender choice columns unavailable. Check game version and other menu hooks.");
        selfProblem(L"The layout of button choices is off. The game version or another mod does not match.");
        return 0;
    }
    registry.setColumns(parent,columns);
    if(verboseLogging)host->log("Vanilla UI Extender accepted %u choice columns for %s",columns,parent);
    return 1;
}
int setActiveIcon(const char* id,const char* path,int (*isActive)(void*)){
    auto b=registry.activeIconTarget(id);
    if(!b||!isActive||!icons::validPath(path)||icons::resolve(path,path)!=icons::Ready){
        host->log("Vanilla UI Extender rejected active icon. Check the button, PNG and registration order.");
        return 0;
    }
    strcpy_s(b->alternateIcon,path);
    b->isActive=isActive;
    if(verboseLogging)host->log("Vanilla UI Extender active icon for %s is %s",id,path);
    return 1;
}
int rememberChoice(const char* parent){
    if(!registry.groupTarget(parent)){
        host->log("Vanilla UI Extender rejected invalid or late request to keep the last choice");return 0;
    }
    if(!groupRootReady()){
        host->log("Vanilla UI Extender cannot keep the last choice. Check game version and other menu hooks.");
        return 0;
    }
    registry.setRemember(parent);
    if(verboseLogging)host->log("Vanilla UI Extender keeps the last choice on %s",parent);
    return 1;
}
int hideBuildingChoice(const char* category,const char* asset){
    if(menuReady()&&registry.addExclusion(category,asset))return 1;
    host->log("Vanilla UI Extender rejected a building filter. Check the menu bindings, category and asset ID.");
    return 0;
}
int hideNative(const char* category,const char* button){
    const int before=registry.hiddenCount;
    if(!registry.addHidden(category,button)){
        host->log("Vanilla UI Extender rejected invalid or late request to hide a button");return 0;
    }
    if(!menuReady()||!itemDestructor()){
        if(registry.hiddenCount!=before)registry.dropHidden();
        host->log("Vanilla UI Extender cannot hide buttons. Check menu hooks and the item destructor.");
        selfProblem(L"Construction menu changes are off. The game version or another mod does not match.");
        return 0;
    }
    if(verboseLogging&&registry.hiddenCount!=before)
        host->log("Vanilla UI Extender accepted to hide %s in %s",button,category);
    return 1;
}
#include "panels/place_hooks.inl"
#include "drawing/canvas.inl"
#include "buildings/building_sections.inl"
#include "buildings/building_actions.inl"
#include "panels/main_menu.inl"
#include "problems.inl"
#include "topbar/speed.inl"
#include "drawing/map_layer.inl"
#include "construction/native_choices.inl"
#include "construction/tools.inl"
#include "construction/control.inl"
#include "construction/results.inl"
#include "capabilities.inl"
void clearRepublicUi(){
    texturePages={};
    menuResults::reset();
    nativeTools::reset();
    nativeChoices::reset();
    selectedTab=nullptr;
    selectedPlace=-1;
    sidebarHover.current=nullptr;
    for(int i=0;i<building::count;++i)
        for(auto& state:building::sections[i].states)state={};
}
int registerRepublicReset(const char* id,void (*reset)(void*),void* data){
    if(!registry.sealed&&mainReady()&&finishReady()&&republic.add(id,reset,data))return 1;
    host->log("Vanilla UI Extender rejected republic reset. Check registration and menu hooks.");
    return 0;
}
int registerMenuRebuilt(const char* id,void (*callback)(void*),void* data){
    if(!registry.sealed&&mainReady()&&finishReady()&&menuListeners.add(id,callback,data))return 1;
    host->log("Vanilla UI Extender rejected menu listener. Check ID, capacity, startup order and hooks.");
    return 0;
}
int retiredSatietyPanel(const wchar_t* (*)(double,void*),void*){
    host->log("Vanilla UI Extender no longer supports the satiety panel.");
    return 0;
}
const TsmVanillaUIExtenderApi api{sizeof(api),registerItem,registerNative,registerCategoryItem,registerSidebarAction,registerChoices,registerPlaceAction,registerBuildingSection,registerBuildingSectionAt,registerPlaceTab,registerMainMenuAction,topbar::registerButtons,retiredSatietyPanel,buildingActions::registerAction,sizeof(TsmSpeedButton),
    canvas::registerTexture,mapLayer::registerLayer,problems::report,icons::useIcon,
    setChoiceColumns,hideNative,rememberChoice,setActiveIcon,registerRepublicReset,hideBuildingChoice,
    nativeTools::enableNativeTools,nativeTools::hasNativeTool,nativeTools::isNativeToolActive,
    nativeTools::getActiveNativeToolId,nativeTools::registerConstructionDraw,
    nativeControl::selectNativeTool,nativeControl::setNativeToolIcon,nativeControl::setNativeToolActiveIcon,
    nativeChoices::addNativeChoice,nativeChoices::hideNativeChoice,nativeChoices::getNativeChoiceStatus,
    getCapability,menuResults::getItemStatus,menuResults::getHiddenStatus,
    menuResults::getBuildingChoiceStatus,registerMenuRebuilt};
}
extern "C" float sectionVisible(unsigned index){return building::visibleBlock(index);}
extern "C" void listHeading(unsigned index,void* context,unsigned char* window,float* x,float* y,unsigned char* store){
    building::startList(index,context,window,x,y,store);
}
extern "C" void listFinished(unsigned index,uintptr_t address){
    building::finishList(index,address-reinterpret_cast<uintptr_t>(host->exeBase));
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,provide)+sizeof(h->provide)||
       !h->provide||!h->log||!h->readablePtr||!h->patchIat||!h->findIatSlot||
       !h->engineModule||!h->exeBase||!h->exeModule)return 1;
    host=h;
    readLogSetting();
    callbacks::log=h->log;
    callbacks::filter=h->faultFilter;
    registry.replacementFailed=problems::constructionFailure;
    registry.replacementIcon=icons::replacementReady;
    info->name="Vanilla UI Extender";
    info->version=VUE_VERSION;
    return h->provide(TSM_SERVICE_VANILLA_UI_EXTENDER,TSM_VANILLA_UI_EXTENDER_VERSION,&api)?0:1;
}
// Problem reports can arrive late. Patch the main menu during startup.
extern "C" __declspec(dllexport) int TsmPluginStart(){mainReady();return 0;}
