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
void *originalBind=nullptr,*originalDraw=nullptr;
void* previousText=nullptr;
wchar_t* sectionText(void* language,int id){
    if(id>=titleBase&&id<titleBase+registry.count)return registry.buttons[id-titleBase].title;
    return reinterpret_cast<decltype(&sectionText)>(previousText)(language,id);
}
void bindItem(Item* item,Tool* tool,int group,int flags){
    auto caller=_ReturnAddress();
    auto bind=reinterpret_cast<Bind>(originalBind);
    bind(item,tool,group,flags);
    auto base=host->exeBase;
    // By the first heating item the game has finalized both Plumbing
    // sections, including the last item count. Extend the preceding category.
    if(caller!=base+0x745d4)return;
    List categories{};
    uintptr_t world=reinterpret_cast<uintptr_t>(base)+worldRva;
    if(!readField(world+0xc968,&categories,sizeof categories)||
       categories.begin<65536||categories.end<=categories.begin||categories.end-categories.begin<2*0xb0||categories.end>categories.limit||
       (categories.end-categories.begin)%0xb0||categories.end-categories.begin>128*0xb0){
        host->log("BuildMenu invalid category list. Custom menu disabled.");return;
    }
    auto category=reinterpret_cast<unsigned char*>(categories.end-2*0xb0);
    if(!host->readablePtr(category,2*0xb0)||std::memcmp(category,"water",6)||
       std::memcmp(category+0xb0,"heatpipes",10)){
        host->log("BuildMenu Plumbing category changed. Custom sections skipped.");return;
    }
    auto& entries=*reinterpret_cast<List*>(category+0x50);
    auto& titles=*reinterpret_cast<List*>(category+0x68);
    auto& ends=*reinterpret_cast<List*>(category+0x80);
    if(entries.end<=entries.begin||entries.end-entries.begin>128*sizeof(Item)||
       !host->readablePtr(reinterpret_cast<void*>(entries.begin),entries.end-entries.begin)||
       !host->readablePtr(reinterpret_cast<void*>(titles.begin),8)||
       !host->readablePtr(reinterpret_cast<void*>(ends.begin),8)||
       !registry.append(entries,titles,ends,reinterpret_cast<Append>(base+0xa62a0),bind,
                      reinterpret_cast<PushInt>(base+0x20d70))){
        host->log("BuildMenu Plumbing section layout changed. Custom sections skipped.");return;
    }
    host->log("BuildMenu registered %d Plumbing buttons",registry.count);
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
       std::memcmp(base+0x745cf,"\xe8\x1c\x08\xfe\xff",5)||
       std::memcmp(base+0x20d70,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x41\x08\x48\x8b\xfa",17)||
       std::memcmp(base+0x9afc4,"\xe8\xd7\x65\x30\x00",5)||
       std::memcmp(base+0xa62a0,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x8b\xfa",16)||
       std::memcmp(base+0x3a15a0,drawBytes,sizeof drawBytes)||std::memcmp(base+0x54df0,bindBytes,sizeof bindBytes))return false;
    if(!hook("?GetString@C3D_LANGUAGE@@QEAAPEA_WH@Z",0x97ff0,0x8b1930,
                   reinterpret_cast<void*>(sectionText),&previousText,"BuildMenu section title"))return false;
    return host->installInlineHook(base+0x3a15a0,reinterpret_cast<void*>(drawItem),&originalDraw,
                drawBytes,sizeof drawBytes,"BuildMenu menu selection")&&
           host->installInlineHook(base+0x54df0,reinterpret_cast<void*>(bindItem),&originalBind,
                bindBytes,sizeof bindBytes,"BuildMenu menu registration");
}
int registerItem(const TsmBuildMenuItem* item){
    if(!registry.add(item)){
        host->log("BuildMenu rejected invalid, duplicate, late or unsupported registration");
        return 0;
    }
    // Install once, only when a consumer needs the service. Never unload
    // this provider after a partial hook installation.
    static const bool ready=install();
    if(!ready){
        --registry.count;
        host->log("BuildMenu disabled. Check game version and conflicting menu hooks.");
        return 0;
    }
    host->log("BuildMenu accepted %s in %s",item->id,item->section);
    return 1;
}
const TsmBuildMenuApi api{sizeof(api),registerItem};
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,provide)+sizeof(h->provide)||
       !h->provide||!h->log||!h->readablePtr||!h->patchIat||!h->findIatSlot||
       !h->engineModule||!h->exeBase||!h->exeModule)return 1;
    host=h;
    info->name="BuildMenu";
    info->version="1.0.0";
    return h->provide(TSM_SERVICE_BUILDMENU,TSM_BUILDMENU_VERSION,&api)?0:1;
}
