#include <windows.h>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <cmath>
#include "tesmio_api.h"
#include "places.h"
#include "demo_load.h"

static menu::Registry registry;
static menu::Sidebar sidebar;
static menu::Place places[VUE_SETTINGS+1];
static TsmBuildingSection sections[7];
static TsmBuildingAction heating{};
static unsigned displayedClicks,expectedClicks;
static int registered,lines,panels,actions;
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
            TsmSidebarAction a{sizeof(a),tab->id,tab->title,tab->order,[](void*){},tab->userData};
            auto& place=places[target];
            assert(place.add(target,&a));
            place.entries.actions[0].draw=tab->draw;
            return 1;
        }};
    api.registerBuildingAction=[](const TsmBuildingAction* a){
        assert(a->structSize==sizeof(*a)&&a->click&&a->visible&&!strcmp(a->id,"vue_demo_h"));
        assert(GetFileAttributesA("editor/maintab_vue_demo_h.png")!=INVALID_FILE_ATTRIBUTES);
        TsmBuildingFrame f{};
        f.asset="heating_plant_small";assert(a->visible(&f,a->userData));
        f.asset="heating_plant_big";assert(a->visible(&f,a->userData));
        f.asset="heating_endstation_big";assert(!a->visible(&f,a->userData));
        heating=*a;
        ++actions;
        return 1;
    };
    api.registerSatietyPanel=[](const wchar_t* (*value)(double,void*),void* data){
        assert(!wcscmp(value(71.44,data),L"71%"));
        assert(!wcscmp(value(100,data),L"100%"));
        assert(!wcscmp(value(-1,data),L"--"));
        ++panels;
        return 1;
    };
    api.registerTexture=[](const char* path){
        assert(!strcmp(path,"editor/maintab_vue_demo_h.png")&&GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);
        ++textureCount;
        return 7;
    };
    api.registerMapLayer=[](const TsmMapLayer* p){
        assert(layerCount<3&&p->structSize==sizeof(*p)&&p->draw&&p->visible);
        layers[layerCount++]=*p;
        return 1;
    };
    api.registerMainMenuAction=[](const TsmMainMenuAction* a){menuEntry=*a;return 1;};
    api.useIcon=[](const char* id,const char* path){
        assert(!strcmp(id,"vue_demo_b")&&!strcmp(path,"editor/maintab_lines.png")&&!sidebar.count);
        ++iconCount;
        return 1;
    };
    api.reportProblem=[](const TsmProblem* p){
        reported=*p;reportedMod=p->mod;reportedReason=p->reason;
        SetEvent(reportDone);
        return 1;
    };
    api.structSize=available&&legacy?unsigned(offsetof(TsmVanillaUIExtenderApi,registerBuildingSectionAt)):sizeof(api);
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
    assert(!init(&h,&info)&&!strcmp(info.name,"Vanilla UI Extender Demo"));
    assert(!start()&&registry.count==0&&sidebar.count==0);
    available=true;
    TsmVanillaUIExtenderItem dam{sizeof(dam),"dynamic_rivers_dam","water","dynamic_rivers.dams",
        L"Dams","gui/dynamic_rivers_dam.png",100,10,[](void*){},nullptr};
    for(int pass=0;pass<3;++pass){
        registry={};
        sidebar={};
        for(auto& place:places)place={};
        if(pass==1)assert(registry.add(&dam));
        legacy=pass==0;
        registered=panels=actions=0;
        textureCount=layerCount=iconCount=0;
        logged.clear();
        assert(!start());
        for(const char* missing:{"1.16 for drawing tools","1.17 for map layers","1.21 for game icons",
                                 "1.25 for the Settings button"})
            assert((logged.find(missing)!=std::string::npos)==legacy);
        assert(textureCount==(legacy?0:1)&&layerCount==(legacy?0:3)&&iconCount==(legacy?0:1));
        assert(registered==(legacy?2:7));
        assert(actions==(legacy?0:1));
        assert(panels==(legacy?0:1));
        auto& plant=sections[0];
        auto& details=sections[1];
        if(!legacy){
            const auto& top=sections[2];
            assert(!strcmp(top.id,"vue_demo.top")&&!wcscmp(top.title,L"Demo - Top"));
            assert(top.order<details.order&&!top.visible);
        }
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
        for(auto asset:{"heating_plant_small","heating_plant_big"}){
            frame.asset=asset;
            lines=0;
            if(!legacy){
                heating.click(&frame,heating.userData);
                ++expectedClicks;
            }
            displayedClicks=~0u;
            assert(plant.visible(&frame,nullptr)&&plant.draw(&frame,nullptr)==75&&lines==3);
            lines=0;
            assert(displayedClicks==expectedClicks);
            assert(details.draw(&frame,nullptr)==50&&lines==2);
        }
        puts("PASS building section order, plant filter and variable row heights");
        if(pass==1){
            testTools(details,places[VUE_ECONOMY]);
        }
        if(pass==2)assert(registry.add(&dam));
        assert(sidebar.count==2);
        for(int i=0;i<VUE_PLACE_COUNT;++i){
            auto& p=places[i];
            assert(p.entries.count==1);
            auto& a=p.entries.actions[0];
            assert(a.click&&a.context&&a.key[9]=="evlorm"[i]);
            assert(bool(a.draw)==(!legacy&&i!=VUE_MINIMAP));
            if(a.draw){
                TsmPlaceFrame body{};
                body.x=112;body.y=50;body.scale=1;body.print=printLine;
                lines=0;
                a.draw(&body,a.context);
                assert(lines==3);
            }
            char file[128];
            sprintf_s(file,"editor/maintab_%s.png",a.key);
            assert(GetFileAttributesA(file)!=INVALID_FILE_ATTRIBUTES);
            TsmSidebarAction next{sizeof(next),"other",L"Test",1,a.click,a.context};
            assert(p.add(i,&next)&&!p.add(i,&next));
            next.id="third";
            assert(p.add(i,&next)==(i!=VUE_MINIMAP));
            p.seal();
            assert(!strcmp(p.entries.actions[0].key,"other")&&!p.add(i,&next));
            if(i>=VUE_VEHICLES&&i<=VUE_REPLACEMENT)continue;
            for(float scale:{.75f,1.f,1.5f}){
                auto r=menu::cell(i,0,800*scale,50*scale,55*scale,scale);
                auto s=menu::cell(i,1,800*scale,50*scale,55*scale,scale);
                assert(r.contains(r.x,r.y)&&!r.contains(r.x+r.size,r.y));
                assert(!r.contains(s.x,s.y)&&!s.contains(r.x,r.y));
            }
        }
        auto& settings=places[VUE_SETTINGS];
        assert(settings.entries.count==(legacy?0:1));
        if(!legacy){
            auto& a=settings.entries.actions[0];
            assert(a.click&&a.context&&!a.draw&&!strcmp(a.key,"vue_demo_s")&&!wcscmp(a.title,L"Settings"));
            assert(GetFileAttributesA("editor/maintab_vue_demo_s.png")!=INVALID_FILE_ATTRIBUTES);
        }
        for(int i=0;i<2;++i){
            auto& action=sidebar.actions[i];
            assert(action.click&&action.context&&action.order==(2-i)*10);
            assert(!strcmp(action.key,i?"vue_demo_a":"vue_demo_b"));
            assert(!wcscmp(action.title,i?L"Vanilla UI Extender Demo A":L"Vanilla UI Extender Demo B"));
            char path[128];
            sprintf_s(path,"editor/maintab_%s.png",action.key);
            assert(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);
        }
        // A uses the normal click function, the same as B. A call would open a dialog.
        assert(sidebar.actions[1].click==sidebar.actions[0].click);
        registry.seal();
        assert(registry.count==(pass?13:12));
        const int titles[]={0,0,0,0,0,0x10633,0x105d3,0x105d9,0x105eb,0x105ef};
        const int gaps[]={0,0,0,0,0,-1,1,-1,0,-1};
        int custom=0,categoryItems=0;
        assert(registry.customCount==1&&!wcscmp(registry.custom[0].title,L"Vanilla UI Extender Demo"));
        assert(GetFileAttributesA("editor/bottomtab_vue_demo.png")!=INVALID_FILE_ATTRIBUTES);
        bool seen[13]{};
        for(int i=0;i<registry.count;++i){
            auto& b=registry.buttons[i];
            if(!strcmp(b.tool.name,dam.id)){assert(pass&&custom==2);continue;}
            int number=0;
            assert(sscanf_s(b.tool.name,"vue_demo_%d",&number)==1);
            assert(number>=1&&number<=12&&!seen[number]);
            seen[number]=true;
            char icon[64];
            sprintf_s(icon,"gui/vue_demo_%d.png",number);
            assert(!strcmp(icon,b.tool.icon)&&b.click&&b.context);
            int expected=number==10?3:number==6?2:0;
            assert(b.choiceCount==expected);
            for(int j=0;j<expected;++j){
                auto& child=registry.choices[b.firstChoice+j];
                int value=(number==10?13:16)+j;
                char key[64],path[64];
                sprintf_s(key,"vue_demo_%d",value);
                sprintf_s(path,"gui/vue_demo_%d.png",value);
                assert(!strcmp(child.tool.name,key)&&!strcmp(child.tool.icon,path));
                assert(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES&&child.click&&child.context);
            }
            if(number>=10){
                assert(b.category==&registry.custom[0].category&&number==10+categoryItems++);
                assert(!wcscmp(b.title,number==12?L"Inspection":L"Planning"));
                continue;
            }
            assert(b.nativeTitle==titles[number]);
            if(number<=4){
                assert(++custom==number);
                assert(!wcscmp(b.title,number==1?L"Demo A":number==4?L"Demo B":L"Dams"));
            }else assert(b.position==gaps[number]);
            assert(GetFileAttributesA(icon)!=INVALID_FILE_ATTRIBUTES);
        }
    }
    testReport(dll);
    // Load the demo again. No building section has drawn then.
    assert(FreeLibrary(dll));
    dll=LoadLibraryW(L".\\VanillaUIExtenderDemo.dll");
    assert(dll);
    init=(TsmPluginInitFn)GetProcAddress(dll,TSM_EXPORT_INIT);
    start=(TsmPluginStartFn)GetProcAddress(dll,TSM_EXPORT_START);
    registry={};sidebar={};
    for(auto& place:places)place={};
    legacy=false;registered=textureCount=layerCount=0;
    assert(!init(&h,&info)&&!start()&&layerCount==3);
    for(const auto& layer:layers)assert(!layer.visible(layer.userData));
    testMap(sections[1]);
    puts("PASS demo DLL, five native targets, missing service, both Dam orders and new category, two sections, five level 3 choices, two sidebar actions, seven UI locations and all icon paths");
}
