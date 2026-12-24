#include <windows.h>
#include <d3d11_1.h>
#include <cstddef>
#include <cstring>
#include <cwchar>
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
void remember(const TsmBuildingFrame* f){
    // The height exists since 1.18.
    const bool height=f->structSize>=offsetof(TsmBuildingFrame,mapY)+sizeof(f->mapY);
    position={true,f->mapX,height?f->mapY:0,f->mapZ};
}
int hasPosition(void*){return position.known;}
void drawSquare(const TsmMapFrame* f,void*){
    if(!position.known||f->structSize<offsetof(TsmMapFrame,lines)+sizeof(f->lines))return;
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
}
// Windows, since 1.18. draw, input and close all run in the display call.
const TsmVanillaUIExtenderApi* service;
bool windowsReady{};
constexpr float windowWidth=260,windowHeight=160,titleHeight=30;
struct DemoWindow {
    const char* id;
    float x,y;
    bool keyboard;
    float scale=1,maxX=100000,maxY=100000,grabX=0,grabY=0;
    unsigned buttons=0;
    bool hover=false,dragging=false;
} demoWindows[]={{"vue_demo.window_one",200,160,false},{"vue_demo.window_two",340,240,true}};
void publishArea(const DemoWindow& w){
    const TsmRect area{w.x,w.y,w.x+windowWidth*w.scale,w.y+windowHeight*w.scale};
    service->setWindowAreas(w.id,&area,1);
}
void release(DemoWindow& w){w.buttons=0;w.hover=w.dragging=false;}
void fill(ID3D11DeviceContext1* context,ID3D11View* target,const TsmWindowFrame& f,
          float x,float y,float width,float height,const float (&color)[4]){
    D3D11_RECT r{LONG(x),LONG(y),LONG(x+width),LONG(y+height)};
    if(r.left<0)r.left=0;
    if(r.top<0)r.top=0;
    if(r.right>LONG(f.width))r.right=LONG(f.width);
    if(r.bottom>LONG(f.height))r.bottom=LONG(f.height);
    if(r.right>r.left&&r.bottom>r.top)context->ClearView(target,color,&r,1);
}
void drawWindow(const TsmWindowFrame* f,void* data){
    auto& w=*static_cast<DemoWindow*>(data);
    if(f->structSize<offsetof(TsmWindowFrame,front)+sizeof(f->front))return;
    w.maxX=f->width-titleHeight*f->scale;
    w.maxY=f->height-titleHeight*f->scale;
    if(w.scale!=f->scale){w.scale=f->scale;publishArea(w);}
    ID3D11DeviceContext1* context{};
    if(FAILED(static_cast<ID3D11DeviceContext*>(f->context)->QueryInterface(__uuidof(ID3D11DeviceContext1),
                                                                            reinterpret_cast<void**>(&context)))){
        static bool logged{};
        if(!logged){logged=true;host->log("Vanilla UI Extender Demo windows need Direct3D 11.1");}
        return;
    }
    auto target=static_cast<ID3D11RenderTargetView*>(f->target);
    constexpr float border[4]{.05f,.05f,.05f,1},frontTitle[4]{.6f,.22f,.13f,1},backTitle[4]{.35f,.35f,.35f,1},
        idle[4]{.9f,.85f,.75f,1},hovered[4]{.55f,.8f,.95f,1},held[4]{.95f,.75f,.15f,1};
    const float s=w.scale,width=windowWidth*s,height=windowHeight*s;
    fill(context,target,*f,w.x,w.y,width,height,border);
    fill(context,target,*f,w.x+2*s,w.y+2*s,width-4*s,titleHeight*s-2*s,f->front?frontTitle:backTitle);
    fill(context,target,*f,w.x+2*s,w.y+titleHeight*s,width-4*s,height-titleHeight*s-2*s,
         w.buttons?held:w.hover?hovered:idle);
    // A dark mark shows which window takes the keyboard.
    if(w.keyboard)fill(context,target,*f,w.x+12*s,w.y+height-24*s,40*s,12*s,border);
    context->Release();
}
void windowInput(const TsmWindowInput* in,void* data){
    auto& w=*static_cast<DemoWindow*>(data);
    if(in->structSize<offsetof(TsmWindowInput,code)+sizeof(in->code))return;
    switch(in->type){
    case VUE_INPUT_MOVE:
        w.hover=true;
        if(w.dragging){
            // Keep a part of the title on the screen.
            const float x=in->x-w.grabX,y=in->y-w.grabY;
            w.x=x<0?0:x>w.maxX?w.maxX:x;
            w.y=y<0?0:y>w.maxY?w.maxY:y;
            publishArea(w);
        }
        break;
    case VUE_INPUT_LEAVE:w.hover=false;break;
    case VUE_INPUT_DOWN:
        w.buttons|=1u<<in->button;
        if(!in->button&&in->y<w.y+titleHeight*w.scale){
            w.dragging=true;
            w.grabX=in->x-w.x;w.grabY=in->y-w.y;
        }
        break;
    case VUE_INPUT_UP:
        w.buttons&=~(1u<<in->button);
        if(!in->button)w.dragging=false;
        break;
    case VUE_INPUT_CHAR:host->log("Vanilla UI Extender Demo %s character %u",w.id,in->code);break;
    case VUE_INPUT_CANCEL:release(w);break;
    }
}
void closeWindow(void* data){
    auto& w=*static_cast<DemoWindow*>(data);
    release(w);
    host->log("Vanilla UI Extender Demo closed %s",w.id);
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
void drawReport(const TsmPlaceFrame* f,void* data){
    auto& e=*static_cast<Example*>(data);
    f->print(f->manager,f->font,f->x,f->y,0xff990000u,L"%ls",e.title);
    f->print(f->manager,f->font,f->x,f->y+25*f->scale,0xff222222u,L"%ls",
        L"This tab belongs to Vanilla UI Extender Demo.");
    f->print(f->manager,f->font,f->x,f->y+50*f->scale,0xff222222u,L"%ls",
        L"Select any tab above to change the view.");
    if(f->place==VUE_ECONOMY)
        if(auto c=tools(f))drawTools(f,c,f->y+80*f->scale,tabCounter);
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
// Sidebar action A opens the two windows. Without them it shows its description.
void openWindows(void* context){
    if(!windowsReady){clicked(context);return;}
    host->log("Vanilla UI Extender Demo clicked %s",static_cast<Example*>(context)->id);
    for(auto& w:demoWindows)service->setWindowOpen(w.id,1);
}
void registerShared(const TsmVanillaUIExtenderApi* api){
    service=api;
    // The field is read only after the size check.
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerTexture)+sizeof(api->registerTexture)&&
       api->registerTexture){
        demoTexture=api->registerTexture("editor/maintab_vue_demo_h.png");
        if(!demoTexture)host->log("Vanilla UI Extender Demo image rejected");
    }else host->log("Vanilla UI Extender Demo needs version 1.16 for drawing tools.");
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerMapLayer)+sizeof(api->registerMapLayer)&&
       api->registerMapLayer){
        const TsmMapLayer layers[]={
            {sizeof(TsmMapLayer),"vue_demo.square",VUE_MAP_BELOW_UI,100,hasPosition,drawSquare,nullptr},
            {sizeof(TsmMapLayer),"vue_demo.label",VUE_MAP_ABOVE_UI,100,hasPosition,drawLabel,nullptr}
        };
        for(const auto& layer:layers)
            if(!api->registerMapLayer(&layer))host->log("Vanilla UI Extender Demo rejected map layer %s",layer.id);
    }else host->log("Vanilla UI Extender Demo needs version 1.17 for map layers.");
    windowsReady=false;
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,setWindowKeyboard)+sizeof(api->setWindowKeyboard)&&
       api->registerWindow&&api->setWindowOpen&&api->setWindowAreas&&api->setWindowKeyboard){
        windowsReady=true;
        for(auto& w:demoWindows){
            const TsmWindow window{sizeof(window),w.id,drawWindow,windowInput,closeWindow,&w};
            if(!api->registerWindow(&window)){
                host->log("Vanilla UI Extender Demo rejected window %s",w.id);
                windowsReady=false;
                continue;
            }
            publishArea(w);
            if(w.keyboard)api->setWindowKeyboard(w.id,1);
        }
    }else host->log("Vanilla UI Extender Demo needs version 1.18 for windows.");
}
}
extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(){return TSM_API_VERSION;}
extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h,TsmPluginInfo* info){
    if(!h||!info||h->apiVersion!=4||h->structSize<offsetof(TsmHost,consume)+sizeof(h->consume)||
       !h->log||!h->consume)return 1;
    host=h;
    info->name="Vanilla UI Extender Demo";
    info->version="1.18.0";
    return 0;
}
extern "C" __declspec(dllexport) int TsmPluginStart(){
    auto api=static_cast<const TsmVanillaUIExtenderApi*>(host->consume(TSM_SERVICE_VANILLA_UI_EXTENDER,TSM_VANILLA_UI_EXTENDER_VERSION));
    if(!api||api->structSize<offsetof(TsmVanillaUIExtenderApi,registerBuildingSection)||!api->registerItem||!api->registerNative||!api->registerCategoryItem||!api->registerSidebarAction||!api->registerChoices||!api->registerPlaceAction){
        host->log("Vanilla UI Extender Demo needs Vanilla UI Extender 1.5. Enable VanillaUIExtender.dll and restart.");
        return 0;
    }
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerBuildingAction)+sizeof(api->registerBuildingAction)
       &&api->registerBuildingAction){
        const TsmBuildingAction action{sizeof(action),"vue_demo_h",L"Demo - Heating plant",100,heatingPlant,
            [](const TsmBuildingFrame* f,void*){
                ++heatingClicks;
                host->log("Vanilla UI Extender Demo heating action %s count=%u",f->asset,heatingClicks);
            },nullptr};
        if(!api->registerBuildingAction(&action))host->log("Vanilla UI Extender Demo heating action rejected");
    }
    if(api->structSize>=offsetof(TsmVanillaUIExtenderApi,registerSatietyPanel)+sizeof(api->registerSatietyPanel)
       &&api->registerSatietyPanel){
        auto satiety=[](double percent,void*)->const wchar_t*{
            static thread_local wchar_t text[5];
            if(!(percent>=0&&percent<=100))return L"--";
            swprintf_s(text,L"%.0f%%",percent);
            return text;
        };
        if(!api->registerSatietyPanel(satiety,nullptr))host->log("Vanilla UI Extender Demo satiety panel rejected");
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
    for(auto& e:sidebarExamples){
        TsmSidebarAction action{sizeof(action),e.id,e.title,e.order,
                                !strcmp(e.id,"vue_demo_a")?openWindows:clicked,&e};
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
