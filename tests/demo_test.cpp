#include <windows.h>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <cmath>
#include "tesmio_api.h"
#include "version.h"
#include "panels/places.h"
#include "demo_load.h"

static menu::Registry registry;
static menu::Sidebar sidebar;
static menu::Place places[VUE_SETTINGS+1];
static TsmBuildingSection sections[7];
static TsmBuildingAction heating{};
static unsigned displayedClicks;
static int registered,lines,actions;
static void printLine(void*,void*,float x,float y,unsigned,const wchar_t* format,...){
    assert(x==112&&y==50+25*lines&&!wcscmp(format,L"%ls"));
    va_list args;
    va_start(args,format);
    auto text=va_arg(args,const wchar_t*);
    if(auto count=wcsstr(text,L"H clicks this session: "))
        assert(swscanf_s(count,L"H clicks this session: %u",&displayedClicks)==1);
    va_end(args);
    ++lines;
}
static bool available,legacy;
static std::string logged;
static void logLine(const char* format,...){
    char buffer[512];
    va_list args;
    va_start(args,format);
    vsnprintf(buffer,sizeof buffer,format,args);
    va_end(args);
    logged+=buffer;
    logged+='\n';
}
static int textureCount,layerCount,iconCount;
static TsmMainMenuAction menuEntry{};
static TsmProblem reported{};
static std::wstring reportedMod,reportedReason;
static HANDLE reportDone;
static int dialogCount;
static TsmMapLayer layers[3];
static TsmMapLayer roadLayer;
static void (*roadReset)(void*),(*beforeRoads)(void*),(*afterRoads)(void*);
static int (*activeGravel)(void*);
static TsmVanillaUIExtenderChoice added[2];
static std::string selectedRoad;
static std::wstring panel;
static void panelPrint(void*,void*,float,float,unsigned,const wchar_t* format,...){
    assert(!wcscmp(format,L"%ls"));
    va_list args;
    va_start(args,format);
    panel+=va_arg(args,const wchar_t*);
    va_end(args);
}
static void (*resetMap)(void*);
static void (*resetMenu)(void*),(*rebuilt)(void*);
static unsigned apiSize=sizeof(TsmVanillaUIExtenderApi);
static const void* consume(const char* name,unsigned version){
    assert(!strcmp(name,TSM_SERVICE_VANILLA_UI_EXTENDER)&&version==1);
    static TsmVanillaUIExtenderApi api{sizeof(api),[](const TsmVanillaUIExtenderItem* p){return int(registry.add(p));},
        [](const TsmVanillaUIExtenderItem* p,int title,int gap){return int(registry.add(p,title,gap));},
        [](const TsmVanillaUIExtenderItem* p,const wchar_t* title){return int(registry.addCategoryItem(p,title));},
        [](const TsmSidebarAction* p){return int(sidebar.add(p));},
        [](const char* parent,const TsmVanillaUIExtenderChoice* opts,unsigned n){
            return int(registry.attach(parent,opts,n,[](menu::List*,menu::Tool* const*){}));
        },[](int target,const TsmSidebarAction* p){
            assert((target>=0&&target<VUE_PLACE_COUNT)||target==VUE_SETTINGS);
            if(legacy&&target==VUE_SETTINGS)return 0; // Versions before 1.25.
            return int(places[target].add(target,p));
        },[](const TsmBuildingSection* s){
            assert(registered<2&&s->structSize==sizeof(*s)&&s->draw);
            sections[registered++]=*s;
            return 1;
        },[](const TsmBuildingSection* s,int pos,const char* anchor,int missing){
            constexpr int positions[]={VUE_AFTER,VUE_TOP,VUE_TOP,VUE_BOTTOM,VUE_AFTER,VUE_AFTER,VUE_BEFORE};
            const char* anchors[]={"mbf.modules","","","","storage","electricity","water_sewage"};
            assert(registered<7&&pos==positions[registered]&&!strcmp(anchor?anchor:"",anchors[registered]));
            assert(missing==(registered?VUE_SKIP:VUE_FALLBACK_BOTTOM));
            sections[registered++]=*s;
            return 1;
        },[](int target,const TsmPlaceTab* tab){
            assert(tab->structSize==sizeof(*tab)&&tab->draw&&tab->userData);
            assert(target>=0&&target<VUE_MINIMAP);
            TsmSidebarAction a{sizeof(a),tab->id,tab->title,tab->order,nullptr,tab->userData};
            return int(places[target].add(target,&a,tab->draw));
        }};
    api.registerBuildingAction=[](const TsmBuildingAction* a){
        assert(a->structSize==sizeof(*a)&&a->click&&a->visible&&!strcmp(a->id,"vue_demo_h"));
        heating=*a;
        ++actions;
        return 1;
    };
    api.registerTexture=[](const char* path){
        assert(!strcmp(path,"editor/maintab_vue_demo_h.png"));
        ++textureCount;
        return 7;
    };
    api.registerRepublicReset=[](const char* id,void (*reset)(void*),void* data){
        if(!strcmp(id,"vue_demo.menu")){resetMenu=reset;return 1;}
        if(!strcmp(id,"vue_demo.roads")){roadReset=reset;return 1;}
        assert(!strcmp(id,"vue_demo.map")&&reset&&!data);
        resetMap=reset;
        return 1;
    };
    api.registerMapLayer=[](const TsmMapLayer* p){
        if(!strcmp(p->id,"vue_demo.roads")){roadLayer=*p;return 1;}
        assert(layerCount<3&&p->structSize==sizeof(*p)&&p->draw&&p->visible);
        layers[layerCount++]=*p;
        return 1;
    };
    api.registerMainMenuAction=[](const TsmMainMenuAction* a){menuEntry=*a;return 1;};
    api.useIcon=[](const char* id,const char* path){
        assert(!sidebar.count);
        if(!strcmp(id,"vue_demo_help"))assert(!strcmp(path,"editor/maintab_vue_demo_h.png"));
        else assert(!strcmp(id,"vue_demo_b")&&!strcmp(path,"editor/maintab_lines.png"));
        ++iconCount;
        return 1;
    };
    api.reportProblem=[](const TsmProblem* p){
        reported=*p;reportedMod=p->mod;reportedReason=p->reason;
        SetEvent(reportDone);
        return 1;
    };
    api.structSize=available&&legacy?unsigned(offsetof(TsmVanillaUIExtenderApi,registerBuildingSectionAt)):apiSize;
    return available?&api:nullptr;
}
// A canvas that records the calls of the demo.
static int fills,strokes,images,buttons,tooltips,texts;
static bool click,over,clickLoad;
static std::wstring lastText,loadLabel;
static void anyPrint(void*,void*,float,float,unsigned,const wchar_t* format,...){
    va_list args;
    va_start(args,format);
    lastText=va_arg(args,const wchar_t*);
    va_end(args);
    ++texts;
}
static const TsmCanvas canvas{sizeof(TsmCanvas),1,
    [](const TsmCanvas*,float,float,float,float,unsigned){++fills;},
    [](const TsmCanvas*,float,float,float,float,float,unsigned){++strokes;},
    [](const TsmCanvas*,int texture,float,float,float,float,unsigned){assert(texture==7);++images;},
    [](const TsmCanvas*,float,float,float,float){return int(over);},
    [](const TsmCanvas*,float,float,float,float){return 0;},
    [](const TsmCanvas*,float,float,float,float,const wchar_t* label){
        assert(label&&*label);++buttons;
        if(wcsncmp(label,L"Map lines: ",11))return int(click);
        loadLabel=label;
        return int(clickLoad);
    },
    [](const TsmCanvas*,const wchar_t* text){assert(text&&*text);++tooltips;}};
static void testTools(const TsmBuildingSection& details,const menu::Place& economy){
    TsmBuildingFrame f{};
    f.structSize=sizeof f;f.asset="plant";f.x=100;f.y=50;f.scale=2;f.print=anyPrint;
    const float plain=details.draw(&f,nullptr);
    f.canvas=&canvas;
    fills=strokes=images=buttons=tooltips=0;logged.clear();
    assert(details.draw(&f,nullptr)==plain+135*2);
    assert(loadLabel==L"Map lines: 0");
    assert(fills==1&&strokes==1&&images==1&&buttons==2&&!tooltips&&lastText==L"Button clicks: 0"&&logged.empty());
    click=over=true;
    assert(details.draw(&f,nullptr)==plain+135*2&&tooltips==1&&lastText==L"Button clicks: 1");
    assert(logged.find("button in building section count=1")!=std::string::npos);
    click=over=false;
    details.draw(&f,nullptr);
    assert(lastText==L"Button clicks: 1");
    // A frame of an older extender ends before the canvas.
    f.structSize=unsigned(offsetof(TsmBuildingFrame,canvas));
    buttons=0;
    assert(details.draw(&f,nullptr)==plain&&!buttons);
    TsmPlaceFrame tab{};
    tab.structSize=sizeof tab;tab.place=VUE_ECONOMY;tab.x=112;tab.y=50;tab.scale=1;tab.print=anyPrint;
    tab.canvas=&canvas;
    auto& action=economy.entries.actions[0];
    click=true;logged.clear();loadLabel.clear();
    action.draw(&tab,action.context);
    assert(buttons==1&&loadLabel.empty()&&lastText==L"Button clicks: 1"&&
           logged.find("button in economy tab count=1")!=std::string::npos);
    tab.place=VUE_LINES;
    action.draw(&tab,action.context);
    assert(buttons==1);
    click=false;
    puts("PASS drawing tools, click count, tooltip, section height and old frames");
}
// Synthetic timestamps with 1000 ticks in one second, so that one tick is 1 ms.
static void testMeter(){
    LoadMeter m;
    m.frequency=1000;
    long long now=5000;
    auto run=[&](int frames,int interval,int call){
        int written=0;
        for(int i=0;i<frames;++i){
            m.call(call);
            now+=interval;
            written+=m.frame(now);
        }
        return written;
    };
    assert(!m.frame(now));
    // The warm-up frames have a different time. They must not change the average.
    assert(!run(LoadMeter::warmUp,500,400)&&!m.windows);
    assert(!run(60,10,2)&&!m.windows);
    // A pause or a load is longer than 1 s.
    assert(!run(5,1001,900)&&!m.windows);
    assert(run(59,20,4)==0&&run(1,20,4)==1);
    assert(m.windows==1&&m.frameMs==15&&m.callMs==3);
    // Three log lines only. The average stays current.
    assert(run(240,10,1)==2&&m.windows==3);
    assert(run(120,30,5)==0&&m.windows==4&&m.frameMs==30&&m.callMs==5);
    assert(!run(50,900,800));
    m.reset();
    assert(m.frequency==1000&&!m.windows&&!m.frames);
    assert(!m.frame(now));
    assert(!run(LoadMeter::warmUp+LoadMeter::window-1,7,1)&&!m.windows);
    assert(run(1,7,1)==1&&m.frameMs==7&&m.callMs==1);
    puts("PASS load meter, warm-up, long intervals, averages, reset and log limit");
}
static const TsmMapLine* loadList;
static unsigned loadCount;
static int loadCalls;
static float centreX;
static std::wstring mapTexts;
static void testLoad(const TsmBuildingSection& details,const TsmMapFrame& base){
    const auto& square=layers[0];
    const auto& label=layers[1];
    const auto& load=layers[2];
    assert(!strcmp(load.id,"vue_demo.load")&&load.phase==VUE_MAP_BELOW_UI&&load.order==110);
    TsmMapFrame map=base;
    map.scale=1;
    map.toScreen=[](const TsmMapFrame*,float,float,float,float* sx,float* sy){*sx=10;*sy=20;return 1;};
    map.print=[](void*,void*,float,float,unsigned,const wchar_t* format,...){
        va_list args;
        va_start(args,format);
        mapTexts+=va_arg(args,const wchar_t*);
        mapTexts+=L'|';
        va_end(args);
    };
    map.lines=[](const TsmMapFrame*,const TsmMapLine* list,unsigned n){
        loadList=list;loadCount=n;++loadCalls;
    };
    TsmBuildingFrame f{};
    f.structSize=sizeof f;f.asset="plant";f.scale=1;f.print=anyPrint;f.canvas=&canvas;
    f.mapX=centreX=1000;f.mapY=35;f.mapZ=-2000;
    auto next=[&](const wchar_t* before){
        clickLoad=true;
        details.draw(&f,nullptr);
        clickLoad=false;
        assert(loadLabel==before);
    };
    auto check=[&](unsigned count){
        assert(load.visible(load.userData));
        loadCalls=0;
        load.draw(&map,load.userData);
        assert(loadCalls==1&&loadCount==count);
        for(unsigned i=0;i<count;++i){
            const auto& l=loadList[i];
            for(float v:{l.x1,l.y1,l.z1,l.x2,l.y2,l.z2,l.thickness})assert(std::isfinite(v));
            assert(l.x1>=centreX-50&&l.x2<=centreX+50&&l.z1>=-2050&&l.z2<=-1950&&l.z1==l.z2);
            assert(std::fabs(l.x2-l.x1-.8f)<.01f&&l.y1==35&&l.y2==35&&l.thickness>0);
        }
    };
    // Draw frames of the square layer and count the log lines.
    auto run=[&](int frames){
        logged.clear();
        for(int i=0;i<frames;++i){
            square.draw(&base,square.userData);
            if(load.visible(load.userData))load.draw(&map,load.userData);
        }
        int written=0;
        for(size_t at=0;(at=logged.find("Vanilla UI Extender Demo map lines=",at))!=std::string::npos;++at)++written;
        return written;
    };
    auto text=[&]{
        mapTexts.clear();
        label.draw(&map,label.userData);
        return mapTexts;
    };
    details.draw(&f,nullptr);
    assert(loadLabel==L"Map lines: 0"&&!load.visible(load.userData));
    loadCalls=0;
    load.draw(&map,load.userData);
    assert(!loadCalls);
    constexpr int full=1+LoadMeter::warmUp+LoadMeter::window;
    next(L"Map lines: 0");
    check(1000);
    assert(text()==L"Demo map layer|measuring|");
    // The reset after the count change gives a new warm-up.
    next(L"Map lines: 1000");
    next(L"Map lines: 10000");
    next(L"Map lines: 0");
    assert(!run(full-1)&&text()==L"Demo map layer|measuring|");
    assert(run(1)==1&&logged.find("map lines=1000 frame=")!=std::string::npos);
    assert(logged.find(" ms lines call=")!=std::string::npos);
    assert(text().find(L"|1000 lines: frame ")!=std::wstring::npos);
    assert(run(5*LoadMeter::window)==2);
    next(L"Map lines: 1000");
    check(10000);
    assert(text()==L"Demo map layer|measuring|");
    assert(run(full)==1&&logged.find("map lines=10000 ")!=std::string::npos);
    // A new position builds the list again.
    f.mapX=centreX=3000;
    details.draw(&f,nullptr);
    check(10000);
    f.mapX=centreX=1000;
    details.draw(&f,nullptr);
    check(10000);
    next(L"Map lines: 10000");
    assert(!load.visible(load.userData));
    assert(run(full)==1&&logged.find("map lines=0 ")!=std::string::npos&&
           logged.find("lines call=0.000 ms")!=std::string::npos);
    for(int events:{1,2}){ // Direct load, then a return to the main menu and a load.
        next(L"Map lines: 0");
        next(L"Map lines: 1000");
        check(10000);
        assert(run(full+10)==1);
        for(int i=0;i<events;++i){
            resetMap(nullptr);
            loadCalls=0;
            for(auto& layer:layers){
                assert(!layer.visible(layer.userData));
                layer.draw(&map,layer.userData);
            }
            assert(!loadCalls&&text().empty());
        }
        details.draw(&f,nullptr);
        assert(loadLabel==L"Map lines: 0"&&!load.visible(load.userData));
        assert(!run(full-1)&&text()==L"Demo map layer|measuring|"&&run(1)==1);
    }
    puts("PASS republic reset clears demo layers, stress count and partial timing window");
    puts("PASS map line load test, count cycle, one lines call, lines in the square, rebuild and log limit");
}
static int lineCalls,projected;
static void testMap(const TsmBuildingSection& details){
    assert(layerCount==3&&layers[0].phase==VUE_MAP_BELOW_UI&&layers[1].phase==VUE_MAP_ABOVE_UI);
    TsmMapFrame map{};
    map.structSize=sizeof map;map.print=anyPrint;
    map.lines=[](const TsmMapFrame*,const TsmMapLine* list,unsigned n){
        assert(n==4);
        for(unsigned i=0;i<n;++i){
            assert(list[i].x1>=950&&list[i].x2<=1050&&list[i].z1>=-2050&&list[i].z2<=-1950);
            assert(std::fabs(list[i].x2-list[i].x1)+std::fabs(list[i].z2-list[i].z1)==100);
            assert(list[i].x2==list[(i+1)%4].x1&&list[i].z2==list[(i+1)%4].z1&&list[i].thickness>0&&list[i].y1==35&&list[i].y2==35);
        }
        ++lineCalls;
    };
    map.toScreen=[](const TsmMapFrame*,float x,float y,float z,float* sx,float* sy){
        assert(x==1000&&y==35&&z==-2000);*sx=10;*sy=20;++projected;return 1;
    };
    TsmBuildingFrame f{};
    f.structSize=sizeof f;f.asset="plant";f.scale=1;f.print=anyPrint;
    f.mapX=1000;f.mapY=35;f.mapZ=-2000;
    details.draw(&f,nullptr);
    for(int i=0;i<2;++i)assert(layers[i].visible(layers[i].userData));
    assert(!layers[2].visible(layers[2].userData));
    lineCalls=projected=texts=0;
    layers[0].draw(&map,layers[0].userData);
    layers[1].draw(&map,layers[1].userData);
    assert(lineCalls==1&&projected==1&&texts==2&&lastText==L"measuring");
    puts("PASS map layers, square position and projected label");
    testLoad(details,map);
}
// The test must not open a window. Replace the MessageBoxW import of the demo.
static int WINAPI fakeMessageBox(HWND,const wchar_t* text,const wchar_t*,UINT){
    if(wcsstr(text,L"5   Plumbing / Water")==text){
        SetEvent(reportDone);
        return IDOK;
    }
    assert(!wcscmp(text,L"You opened this dialog from the main menu."));
    ++dialogCount;
    return IDOK;
}
static void replaceMessageBox(HMODULE module){
    auto base=reinterpret_cast<unsigned char*>(module);
    auto nt=reinterpret_cast<IMAGE_NT_HEADERS*>(base+reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto import=reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
        base+nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for(;import->Name;++import){
        auto names=reinterpret_cast<IMAGE_THUNK_DATA*>(base+import->OriginalFirstThunk);
        auto slots=reinterpret_cast<IMAGE_THUNK_DATA*>(base+import->FirstThunk);
        for(;names->u1.AddressOfData;++names,++slots){
            if(IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)||
               strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base+names->u1.AddressOfData)->Name,"MessageBoxW"))continue;
            DWORD old;
            auto changed=VirtualProtect(slots,sizeof *slots,PAGE_READWRITE,&old);
            assert(changed);
            slots->u1.Function=reinterpret_cast<ULONGLONG>(&fakeMessageBox);
            VirtualProtect(slots,sizeof *slots,old,&old);
            return;
        }
    }
    assert(!"MessageBoxW import not found");
}
static void testReport(HMODULE dll){
    assert(menuEntry.onClick);
    replaceMessageBox(dll);
    menuEntry.onClick(menuEntry.userData);
    assert(WaitForSingleObject(reportDone,5000)==WAIT_OBJECT_0&&dialogCount==1);
    HMODULE target=nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(reported.target),&target);
    assert(target==dll&&!reported.site&&reported.structSize==sizeof(TsmProblem));
    assert(reportedMod==L"Vanilla UI Extender Demo"&&reportedReason==L"This is a test message. No mod has a problem.");
    // An extender before 1.20 has no report function.
    auto api=const_cast<TsmVanillaUIExtenderApi*>(static_cast<const TsmVanillaUIExtenderApi*>(
        consume(TSM_SERVICE_VANILLA_UI_EXTENDER,1)));
    api->structSize=unsigned(offsetof(TsmVanillaUIExtenderApi,reportProblem));
    ResetEvent(reportDone);
    Sleep(200); // The first dialog thread must end.
    menuEntry.onClick(menuEntry.userData);
    assert(WaitForSingleObject(reportDone,500)==WAIT_TIMEOUT&&dialogCount==2);
    api->structSize=sizeof *api;
    puts("PASS test report after the main menu dialog, with a target in the demo DLL");
}
static void checkIcon(const char* path){
    DWORD attributes=GetFileAttributesA(path);
    if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&FILE_ATTRIBUTE_DIRECTORY)){
        std::fprintf(stderr,"FAIL missing demo icon %s\n",path);
        std::exit(1);
    }
}
static void startDemo(TsmPluginStartFn start,bool oldApi,const TsmVanillaUIExtenderItem* first=nullptr){
    registry={};
    sidebar={};
    for(auto& place:places)place={};
    menuEntry={};
    resetMap=resetMenu=rebuilt=nullptr;
    legacy=oldApi;
    registered=actions=textureCount=layerCount=iconCount=0;
    logged.clear();
    if(first)assert(registry.add(first));
    assert(!start());
    for(const char* missing:{"1.16 for drawing tools","1.26.1 and republic resets","1.21 for game icons",
                             "1.25 for the Settings button"})
        assert((logged.find(missing)!=std::string::npos)==legacy);
    assert(textureCount==(legacy?0:1)&&layerCount==(legacy?0:3)&&iconCount==(legacy?0:2));
    assert(registered==(legacy?2:7)&&actions==(legacy?0:1));
    assert(sidebar.count==2&&places[VUE_SETTINGS].entries.count==(legacy?0:2));
    assert(bool(resetMap)==!legacy);
}
static void testLegacy(){
    assert(registry.buttons.size()==12&&registry.choices.size()==5&&registry.customCount==1);
    assert(!strcmp(sections[0].id,"vue_demo.plant")&&!strcmp(sections[1].id,"vue_demo.details"));
    assert(sections[0].visible&&!sections[1].visible&&sections[0].order>sections[1].order);
    for(int i=0;i<VUE_PLACE_COUNT;++i){
        auto& row=places[i].entries;
        assert(row.count==1&&row.actions[0].click&&!row.actions[0].draw&&row.actions[0].context);
    }
    puts("PASS legacy building sections and panel actions without tabs or map layers");
}
static void testSections(){
    const auto& plant=sections[0];
    const auto& details=sections[1];
    const auto& top=sections[2];
    assert(!strcmp(top.id,"vue_demo.top")&&!wcscmp(top.title,L"Demo - Top"));
    assert(top.order<details.order&&!top.visible);
    assert(plant.order>100&&details.order<100&&!details.visible&&plant.visible);
    TsmBuildingFrame frame{};
    frame.x=100;frame.y=50;frame.scale=1;frame.print=printLine;
    for(int i=2;i<registered;++i){
        lines=0;
        assert(sections[i].draw(&frame,sections[i].userData)==25&&lines==1);
    }
    frame.asset="factory_with_a_long_asset_name";
    lines=0;
    assert(!plant.visible(&frame,nullptr)&&details.draw(&frame,nullptr)==75&&lines==3);
    checkIcon("editor/maintab_vue_demo_h.png");
    frame.asset="heating_endstation_big";
    assert(!heating.visible(&frame,heating.userData));
    unsigned expectedClicks=0;
    for(auto asset:{"heating_plant_small","heating_plant_big"}){
        frame.asset=asset;
        assert(heating.visible(&frame,heating.userData));
        heating.click(&frame,heating.userData);
        ++expectedClicks;
        displayedClicks=~0u;
        lines=0;
        assert(plant.visible(&frame,nullptr)&&plant.draw(&frame,nullptr)==75&&lines==3);
        assert(displayedClicks==expectedClicks);
        lines=0;
        assert(details.draw(&frame,nullptr)==50&&lines==2);
    }
    puts("PASS building section order, plant filter and variable row heights");
    testTools(details,places[VUE_ECONOMY]);
}
static void testPlaces(){
    for(int i=0;i<VUE_PLACE_COUNT;++i){
        const auto& row=places[i].entries;
        assert(row.count==1);
        const auto& a=row.actions[0];
        assert(a.context&&a.key[9]=="evlorm"[i]);
        assert(bool(a.draw)==(i!=VUE_MINIMAP)&&bool(a.click)==(i==VUE_MINIMAP));
        if(a.draw){
            TsmPlaceFrame body{};
            body.place=i;body.x=112;body.y=50;body.scale=1;body.print=printLine;
            lines=0;
            a.draw(&body,a.context);
            assert(lines==3);
        }
        char file[128];
        sprintf_s(file,"editor/maintab_%s.png",a.key);
        checkIcon(file);
    }
    const auto& settings=places[VUE_SETTINGS].entries.actions[0];
    assert(settings.click&&settings.context&&!settings.draw&&!strcmp(settings.key,"vue_demo_s"));
    assert(!wcscmp(settings.title,L"Settings"));
    checkIcon("editor/maintab_vue_demo_s.png");
    const auto& help=places[VUE_SETTINGS].entries.actions[1];
    assert(help.click&&help.context!=settings.context&&!strcmp(help.key,"vue_demo_help"));
    assert(!wcscmp(help.title,L"Help")&&help.order==settings.order+1);
    checkIcon("editor/maintab_vue_demo_h.png");
    puts("PASS adjacent Settings actions have distinct titles, icons and contexts");
    for(int i=0;i<2;++i){
        const auto& action=sidebar.actions[i];
        assert(action.click&&action.context&&action.order==(2-i)*10);
        assert(!strcmp(action.key,i?"vue_demo_a":"vue_demo_b"));
        assert(!wcscmp(action.title,i?L"Vanilla UI Extender Demo A":L"Vanilla UI Extender Demo B"));
        char path[128];
        sprintf_s(path,"editor/maintab_%s.png",action.key);
        checkIcon(path);
    }
    assert(sidebar.actions[1].click==sidebar.actions[0].click);
    puts("PASS two sidebar actions and seven panel locations");
}
static std::vector<std::string> menuOrder(){
    registry.seal();
    assert(registry.buttons.size()==13&&registry.choices.size()==5&&registry.customCount==1);
    std::vector<std::string> order;
    for(const auto& button:registry.buttons){
        order.emplace_back(button.tool.name);
        for(int j=0;j<button.choiceCount;++j)
            order.emplace_back(registry.choices[button.firstChoice+j].tool.name);
    }
    return order;
}
static void testMenu(const char* damId){
    const int titles[]={0,0,0,0,0,0x10633,0x105d3,0x105d9,0x105eb,0x105ef};
    const int gaps[]={0,0,0,0,0,-1,1,-1,0,-1};
    int plumbing=0,dams=0,categoryItems=0;
    assert(!wcscmp(registry.custom[0].title,L"Vanilla UI Extender Demo"));
    checkIcon("editor/bottomtab_vue_demo.png");
    bool seen[13]{};
    for(auto& b:registry.buttons){
        if(!strcmp(b.tool.name,damId)){assert(dams==1);++dams;continue;}
        int number=0;
        assert(sscanf_s(b.tool.name,"vue_demo_%d",&number)==1);
        assert(number>=1&&number<=12&&!seen[number]);
        seen[number]=true;
        char icon[64];
        sprintf_s(icon,"gui/vue_demo_%d.png",number);
        assert(!strcmp(icon,b.tool.icon)&&b.click&&b.context);
        checkIcon(icon);
        int expected=number==10?3:number==6?2:0;
        assert(b.choiceCount==expected);
        for(int j=0;j<expected;++j){
            auto& child=registry.choices[b.firstChoice+j];
            int value=(number==10?13:16)+j;
            char key[64],path[64];
            sprintf_s(key,"vue_demo_%d",value);
            sprintf_s(path,"gui/vue_demo_%d.png",value);
            assert(!strcmp(child.tool.name,key)&&!strcmp(child.tool.icon,path));
            assert(child.click&&child.context);
            checkIcon(path);
        }
        if(number>=10){
            assert(b.category==&registry.custom[0].category&&number==10+categoryItems++);
            assert(!wcscmp(b.title,number==12?L"Inspection":L"Planning"));
            continue;
        }
        assert(b.nativeTitle==titles[number]);
        if(number==2||number==3){
            assert(b.category==menu::lookup("electric")&&!strcmp(b.section,"waterworks.dams"));
            assert(!wcscmp(b.title,L"Dams")&&b.sectionOrder==100);
            assert(dams==(number==2?0:2));
            ++dams;
        }else if(number==1||number==4){
            assert(b.category==menu::lookup("water")&&number==(plumbing?4:1));
            ++plumbing;
            assert(!wcscmp(b.title,number==1?L"Demo A":L"Demo B"));
        }else assert(b.position==gaps[number]);
    }
    assert(plumbing==2&&dams==3&&categoryItems==3);
    puts("PASS five native targets, new category, five choices and all demo icons");
}
static void testRoads(TsmPluginStartFn start){
    auto a=const_cast<TsmVanillaUIExtenderApi*>(static_cast<const TsmVanillaUIExtenderApi*>(
        consume(TSM_SERVICE_VANILLA_UI_EXTENDER,1)));
    a->enableNativeTools=[](){return 1;};
    a->registerConstructionDraw=[](const char*,void(*before)(void*),void(*after)(void*),void*){
        beforeRoads=before;afterRoads=after;return 1;
    };
    a->getActiveNativeToolId=[](char* dest,unsigned size){
        strcpy_s(dest,size,selectedRoad.c_str());return int(!selectedRoad.empty());
    };
    a->hasNativeTool=[](const char* id){assert(!strcmp(id,"road_panel"));return 0;};
    a->isNativeToolActive=[](const char* id){return int(selectedRoad==id);};
    a->selectNativeTool=[](const char* id){selectedRoad=id;return int(selectedRoad!="road_mud");};
    a->setNativeToolIcon=[](const char* id,const char* path){
        assert(!strcmp(id,"road_gravel")&&!strcmp(path,"gui/vue_demo_gravel.png"));checkIcon(path);return 1;
    };
    a->setNativeToolActiveIcon=[](const char* id,const char* path,int(*fn)(void*),void*){
        assert(!strcmp(id,"road_gravel")&&!strcmp(path,"gui/vue_demo_gravel_active.png"));
        checkIcon(path);activeGravel=fn;return 1;
    };
    a->addNativeChoice=[](const char* category,const char* parent,const TsmVanillaUIExtenderChoice* c,int gap){
        assert(!strcmp(category,"roads")&&!strcmp(parent,"road_asphalt")&&gap==-1);
        int i=!strcmp(c->id,"vue_demo_21")?0:1;
        assert(!i||!strcmp(c->id,"vue_demo_22"));
        checkIcon(c->icon);added[i]=*c;return i+1;
    };
    a->hideNativeChoice=[](const char* category,const char* parent,const char* child){
        assert(!strcmp(category,"roads")&&!strcmp(parent,"road_asphalt")&&!strcmp(child,"road_panel"));return 3;
    };
    a->getNativeChoiceStatus=[](int h){return int(h==2?VUE_CHOICE_FULL:VUE_CHOICE_APPLIED);};
    startDemo(start,false);
    assert(registry.buttons.size()==15&&roadLayer.draw&&roadReset&&beforeRoads&&afterRoads&&activeGravel);
    TsmCanvas c{};c.structSize=sizeof c;
    c.fillRect=[](const TsmCanvas*,float,float,float,float,unsigned){};
    TsmMapFrame frame{sizeof frame,VUE_MAP_ABOVE_UI,1280,720,1,nullptr,nullptr,panelPrint,&c};
    auto render=[&](){panel.clear();roadLayer.draw(&frame,nullptr);};
    beforeRoads(nullptr);afterRoads(nullptr);
    render();
    assert(panel.find(L"Before 1    After 1    Errors 0")!=panel.npos);
    assert(panel.find(L"21 Applied    22 Full    Hide panel Applied")!=panel.npos);
    const char* names[]={"road_asphalt","road_gravel","road_mud"};
    for(int i=0;i<3;++i){
        auto& b=registry.buttons[12+i];checkIcon(b.tool.icon);
        b.click(b.context);assert(selectedRoad==names[i]&&activeGravel(nullptr)==(i==1));
    }
    render();assert(panel.find(L"Last 20    Blocked")!=panel.npos);
    for(auto& choice:added)choice.onClick(choice.userData);
    afterRoads(nullptr);render();
    assert(panel.find(L"Errors 1")!=panel.npos&&panel.find(L"Last 22    OK    Clicks 5")!=panel.npos);
    roadReset(nullptr);render();
    assert(panel.find(L"Before 0    After 0    Errors 0")!=panel.npos&&panel.find(L"Last ")==panel.npos);
    puts("PASS native road panel, draw order, shortcuts, blocked selection, icon states, edits and reset");
}
static void testMenuResults(TsmPluginStartFn start){
    using Api=TsmVanillaUIExtenderApi;
    auto a=const_cast<Api*>(static_cast<const Api*>(consume(TSM_SERVICE_VANILLA_UI_EXTENDER,1)));
    static int limit=VUE_NO_FIXED_LIMIT,status=VUE_MENU_PENDING,queries,fallbacks;
    static bool press;
    a->getCapability=[](int key)->int{
        ++queries;
        if(key==VUE_LIMIT_CHOICES_PER_BUTTON)return 128;
        if(key==VUE_LIMIT_SHARED_CHOICES)return limit;
        assert(key==VUE_FEATURE_MENU_RESULTS);
        return 1;
    };
    a->getItemStatus=[](const char* id){assert(!strcmp(id,"vue_demo_5"));return status;};
    a->registerMenuRebuilt=[](const char* id,void(*fn)(void*),void*){
        assert(!strcmp(id,"vue_demo.menu")&&fn);
        rebuilt=fn;
        return 1;
    };
    TsmCanvas c=canvas;
    c.button=[](const TsmCanvas*,float,float,float,float,const wchar_t* label){
        if(wcscmp(label,L"Open demo button 5"))return 0;
        ++fallbacks;
        return int(press);
    };
    TsmPlaceFrame f{};
    f.structSize=sizeof f;f.scale=1;f.place=VUE_ECONOMY;f.print=panelPrint;f.canvas=&c;
    auto render=[&](bool fallback){
        panel.clear();
        fallbacks=0;
        auto& tab=places[VUE_ECONOMY].entries.actions[0];
        tab.draw(&f,tab.context);
        assert(fallbacks==int(fallback));
    };
    apiSize=unsigned(offsetof(Api,getCapability)); // 1.28 has no query fields.
    startDemo(start,false);
    render(false);
    assert(!queries&&!rebuilt&&panel.find(L"Menu builds")==panel.npos);
    apiSize=unsigned(offsetof(Api,getItemStatus));
    limit=128;
    startDemo(start,false);
    render(false);
    assert(!rebuilt&&panel.find(L"Shared choices    128")!=panel.npos);
    apiSize=sizeof(Api);
    limit=VUE_NO_FIXED_LIMIT;
    TsmVanillaUIExtenderItem other{sizeof other,"vue_demo_5","water","other",L"Other",
        "gui/other.png",1,1,[](void*){},nullptr};
    startDemo(start,false,&other);
    render(false);
    assert(!rebuilt&&panel.find(L"Registration rejected")!=panel.npos);
    startDemo(start,false);
    render(false);
    assert(resetMenu&&rebuilt&&panel.find(L"Choices per button 128")!=panel.npos);
    assert(panel.find(L"Shared choices    No fixed limit")!=panel.npos);
    assert(panel.find(L"Menu builds 0    Button 5    Pending")!=panel.npos);
    status=VUE_MENU_CATEGORY_FULL;
    rebuilt(nullptr);
    ResetEvent(reportDone);
    press=true;
    render(true);
    press=false;
    assert(WaitForSingleObject(reportDone,5000)==WAIT_OBJECT_0);
    assert(panel.find(L"Category full")!=panel.npos&&logged.find("clicked vue_demo_5")!=logged.npos);
    resetMenu(nullptr);
    render(false);
    status=VUE_MENU_PRESENT;
    rebuilt(nullptr);
    render(false);
    assert(panel.find(L"Menu builds 2    Button 5    Present")!=panel.npos);
    for(int value:{VUE_MENU_UNKNOWN,VUE_MENU_CONFLICT,VUE_MENU_BUILD_FAILED}){
        status=value;
        rebuilt(nullptr);
        render(false);
    }
    puts("PASS capability limits, older tables, duplicate IDs, menu fallback action, recovery and reset");
}
int main(){
    testMeter();
    reportDone=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    auto dll=LoadLibraryW(L".\\VanillaUIExtenderDemo.dll");
    assert(dll);
    auto init=(TsmPluginInitFn)GetProcAddress(dll,TSM_EXPORT_INIT);
    auto start=(TsmPluginStartFn)GetProcAddress(dll,TSM_EXPORT_START);
    auto version=(TsmPluginApiVersionFn)GetProcAddress(dll,TSM_EXPORT_APIVERSION);
    assert(init&&start&&version&&version()==4);
    TsmHost h{};
    h.structSize=sizeof(h);h.apiVersion=4;h.log=logLine;h.consume=consume;
    TsmPluginInfo info{};
    assert(!init(&h,&info)&&!strcmp(info.name,"Vanilla UI Extender Demo")&&!strcmp(info.version,VUE_VERSION));
    assert(!start()&&registry.buttons.empty()&&sidebar.count==0);
    available=true;
    TsmVanillaUIExtenderItem dam{sizeof(dam),"waterworks_dam","electric","waterworks.dams",
        L"Dams","gui/waterworks_dam.png",100,10,[](void*){},nullptr};
    startDemo(start,true);
    testLegacy();
    for(auto key:{"vue_demo_10","vue_demo_6"}){
        auto other=dam;
        other.id=key;
        startDemo(start,false,&other);
        assert(logged.find(std::string("rejected item ")+key)!=std::string::npos);
        assert(!registry.buttons[0].choiceCount&&registry.buttons[0].click==other.onClick);
        assert(registry.choices.size()==(!strcmp(key,"vue_demo_10")?2u:3u));
        startDemo(start,false);
        assert(!registry.add(&other)&&registry.choices.size()==5);
    }
    puts("PASS duplicate parent IDs keep the first mod's button and choices in either order");

    startDemo(start,false,&dam);
    const auto order=menuOrder();
    testMenu(dam.id);
    // Check map visibility before the first building section draws.
    for(const auto& layer:layers)assert(!layer.visible(layer.userData));
    testMap(sections[1]);
    testSections();
    testPlaces();

    startDemo(start,false);
    assert(registry.add(&dam));
    assert(menuOrder()==order);
    puts("PASS same construction menu and choices in both Dam registration orders");
    testReport(dll);
    testRoads(start);
    testMenuResults(start);
    CloseHandle(reportDone);
}
