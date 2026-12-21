#include <windows.h>
#include <cstddef>
#include <cstring>
#include "tesmio_api.h"
#include "vanilla_ui_extender_api.h"

namespace {
const TsmHost* host;
struct Example {
    const char* id;
    const char* section;
    const wchar_t* title;
    int group, order;
    const char* icon;
    const wchar_t* message;
    const char* category="water";
    int nativeTitle=0,position=-1;
};
// Register in reverse order to demonstrate that the service sorts the buttons.
Example examples[]={
    {"vue_demo_12","demo.inspect",L"Inspection",20,10,"gui/vue_demo_12.png",
     L"12   Vanilla UI Extender Demo / Inspection\n\nThis is the second section in a new category.","vue_demo"},
    {"vue_demo_11","demo.plan",L"Planning",10,20,"gui/vue_demo_11.png",
     L"11   Vanilla UI Extender Demo / Planning\n\nThis is the second button in Planning.","vue_demo"},
    {"vue_demo_10","demo.plan",L"Planning",10,10,"gui/vue_demo_10.png",
     L"10   Vanilla UI Extender Demo / Planning\n\nThis is the first button in a new category.","vue_demo"},
    {"vue_demo_9",nullptr,nullptr,0,10,"gui/vue_demo_9.png",
     L"9   Heating / Heating plants\n\nLast in this section.","heatpipes",0x105ef,-1},
    {"vue_demo_8",nullptr,nullptr,0,10,"gui/vue_demo_8.png",
     L"8   Electricity / Power plants\n\nFirst in this section.","electric",0x105eb,0},
    {"vue_demo_7",nullptr,nullptr,0,10,"gui/vue_demo_7.png",
     L"7   Trains / Signals\n\nLast in this section.","railways",0x105d9,-1},
    {"vue_demo_6",nullptr,nullptr,0,10,"gui/vue_demo_6.png",
     L"6   Roads / vehicles / Roads\n\nAfter the first original button.","roads",0x105d3,1},
    {"vue_demo_5",nullptr,nullptr,0,10,"gui/vue_demo_5.png",
     L"5   Plumbing / Water\n\nLast in Water, before Sewage.","water",0x10633,-1},
    {"vue_demo_4","vue_demo.end",L"Demo B",150,10,"gui/vue_demo_4.png",
     L"4   Demo B\n\nThis section follows Dams."},
    {"vue_demo_3","dynamic_rivers.dams",L"Dams",100,15,"gui/vue_demo_3.png",
     L"3   Dams\n\nThis button follows the Dam button when Dynamic Rivers is active."},
    {"vue_demo_2","dynamic_rivers.dams",L"Dams",100,5,"gui/vue_demo_2.png",
     L"2   Dams\n\nThis button precedes the Dam button when Dynamic Rivers is active."},
    {"vue_demo_1","vue_demo.start",L"Demo A",50,10,"gui/vue_demo_1.png",
     L"1   Demo A\n\nThis section precedes Dams."}
};
Example variants[]={
    {"vue_demo_13",nullptr,nullptr,0,0,"gui/vue_demo_13.png",L"13   Vanilla UI Extender Demo / 10 / 13"},
    {"vue_demo_14",nullptr,nullptr,0,0,"gui/vue_demo_14.png",L"14   Vanilla UI Extender Demo / 10 / 14"},
    {"vue_demo_15",nullptr,nullptr,0,0,"gui/vue_demo_15.png",L"15   Vanilla UI Extender Demo / 10 / 15"},
    {"vue_demo_16",nullptr,nullptr,0,0,"gui/vue_demo_16.png",L"16   Roads / 6 / 16"},
    {"vue_demo_17",nullptr,nullptr,0,0,"gui/vue_demo_17.png",L"17   Roads / 6 / 17"}
};
Example sidebarExamples[]={
    {"vue_demo_b",nullptr,L"Vanilla UI Extender Demo B",0,20,nullptr,
     L"B   Sidebar action\n\nThis is the second action in the left sidebar demo."},
    {"vue_demo_a",nullptr,L"Vanilla UI Extender Demo A",0,10,nullptr,
     L"A   Sidebar action\n\nThe game loaded this button in the left sidebar."}
};
Example places[]={
    {"vue_demo_e",nullptr,L"Economy and trade",0,10,nullptr,L"E   Economy and trade\n\nThis button runs a mod action."},
    {"vue_demo_v",nullptr,L"Vehicles and buildings",0,10,nullptr,L"V   Vehicles and buildings\n\nThis button runs a mod action."},
    {"vue_demo_l",nullptr,L"Lines",0,10,nullptr,L"L   Lines\n\nThis button runs a mod action."},
    {"vue_demo_o",nullptr,L"Overlays",0,10,nullptr,L"O   Overlays\n\nThis button runs a mod action."},
    {"vue_demo_r",nullptr,L"Automatic vehicle replacement",0,10,nullptr,L"R   Automatic vehicle replacement\n\nThis button runs a mod action."},
    {"vue_demo_m",nullptr,L"Minimap",0,10,nullptr,L"M   Minimap\n\nThis button runs a mod action."},
    {"vue_demo_g",nullptr,L"Grid and view tools",0,10,nullptr,L"G   Grid and view tools\n\nThis button runs a mod action."},
    {"vue_demo_s",nullptr,L"Construction settings",0,10,nullptr,L"S   Construction settings\n\nThis button runs a mod action."},
};
static_assert(sizeof(places)/sizeof(places[0])==VUE_PLACE_COUNT);
volatile LONG openDialog=0;
DWORD WINAPI show(void* context){
    MessageBoxW(nullptr,static_cast<Example*>(context)->message,L"Vanilla UI Extender Demo",
                MB_OK|MB_ICONINFORMATION|MB_SETFOREGROUND);
    InterlockedExchange(&openDialog,0);
    return 0;
}
void clicked(void* context){
    host->log("Vanilla UI Extender Demo clicked %s",static_cast<Example*>(context)->id);
    if(InterlockedCompareExchange(&openDialog,1,0))return;
    HANDLE thread=CreateThread(nullptr,0,show,context,0,nullptr);
    if(thread)CloseHandle(thread);
    else {
        InterlockedExchange(&openDialog,0);
        host->log("Vanilla UI Extender Demo cannot show the button description");
    }
}
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,consume)+sizeof(h->consume)||
       !h->log||!h->consume)return 1;
    host=h;
    info->name="Vanilla UI Extender Demo";
    info->version="1.5.0";
    return 0;
}
extern "C" __declspec(dllexport) int TsmPluginStart(){
    auto api=static_cast<const TsmVanillaUIExtenderApi*>(host->consume(TSM_SERVICE_VANILLA_UI_EXTENDER,TSM_VANILLA_UI_EXTENDER_VERSION));
    if(!api||api->structSize<offsetof(TsmVanillaUIExtenderApi,registerBuildingSection)||!api->registerItem||!api->registerNative||!api->registerCategoryItem||!api->registerSidebarAction||!api->registerChoices||!api->registerPlaceAction){
        host->log("Vanilla UI Extender Demo needs Vanilla UI Extender 1.5. Enable VanillaUIExtender.dll and restart.");
        return 0;
    }
    for(int i=0;i<VUE_PLACE_COUNT;++i){
        auto& e=places[i];
        TsmSidebarAction action{sizeof(action),e.id,e.title,e.order,clicked,&e};
        if(!api->registerPlaceAction(i,&action))host->log("Vanilla UI Extender Demo rejected %s",e.id);
    }
    for(auto& e:sidebarExamples){
        TsmSidebarAction action{sizeof(action),e.id,e.title,e.order,clicked,&e};
        if(!api->registerSidebarAction(&action))host->log("Vanilla UI Extender Demo rejected sidebar action %s",e.id);
    }
    for(auto& e:examples){
        TsmVanillaUIExtenderItem item{sizeof(item),e.id,e.category,e.section,e.title,e.icon,e.group,e.order,clicked,&e};
        int accepted=!strcmp(e.category,"vue_demo")?api->registerCategoryItem(&item,L"Vanilla UI Extender Demo"):
                     e.nativeTitle?api->registerNative(&item,e.nativeTitle,e.position):api->registerItem(&item);
        if(!accepted)host->log("Vanilla UI Extender Demo rejected item %s",e.id);
    }
    TsmVanillaUIExtenderChoice choices[5]{};
    for(int i=0;i<5;++i){
        auto& e=variants[i];
        choices[i]={e.id,e.icon,clicked,&e};
    }
    if(!api->registerChoices("vue_demo_10",choices,3))
        host->log("Vanilla UI Extender Demo button 10 remains a direct action");
    if(!api->registerChoices("vue_demo_6",choices+3,2))
        host->log("Vanilla UI Extender Demo button 6 remains a direct action");
    return 0;
}
