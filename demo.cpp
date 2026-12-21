#include <windows.h>
#include <cstddef>
#include "tesmio_api.h"
#include "buildmenu_api.h"

namespace {
const TsmHost* host;
struct Example {
    const char* id;
    const char* section;
    const wchar_t* title;
    int group, order;
    const char* icon;
    const wchar_t* message;
};
// Register in reverse order to demonstrate that the service sorts the buttons.
Example examples[]={
    {"buildmenu_demo_4","buildmenu_demo.end",L"Demo B",150,10,"gui/buildmenu_demo_4.png",
     L"4   Demo B\n\nThis section follows Dams."},
    {"buildmenu_demo_3","dynamic_rivers.dams",L"Dams",100,15,"gui/buildmenu_demo_3.png",
     L"3   Dams\n\nThis button follows the Dam button when Dynamic Rivers is active."},
    {"buildmenu_demo_2","dynamic_rivers.dams",L"Dams",100,5,"gui/buildmenu_demo_2.png",
     L"2   Dams\n\nThis button precedes the Dam button when Dynamic Rivers is active."},
    {"buildmenu_demo_1","buildmenu_demo.start",L"Demo A",50,10,"gui/buildmenu_demo_1.png",
     L"1   Demo A\n\nThis section precedes Dams."}
};
volatile LONG openDialog=0;
DWORD WINAPI show(void* context){
    MessageBoxW(nullptr,static_cast<Example*>(context)->message,L"BuildMenu Demo",
                MB_OK|MB_ICONINFORMATION|MB_SETFOREGROUND);
    InterlockedExchange(&openDialog,0);
    return 0;
}
void clicked(void* context){
    host->log("BuildMenuDemo clicked %s",static_cast<Example*>(context)->id);
    if(InterlockedCompareExchange(&openDialog,1,0))return;
    HANDLE thread=CreateThread(nullptr,0,show,context,0,nullptr);
    if(thread)CloseHandle(thread);
    else {
        InterlockedExchange(&openDialog,0);
        host->log("BuildMenuDemo cannot show the button description");
    }
}
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,consume)+sizeof(h->consume)||
       !h->log||!h->consume)return 1;
    host=h;
    info->name="BuildMenuDemo";
    info->version="1.0.0";
    return 0;
}
extern "C" __declspec(dllexport) int TsmPluginStart(){
    auto api=static_cast<const TsmBuildMenuApi*>(host->consume(TSM_SERVICE_BUILDMENU,TSM_BUILDMENU_VERSION));
    if(!api||api->structSize<sizeof(*api)||!api->registerItem){
        host->log("BuildMenuDemo needs BuildMenu v1. Enable BuildMenu.dll and restart.");
        return 0;
    }
    for(auto& e:examples){
        TsmBuildMenuItem item{sizeof(item),e.id,"water",e.section,e.title,e.icon,e.group,e.order,clicked,&e};
        if(!api->registerItem(&item))host->log("BuildMenuDemo rejected item %s",e.id);
    }
    return 0;
}
