#include <windows.h>
#include <bcrypt.h>
#include <cstdio>
#include <intrin.h>
#include "tesmio_api.h"
#include "menu.h"
namespace {
using namespace menu;
constexpr size_t worldRva=0xA1EF20;
Registry registry;
const TsmHost* host;
inline unsigned char* engine;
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
    host->log("BuildMenu %s chains to %ls at %p",name,path,target);return true;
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
void* previousText=nullptr;
wchar_t* sectionText(void* language,int id){
    if(id>=categoryBase&&id<categoryBase+registry.customCount)return registry.custom[id-categoryBase].title;
    if(id>=titleBase&&id<titleBase+registry.count&&!registry.buttons[id-titleBase].nativeTitle)return registry.buttons[id-titleBase].title;
    return reinterpret_cast<decltype(&sectionText)>(previousText)(language,id);
}
using Finish=void(*)(void*);
Finish previousFinish;
void extend(void* world){
    registry.seal();
    auto base=host->exeBase;
    List categories{};
    if(world!=base+worldRva||
       !readField(reinterpret_cast<uintptr_t>(world)+0xc968,&categories,sizeof categories)||
       !categories.begin||categories.begin%8||categories.end<=categories.begin||
       categories.end>categories.limit||(categories.end-categories.begin)%0xb0||
       categories.end-categories.begin>128*0xb0||
       !host->readablePtr(reinterpret_cast<void*>(categories.begin),categories.end-categories.begin)){
        host->log("BuildMenu invalid category list. Skipped menu extensions.");return;
    }
    auto readable=[](List v,size_t stride){
        return v.begin&&v.end>v.begin&&v.end<=v.limit&&v.end-v.begin<=128*stride&&
               host->readablePtr(reinterpret_cast<void*>(v.begin),v.end-v.begin);
    };
    int total=0;
    for(auto at=categories.begin;at<categories.end;at+=0xb0){
        auto key=reinterpret_cast<const char*>(at);
        if(!memchr(key,0,64))continue;
        auto category=lookup(key);
        if(!category)continue;
        int expected=0;
        for(int i=0;i<registry.count;++i)if(registry.buttons[i].category==category)++expected;
        if(!expected)continue;
        auto& items=*reinterpret_cast<List*>(at+0x50);
        auto& titles=*reinterpret_cast<List*>(at+0x68);
        auto& ends=*reinterpret_cast<List*>(at+0x80);
        if(!readable(items,sizeof(Item))||!readable(titles,4)||!readable(ends,4)){
            host->log("BuildMenu unreadable or empty menu %s. Skipped.",key);continue;
        }
        int added=registry.apply(*category,items,titles,ends,reinterpret_cast<Append>(base+0xa62a0),
                                 reinterpret_cast<Bind>(base+0x54df0),reinterpret_cast<PushInt>(base+0x20d70));
        if(added<0)host->log("BuildMenu invalid layout for %s. Skipped.",key);
        else {
            host->log("BuildMenu %s inserted %d of %d buttons",key,added,expected);
            total+=added;
        }
    }
    if(registry.customCount){
        auto live=reinterpret_cast<List*>(base+worldRva+0xc968);
        if(memcmp(live,&categories,sizeof categories)||
           *reinterpret_cast<void**>(base+worldRva+0xc980)||
           *reinterpret_cast<void**>(base+worldRva+0xc988)){
            host->log("BuildMenu skipped new categories. The category list is in use.");
            return;
        }
        Builders builders{reinterpret_cast<Create>(base+0x90fd0),reinterpret_cast<Destroy>(base+0x91010),
            reinterpret_cast<PushCategory>(base+0xa6160),reinterpret_cast<Initialize>(base+0x54f20),
            reinterpret_cast<Append>(base+0xa62a0),reinterpret_cast<Bind>(base+0x54df0),
            reinterpret_cast<PushInt>(base+0x20d70)};
        int added=appendCategories(registry,*live,builders);
        if(added<0)host->log("BuildMenu skipped new categories. Check the last editor slot and capacity.");
        else {
            total+=added;
            host->log("BuildMenu inserted %d buttons in new categories",added);
        }
    }
    if(total!=registry.count)host->log("BuildMenu applied %d of %d requests. Check available categories and sections.",total,registry.count);
}
void finishMenu(void* world){
    extend(world);
    previousFinish(world);
}
// The final call of the native menu builder follows the last section end.
// Redirect only this call. Preserve a previous module's E8 destination.
bool installFinish(){
    auto site=host->exeBase+0x90fa7;
    if(!host->allocNear||site[0]!=0xe8||memcmp(site-8,"\x48\x8b\x8c\x24\x50\xac\x00\x00",8)||
       memcmp(site+5,"\x48\x8b\x8c\x24\x28\xac\x00\x00",8))return false;
    LONG old;
    memcpy(&old,site+1,4);
    auto target=reinterpret_cast<void*>(reinterpret_cast<intptr_t>(site+5)+old);
    if(!known(target,"menu completion"))return false;
    previousFinish=reinterpret_cast<Finish>(target);
    auto relay=host->allocNear(site,14);
    if(!relay)return false;
    auto delta=reinterpret_cast<intptr_t>(relay)-reinterpret_cast<intptr_t>(site+5);
    if(delta<INT32_MIN||delta>INT32_MAX)return false;
    memcpy(relay,"\xff\x25\x00\x00\x00\x00",6);
    Finish fn=finishMenu;
    memcpy(relay+6,&fn,sizeof fn);
    DWORD ignored,protection;
    if(!VirtualProtect(relay,14,PAGE_EXECUTE_READ,&ignored)||
       !FlushInstructionCache(GetCurrentProcess(),relay,14)||
       !VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&protection))return false;
    // The four-byte displacement at 0x90fa8 is aligned.
    bool ok=site[0]==0xe8&&InterlockedCompareExchange(reinterpret_cast<LONG*>(site+1),LONG(delta),old)==old;
    VirtualProtect(site,5,protection,&ignored);
    FlushInstructionCache(GetCurrentProcess(),site,5);
    return ok;
}
bool drawItem(void* world,Tool* tool,Tool** hover,float x,float y,float scale,int state,bool inputEnabled,bool detail){
    bool clicked=reinterpret_cast<Draw>(originalDraw)(world,tool,hover,x,y,scale,state,inputEnabled,detail);
    if(world!=host->exeBase+worldRva)return clicked;
    auto& selected=*reinterpret_cast<Tool**>(host->exeBase+worldRva+0xd4c8);
    return registry.dispatch(tool,selected,clicked);
}
bool install(){
    auto base=host->exeBase;
    engine=static_cast<unsigned char*>(host->engineModule);
    if(host->exeSize<0xA9EF90||!matches(host->exeModule,"3eb4649c01c6a4e01f86ace3bd8135d6359ec3774cf93e17ab69c0f1b65e6d28")
       ||!matches(engine,"3cda80ab81ba3f30acfb972c3c71caf460fdc618548f9f87e88d0aab2b96fa26"))return false;
    static constexpr unsigned char bindBytes[]={0x4c,0x8b,0xdc,0x49,0x89,0x5b,0x18,0x49,0x89,0x6b,0x20,0x49,0x89,0x53,0x10};
    static constexpr unsigned char drawBytes[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
    if(!host->installInlineHook||
       std::memcmp(base+0x20d70,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x41\x08\x48\x8b\xfa",17)||
       std::memcmp(base+0x9afc4,"\xe8\xd7\x65\x30\x00",5)||
       std::memcmp(base+0xa62a0,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x8b\xfa",16)||
       std::memcmp(base+0x3a15a0,drawBytes,sizeof drawBytes)||std::memcmp(base+0x54df0,bindBytes,sizeof bindBytes))return false;
    if(!hook("?GetString@C3D_LANGUAGE@@QEAAPEA_WH@Z",0x97ff0,0x8b1930,
                   reinterpret_cast<void*>(sectionText),&previousText,"BuildMenu section title"))return false;
    return host->installInlineHook(base+0x3a15a0,reinterpret_cast<void*>(drawItem),&originalDraw,
                drawBytes,sizeof drawBytes,"BuildMenu menu selection")&&
           installFinish();
}
bool categoryReady(const char* key){
    auto b=host->exeBase;
    if(memcmp(b+0x90fd0,"\x33\xc0\x48\x89\x41\x50\x48\x89\x41\x58\x48\x89\x41\x60",14)||
       memcmp(b+0x91010,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x33\xff",15)||
       memcmp(b+0xa6160,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x8b\xfa",16)||
       memcmp(b+0x54f20,"\x48\x89\x5c\x24\x10\x48\x89\x74\x24\x18\x57\x48\x81\xec\x50\x01",16)){
        host->log("BuildMenu category bindings changed. Skipped %s",key);return false;
    }
    wchar_t file[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!n||n>=MAX_PATH)return false;
    auto leaf=wcsrchr(file,L'\\');
    if(!leaf)return false;
    ++leaf;
    size_t room=MAX_PATH-size_t(leaf-file);
    if(_snwprintf_s(leaf,room,_TRUNCATE,L"media_soviet\\editor\\bottomtab_%hs.png",key)<0)return false;
    auto attributes=GetFileAttributesW(file);
    if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&FILE_ATTRIBUTE_DIRECTORY)){
        host->log("BuildMenu missing category icon %ls",file);return false;
    }
    return true;
}
int registerButton(const TsmBuildMenuItem* item,int title,int position,const wchar_t* categoryTitle=nullptr){
    int before=registry.customCount;
    if(!(categoryTitle?registry.addCategoryItem(item,categoryTitle):registry.add(item,title,position))){
        host->log("BuildMenu rejected invalid, duplicate, late or unsupported registration");
        return 0;
    }
    // Install once, only when a consumer needs the service. Never unload
    // this provider after a partial hook installation.
    static const bool ready=install();
    if(!ready||(categoryTitle&&!categoryReady(item->category))){
        registry.customCount=before;
        --registry.count;
        if(!ready)host->log("BuildMenu disabled. Check game version and conflicting menu hooks.");
        return 0;
    }
    host->log("BuildMenu accepted %s in %s",item->id,item->category);
    return 1;
}
int registerItem(const TsmBuildMenuItem* item){return registerButton(item,0,-1);}
int registerNative(const TsmBuildMenuItem* item,int title,int position){
    return title>0?registerButton(item,title,position):0;
}
int registerCategoryItem(const TsmBuildMenuItem* item,const wchar_t* title){
    return title?registerButton(item,0,-1,title):0;
}
const TsmBuildMenuApi api{sizeof(api),registerItem,registerNative,registerCategoryItem};
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,provide)+sizeof(h->provide)||
       !h->provide||!h->log||!h->readablePtr||!h->patchIat||!h->findIatSlot||
       !h->engineModule||!h->exeBase||!h->exeModule)return 1;
    host=h;
    info->name="BuildMenu";
    info->version="1.2.0";
    return h->provide(TSM_SERVICE_BUILDMENU,TSM_BUILDMENU_VERSION,&api)?0:1;
}
