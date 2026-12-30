// SPDX-License-Identifier: GPL-3.0-only
#include <windows.h>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include "tesmio_api.h"
#include "version.h"
#include "vanilla_ui_extender_api.h"
#include "demo_load.h"

namespace {
const TsmHost* host;
const TsmVanillaUIExtenderApi* shared;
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
     L"4   Plumbing / Demo B\n\nThis section follows Demo A."},
    {"vue_demo_3","waterworks.dams",L"Dams",100,15,"gui/vue_demo_3.png",
     L"3   Electricity / Dams\n\nThis button follows the Waterworks Dam button.","electric"},
    {"vue_demo_2","waterworks.dams",L"Dams",100,5,"gui/vue_demo_2.png",
     L"2   Electricity / Dams\n\nThis button precedes the Waterworks Dam button.","electric"},
    {"vue_demo_1","vue_demo.start",L"Demo A",50,10,"gui/vue_demo_1.png",
     L"1   Plumbing / Demo A\n\nThis section precedes Demo B."}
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
};
static_assert(sizeof(places)/sizeof(places[0])==VUE_PLACE_COUNT);
struct SectionText {
    const TsmBuildingFrame* frame;
    float height{};
    void line(const wchar_t* text){
        frame->print(frame->manager,frame->font,frame->x+12*frame->scale,
                     frame->y+height,0xff222222U,L"%ls",text);
        height+=25*frame->scale;
    }
};
// Drawing tools, since 1.16. The canvas is valid only during the callback.
constexpr float toolsHeight=95;
int demoTexture{};
struct Counter {const char* place;unsigned clicks;};
Counter sectionCounter{"building section",0},tabCounter{"economy tab",0};
template<class Frame> const TsmCanvas* tools(const Frame* f){
    if(f->structSize<offsetof(Frame,canvas)+sizeof(f->canvas)||!f->canvas)return nullptr;
    return f->canvas->structSize>=offsetof(TsmCanvas,tooltip)+sizeof(f->canvas->tooltip)?f->canvas:nullptr;
}
template<class Frame> void drawTools(const Frame* f,const TsmCanvas* c,float y,Counter& counter){
    const float s=f->scale,x=f->x+12*s;
    c->fillRect(c,x,y+4*s,40*s,20*s,0xff17655fU);
    c->line(c,x+50*s,y+4*s,x+90*s,y+24*s,3*s,0xff9a450cU);
    if(demoTexture)c->image(c,demoTexture,x+100*s,y+4*s,20*s,20*s,0xffffffffU);
    if(c->button(c,x,y+32*s,140*s,32*s,L"Demo click")){
        ++counter.clicks;
        host->log("Vanilla UI Extender Demo button in %s count=%u",counter.place,counter.clicks);
    }
    if(c->hover(c,x,y+32*s,140*s,32*s))c->tooltip(c,L"Vanilla UI Extender Demo button");
    wchar_t buffer[64]{};
    swprintf_s(buffer,L"Button clicks: %u",counter.clicks);
    f->print(f->manager,f->font,x,y+70*s,0xff222222U,L"%ls",buffer);
}
// Map layers, since 1.17. The position comes from the last building that showed a demo section.
// Sections and map layers run on the game thread, so no lock is necessary.
struct MapPosition {bool known;float x,y,z;} position{};
constexpr float squareHalf=50;
// Line load test. A button in the building section selects the number of map lines.
int loadStep{};
LoadMeter meter;
constexpr float loadHeight=40;
TsmMapLine loadLines[loadCounts[loadSteps-1]];
struct {int count;float x,y,z;} built{};
bool loadAvailable{};
void resetMap(void*){
    position={};
    loadStep=0;
    built={};
    meter.reset();
}
long long ticks(){
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}
void drawLoadButton(const TsmBuildingFrame* f,const TsmCanvas* c,float y){
    wchar_t label[32]{};
    swprintf_s(label,L"Map lines: %d",loadCounts[loadStep]);
    if(c->button(c,f->x+12*f->scale,y,180*f->scale,32*f->scale,label)){
        loadStep=(loadStep+1)%loadSteps;
        meter.reset();
    }
}
void remember(const TsmBuildingFrame* f){
    // The height exists since 1.18.
    const bool height=f->structSize>=offsetof(TsmBuildingFrame,mapY)+sizeof(f->mapY);
    position={true,f->mapX,height?f->mapY:0,f->mapZ};
}
int hasPosition(void*){return position.known;}
void drawSquare(const TsmMapFrame* f,void*){
    if(!position.known||f->structSize<offsetof(TsmMapFrame,lines)+sizeof(f->lines))return;
    // This layer draws also with no load lines. Thus the count 0 gives a baseline.
    if(meter.frame(ticks()))
        host->log("Vanilla UI Extender Demo map lines=%d frame=%.2f ms lines call=%.3f ms",
                  loadCounts[loadStep],meter.frameMs,meter.callMs);
    const float l=position.x-squareHalf,r=position.x+squareHalf;
    const float n=position.z-squareHalf,far_=position.z+squareHalf,y=position.y;
    const TsmMapLine outline[]={
        {l,y,n,r,y,n,3,0xffffcc00U},{r,y,n,r,y,far_,3,0xffffcc00U},
        {r,y,far_,l,y,far_,3,0xffffcc00U},{l,y,far_,l,y,n,3,0xffffcc00U}
    };
    f->lines(f,outline,4);
}
void drawLabel(const TsmMapFrame* f,void*){
    float x,y;
    if(!position.known||f->structSize<offsetof(TsmMapFrame,toScreen)+sizeof(f->toScreen)||
       !f->toScreen(f,position.x,position.y,position.z,&x,&y))return;
    f->print(f->manager,f->font,x,y,0xffffffffU,L"%ls",L"Demo map layer");
    wchar_t buffer[96]=L"measuring";
    if(meter.windows)
        swprintf_s(buffer,L"%d lines: frame %.2f ms, lines call %.3f ms",
                   loadCounts[loadStep],meter.frameMs,meter.callMs);
    f->print(f->manager,f->font,x,y+20*f->scale,0xffffffffU,L"%ls",buffer);
}
int hasLoad(void*){return position.known&&loadCounts[loadStep];}
// Short lines in rows and columns that fill the square.
void buildLoad(int count){
    const int columns=count>1000?100:25,rows=count/columns;
    const float width=2*squareHalf/columns,depth=2*squareHalf/rows;
    for(int i=0;i<count;++i){
        const float x=position.x-squareHalf+(i%columns+.5f)*width;
        const float z=position.z-squareHalf+(i/columns+.5f)*depth;
        loadLines[i]={x-.4f,position.y,z,x+.4f,position.y,z,2,0xff00ffffU};
    }
    built={count,position.x,position.y,position.z};
}
void drawLoad(const TsmMapFrame* f,void*){
    if(!hasLoad(nullptr)||f->structSize<offsetof(TsmMapFrame,lines)+sizeof(f->lines))return;
    const int count=loadCounts[loadStep];
    // Build only after a change, so that the build time is not in the measurement.
    if(built.count!=count||built.x!=position.x||built.y!=position.y||built.z!=position.z)buildLoad(count);
    const long long start=ticks();
    f->lines(f,loadLines,count);
    meter.call(ticks()-start);
}
float buildingDetails(const TsmBuildingFrame* f,void*){
    remember(f);
    SectionText text{f};
    wchar_t buffer[96]{};
    swprintf_s(buffer,L"Building type %u",f->buildingType);
    text.line(buffer);
    wchar_t asset[65]{};
    if(MultiByteToWideChar(CP_UTF8,0,f->asset,-1,asset,65)>1){
        for(const wchar_t* part=asset;*part;){
            size_t n=wcslen(part);
            if(n>24)n=24;
            if(part[n-1]>=0xd800&&part[n-1]<=0xdbff)--n;
            swprintf_s(buffer,L"%.*ls",int(n),part);
            text.line(buffer);
            part+=n;
        }
    }
    if(auto c=tools(f)){
        drawTools(f,c,f->y+text.height,sectionCounter);
        text.height+=toolsHeight*f->scale;
        if(loadAvailable){
            drawLoadButton(f,c,f->y+text.height);
            text.height+=loadHeight*f->scale;
        }
    }
    return text.height;
}
int heatingPlant(const TsmBuildingFrame* f,void*){
    return !strcmp(f->asset,"heating_plant_small")||!strcmp(f->asset,"heating_plant_big");
}
// Count all heating button clicks since game start. Never block the UI thread.
unsigned heatingClicks{};
float plantDetails(const TsmBuildingFrame* f,void*){
    remember(f);
    SectionText text{f};
    wchar_t buffer[96]{};
    swprintf_s(buffer,L"%ls heating plant   H clicks this session: %u",
               !strcmp(f->asset,"heating_plant_small")?L"Small":L"Large",heatingClicks);
    text.line(buffer);
    swprintf_s(buffer,L"Map X   %.1f",double(f->mapX));
    text.line(buffer);
    swprintf_s(buffer,L"Map Z   %.1f",double(f->mapZ));
    text.line(buffer);
    return text.height;
}
void clicked(void* context);
// Only an accepted registration identifies our own button. A different
// plugin can own the same ID when the registration fails.
namespace menuCheck {
Example* button{};
int perButton{},sharedLimit{},result{};
unsigned builds{};
bool listening{};
void reset(void*){result=VUE_MENU_PENDING;}
void rebuilt(void*){
    result=shared->getItemStatus(button->id);
    ++builds;
    host->log("Vanilla UI Extender Demo menu build %u, %s status %d",builds,button->id,result);
}
void start(const TsmVanillaUIExtenderApi* a,Example* accepted){
    perButton=sharedLimit=0;
    listening=false;
    builds=0;
    button=accepted;
    reset(nullptr);
    if(a->structSize<offsetof(TsmVanillaUIExtenderApi,getCapability)+sizeof(a->getCapability)||
       !a->getCapability)return;
    perButton=a->getCapability(VUE_LIMIT_CHOICES_PER_BUTTON);
    sharedLimit=a->getCapability(VUE_LIMIT_SHARED_CHOICES);
    host->log("Vanilla UI Extender Demo choices per button %d, shared limit %d",perButton,sharedLimit);
    if(!button||a->getCapability(VUE_FEATURE_MENU_RESULTS)!=1)return;
    listening=a->structSize>=offsetof(TsmVanillaUIExtenderApi,registerMenuRebuilt)+sizeof(a->registerMenuRebuilt)&&
        a->getItemStatus&&a->registerMenuRebuilt&&a->registerRepublicReset&&
        a->registerRepublicReset("vue_demo.menu",reset,nullptr)&&
        a->registerMenuRebuilt("vue_demo.menu",rebuilt,nullptr);
    if(!listening)host->log("Vanilla UI Extender Demo menu results unavailable.");
}
const wchar_t* status(){
    if(!button)return L"Registration rejected";
    if(!listening)return L"Results unavailable";
    switch(result){
    case VUE_MENU_PENDING:return L"Pending";
    case VUE_MENU_PRESENT:return L"Present";
    case VUE_MENU_CATEGORY_MISSING:return L"Category missing";
    case VUE_MENU_CATEGORY_FULL:return L"Category full";
    case VUE_MENU_SECTION_MISSING:return L"Section missing";
    case VUE_MENU_POSITION_INVALID:return L"Invalid position";
    case VUE_MENU_BUILD_FAILED:return L"Build failed";
    case VUE_MENU_CONFLICT:return L"Conflict";
    default:return L"Unknown";
    }
}
void draw(const TsmPlaceFrame* f,const TsmCanvas* c){
    if(!perButton&&!sharedLimit&&!listening)return;
    wchar_t text[96]{},limit[32]=L"Unknown";
    if(sharedLimit==VUE_NO_FIXED_LIMIT)wcscpy_s(limit,L"No fixed limit");
    else if(sharedLimit>0)swprintf_s(limit,L"%d",sharedLimit);
    if(perButton>0)swprintf_s(text,L"Choices per button %d",perButton);
    else wcscpy_s(text,L"Choices per button unknown");
    auto line=[&](float y){f->print(f->manager,f->font,f->x,f->y+y*f->scale,0xff222222u,L"%ls",text);};
    line(190);
    swprintf_s(text,L"Shared choices    %ls",limit);
    line(215);
    swprintf_s(text,L"Menu builds %u    Button 5    %ls",builds,status());
    line(240);
    // Hide the fallback until a complete build confirms the absence.
    if(listening&&(result==VUE_MENU_CATEGORY_MISSING||result==VUE_MENU_CATEGORY_FULL||
       result==VUE_MENU_SECTION_MISSING||result==VUE_MENU_POSITION_INVALID)&&
       c&&c->button&&c->button(c,f->x,f->y+270*f->scale,210*f->scale,32*f->scale,L"Open demo button 5"))
        clicked(button);
}
}
void drawReport(const TsmPlaceFrame* f,void* data){
    auto& e=*static_cast<Example*>(data);
    f->print(f->manager,f->font,f->x,f->y,0xff990000u,L"%ls",e.title);
    f->print(f->manager,f->font,f->x,f->y+25*f->scale,0xff222222u,L"%ls",
        L"This tab belongs to Vanilla UI Extender Demo.");
    f->print(f->manager,f->font,f->x,f->y+50*f->scale,0xff222222u,L"%ls",
        L"Select any tab above to change the view.");
    if(f->place==VUE_ECONOMY){
        auto c=tools(f);
        if(c)drawTools(f,c,f->y+80*f->scale,tabCounter);
        menuCheck::draw(f,c);
    }
}
float placementNote(const TsmBuildingFrame* f,void* data){
    remember(f);
    SectionText text{f};
    text.line(static_cast<const wchar_t*>(data));
    return text.height;
}
volatile LONG openDialog=0;
DWORD WINAPI show(void* context){
    MessageBoxW(nullptr,static_cast<Example*>(context)->message,L"Vanilla UI Extender Demo",
                MB_OK|MB_ICONINFORMATION|MB_SETFOREGROUND);
    // Problem reports, since 1.20. Only the main menu entry sends this test report.
    if(!strcmp(static_cast<Example*>(context)->id,"vue_demo_main")&&
       shared->structSize>=offsetof(TsmVanillaUIExtenderApi,reportProblem)+sizeof(shared->reportProblem)&&
       shared->reportProblem){
        const TsmProblem problem{sizeof(problem),L"Vanilla UI Extender Demo",
            L"This is a test message. No mod has a problem.",nullptr,reinterpret_cast<const void*>(&show)};
        if(!shared->reportProblem(&problem))host->log("Vanilla UI Extender Demo test report will not show");
    }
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
#include "roads.inl"
void registerShared(const TsmVanillaUIExtenderApi* api){
    // The field is read only after the size check.
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerTexture)+sizeof(api->registerTexture)&&
       api->registerTexture){
        demoTexture=api->registerTexture("editor/maintab_vue_demo_h.png");
        if(!demoTexture)host->log("Vanilla UI Extender Demo image rejected");
    }else host->log("Vanilla UI Extender Demo needs version 1.16 for drawing tools.");
    loadAvailable=false;
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerRepublicReset)+sizeof(api->registerRepublicReset)&&
       api->registerMapLayer&&api->registerRepublicReset&&api->registerRepublicReset("vue_demo.map",resetMap,nullptr)){
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        meter.frequency=frequency.QuadPart;
        const TsmMapLayer layers[]={
            {sizeof(TsmMapLayer),"vue_demo.square",VUE_MAP_BELOW_UI,100,hasPosition,drawSquare,nullptr},
            {sizeof(TsmMapLayer),"vue_demo.label",VUE_MAP_ABOVE_UI,100,hasPosition,drawLabel,nullptr},
            {sizeof(TsmMapLayer),"vue_demo.load",VUE_MAP_BELOW_UI,110,hasLoad,drawLoad,nullptr}
        };
        for(const auto& layer:layers){
            if(!api->registerMapLayer(&layer))host->log("Vanilla UI Extender Demo rejected map layer %s",layer.id);
            else if(layer.draw==drawLoad)loadAvailable=true;
        }
    }else host->log("Vanilla UI Extender Demo needs version 1.26.1 and republic resets for map layers.");
}
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,consume)+sizeof(h->consume)||
       !h->log||!h->consume)return 1;
    host=h;
    info->name="Vanilla UI Extender Demo";
    info->version=VUE_VERSION;
    return 0;
}
extern "C" __declspec(dllexport) int TsmPluginStart(){
    auto api=static_cast<const TsmVanillaUIExtenderApi*>(host->consume(TSM_SERVICE_VANILLA_UI_EXTENDER,TSM_VANILLA_UI_EXTENDER_VERSION));
    if(!api||api->structSize<offsetof(TsmVanillaUIExtenderApi,registerBuildingSection)||!api->registerItem||!api->registerNative||!api->registerCategoryItem||!api->registerSidebarAction||!api->registerChoices||!api->registerPlaceAction){
        host->log("Vanilla UI Extender Demo needs Vanilla UI Extender 1.5. Enable VanillaUIExtender.dll and restart.");
        return 0;
    }
    shared=api;
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerBuildingAction)+sizeof(api->registerBuildingAction)
       &&api->registerBuildingAction){
        const TsmBuildingAction action{sizeof(action),"vue_demo_h",L"Demo - Heating plant",100,heatingPlant,
            [](const TsmBuildingFrame* f,void*){
                ++heatingClicks;
                host->log("Vanilla UI Extender Demo heating action %s count=%u",f->asset,heatingClicks);
            },nullptr};
        if(!api->registerBuildingAction(&action))host->log("Vanilla UI Extender Demo heating action rejected");
    }
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerMainMenuAction)+sizeof(api->registerMainMenuAction)
       &&api->registerMainMenuAction){
        static Example entry{"vue_demo_main",nullptr,L"UI Extender Demo",0,10,nullptr,
                             L"You opened this dialog from the main menu."};
        TsmMainMenuAction action{sizeof(action),entry.id,entry.title,VUE_MAIN_BEFORE_EXIT,entry.order,clicked,&entry};
        if(!api->registerMainMenuAction(&action))host->log("Vanilla UI Extender Demo main menu entry rejected");
    }
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerBuildingSection)+sizeof(api->registerBuildingSection)
       &&api->registerBuildingSection){
        // Reverse registration order to demonstrate sorting around Modules (100).
        const TsmBuildingSection sections[]={
            {sizeof(TsmBuildingSection),"vue_demo.plant",L"Demo - Heating plant",150,heatingPlant,plantDetails,nullptr},
            {sizeof(TsmBuildingSection),"vue_demo.details",L"Demo - Building details",50,nullptr,buildingDetails,nullptr}
        };
        if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerBuildingSectionAt)+sizeof(api->registerBuildingSectionAt)
           &&api->registerBuildingSectionAt){
            auto place=[&](const TsmBuildingSection& s,int pos,const char* anchor,int fallback){
                if(!api->registerBuildingSectionAt(&s,pos,anchor,fallback))
                    host->log("Vanilla UI Extender Demo rejected placement %s",s.id);
            };
            place(sections[0],VUE_AFTER,"mbf.modules",VUE_FALLBACK_BOTTOM);
            place(sections[1],VUE_TOP,nullptr,VUE_SKIP);
            struct Marker {const char* id;const wchar_t* title;int pos;const char* anchor;wchar_t text[64];};
            static Marker markers[]={
                {"vue_demo.top",L"Demo - Top",VUE_TOP,nullptr,L"Start of the section list"},
                {"vue_demo.end",L"Demo - Bottom",VUE_BOTTOM,nullptr,L"End of the section list"},
                {"vue_demo.stores",L"Demo - After storage",VUE_AFTER,"storage",L"First storage block above"},
                {"vue_demo.power",L"Demo - After electricity",VUE_AFTER,"electricity",L"Power information above"},
                {"vue_demo.water",L"Demo - Before water",VUE_BEFORE,"water_sewage",L"Water and sewage below"}
            };
            for(auto& m:markers){
                TsmBuildingSection s{sizeof(s),m.id,m.title,m.pos==VUE_TOP?0:1000,nullptr,placementNote,m.text};
                place(s,m.pos,m.anchor,VUE_SKIP);
            }
        }else for(const auto& section:sections)
            if(!api->registerBuildingSection(&section))
                host->log("Vanilla UI Extender Demo rejected building section %s",section.id);
    }else host->log("Vanilla UI Extender Demo needs version 1.6 for building sections.");
    registerShared(api);
    for(int i=0;i<VUE_PLACE_COUNT;++i){
        auto& e=places[i];
        if(i!=VUE_MINIMAP&&
           api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerPlaceTab)+sizeof(api->registerPlaceTab)&&api->registerPlaceTab){
            TsmPlaceTab tab{sizeof(tab),e.id,e.title,e.order,drawReport,&e};
            if(!api->registerPlaceTab(i,&tab))host->log("Vanilla UI Extender Demo rejected tab %s",e.id);
            continue;
        }
        TsmSidebarAction action{sizeof(action),e.id,e.title,e.order,clicked,&e};
        if(!api->registerPlaceAction(i,&action))host->log("Vanilla UI Extender Demo rejected %s",e.id);
    }
    static Example settings{"vue_demo_s",nullptr,L"Settings",0,10,nullptr,
                            L"S   Settings\n\nThis button runs a mod action."};
    const TsmSidebarAction other{sizeof(other),settings.id,settings.title,settings.order,clicked,&settings};
    const bool settingsAdded=api->registerPlaceAction(VUE_SETTINGS,&other)!=0;
    if(!settingsAdded)
        host->log("Vanilla UI Extender Demo needs version 1.25 for the Settings button.");
    // Since 1.21. B shows an icon of the game. The demo needs no copy of that file.
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,useIcon)+sizeof(api->useIcon)&&api->useIcon){
        // Two neighbours let the player check both sides of the common edge.
        static Example help{"vue_demo_help",nullptr,L"Help",0,11,nullptr,
                            L"H   Help\n\nMove the pointer between S and H. Each click must match the tooltip."};
        const TsmSidebarAction second{sizeof(second),help.id,help.title,help.order,clicked,&help};
        if(settingsAdded&&(!api->useIcon(help.id,"editor/maintab_vue_demo_h.png")||
                           !api->registerPlaceAction(VUE_SETTINGS,&second)))
            host->log("Vanilla UI Extender Demo rejected the Help button in Settings.");
        if(!api->useIcon("vue_demo_b","editor/maintab_lines.png"))
            host->log("Vanilla UI Extender Demo cannot use the game icon");
    }else host->log("Vanilla UI Extender Demo needs version 1.21 for game icons.");
    for(auto& e:sidebarExamples){
        TsmSidebarAction action{sizeof(action),e.id,e.title,e.order,clicked,&e};
        if(!api->registerSidebarAction(&action))host->log("Vanilla UI Extender Demo rejected sidebar action %s",e.id);
    }
    bool group10=false,group6=false;
    Example* plumbing=nullptr;
    for(auto& e:examples){
        TsmVanillaUIExtenderItem item{sizeof(item),e.id,e.category,e.section,e.title,e.icon,e.group,e.order,clicked,&e};
        int accepted=!strcmp(e.category,"vue_demo")?api->registerCategoryItem(&item,L"Vanilla UI Extender Demo"):
                     e.nativeTitle?api->registerNative(&item,e.nativeTitle,e.position):api->registerItem(&item);
        if(!accepted)host->log("Vanilla UI Extender Demo rejected item %s",e.id);
        else if(!strcmp(e.id,"vue_demo_10"))group10=true;
        else if(!strcmp(e.id,"vue_demo_6"))group6=true;
        else if(!strcmp(e.id,"vue_demo_5"))plumbing=&e;
    }
    TsmVanillaUIExtenderChoice choices[5]{};
    for(int i=0;i<5;++i){
        auto& e=variants[i];
        choices[i]={e.id,e.icon,clicked,&e};
    }
    if(group10&&!api->registerChoices("vue_demo_10",choices,3))
        host->log("Vanilla UI Extender Demo button 10 remains a direct action");
    if(group6&&!api->registerChoices("vue_demo_6",choices+3,2))
        host->log("Vanilla UI Extender Demo button 6 remains a direct action");
    roads::start(api);
    menuCheck::start(api,plumbing);
    return 0;
}
