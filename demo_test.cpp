#include <windows.h>
#include <cassert>
#include <cstdio>
#include "tesmio_api.h"
#include "menu.h"

static menu::Registry registry;
static bool available;
static void logLine(const char*,...){}
static const void* consume(const char* name,unsigned version){
    assert(!strcmp(name,TSM_SERVICE_BUILDMENU)&&version==1);
    static TsmBuildMenuApi api{sizeof(api),[](const TsmBuildMenuItem* p){return int(registry.add(p));}};
    return available?&api:nullptr;
}
int main(){
    auto dll=LoadLibraryW(L".\\BuildMenuDemo.dll");
    assert(dll);
    auto init=(TsmPluginInitFn)GetProcAddress(dll,TSM_EXPORT_INIT);
    auto start=(TsmPluginStartFn)GetProcAddress(dll,TSM_EXPORT_START);
    auto version=(TsmPluginApiVersionFn)GetProcAddress(dll,TSM_EXPORT_APIVERSION);
    assert(init&&start&&version&&version()==4);
    TsmHost h{};
    h.structSize=sizeof(h);h.apiVersion=4;h.log=logLine;h.consume=consume;
    TsmPluginInfo info{};
    assert(!init(&h,&info));
    assert(!start()&&registry.count==0);
    available=true;
    TsmBuildMenuItem dam{sizeof(dam),"dynamic_rivers_dam","water","dynamic_rivers.dams",
        L"Dams","gui/dynamic_rivers_dam.png",100,10,[](void*){},nullptr};
    for(int pass=0;pass<3;++pass){
        registry={};
        if(pass==1)assert(registry.add(&dam));
        assert(!start());
        if(pass==2)assert(registry.add(&dam));
        registry.seal();
        assert(registry.count==(pass?5:4));
        int number=0;
        for(int i=0;i<registry.count;++i){
            auto& b=registry.buttons[i];
            if(pass&&i==2){assert(!strcmp(b.tool.name,dam.id));continue;}
            char id[64],icon[64];
            sprintf_s(id,"buildmenu_demo_%d",++number);
            sprintf_s(icon,"gui/buildmenu_demo_%d.png",number);
            assert(!strcmp(id,b.tool.name)&&!strcmp(icon,b.tool.icon)&&b.click&&b.context);
            assert(!wcscmp(b.title,number==1?L"Demo A":number==4?L"Demo B":L"Dams"));
            assert(GetFileAttributesA(icon)!=INVALID_FILE_ATTRIBUTES);
        }
    }
    puts("PASS demo DLL, missing service, standalone layout, both Dam load orders and icon paths");
}
