#include <windows.h>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include "tesmio_api.h"
#include "places.h"

static menu::Registry registry;
static menu::Sidebar sidebar;
static menu::Place places[VUE_PLACE_COUNT];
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
static void logLine(const char*,...){}
static const void* consume(const char* name,unsigned version){
    assert(!strcmp(name,TSM_SERVICE_VANILLA_UI_EXTENDER)&&version==1);
    static TsmVanillaUIExtenderApi api{sizeof(api),[](const TsmVanillaUIExtenderItem* p){return int(registry.add(p));},
        [](const TsmVanillaUIExtenderItem* p,int title,int gap){return int(registry.add(p,title,gap));},
        [](const TsmVanillaUIExtenderItem* p,const wchar_t* title){return int(registry.addCategoryItem(p,title));},
        [](const TsmSidebarAction* p){return int(sidebar.add(p));},
        [](const char* parent,const TsmVanillaUIExtenderChoice* opts,unsigned n){
            return int(registry.attach(parent,opts,n,[](menu::List*,menu::Tool* const*){}));
        },[](int target,const TsmSidebarAction* p){
            assert(target>=0&&target<VUE_PLACE_COUNT);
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
    api.structSize=available&&legacy?unsigned(offsetof(TsmVanillaUIExtenderApi,registerBuildingSectionAt)):sizeof(api);
    return available?&api:nullptr;
}
int main(){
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
        assert(!start());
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
        for(int i=0;i<2;++i){
            auto& action=sidebar.actions[i];
            assert(action.click&&action.context&&action.order==(2-i)*10);
            assert(!strcmp(action.key,i?"vue_demo_a":"vue_demo_b"));
            assert(!wcscmp(action.title,i?L"Vanilla UI Extender Demo A":L"Vanilla UI Extender Demo B"));
            char path[128];
            sprintf_s(path,"editor/maintab_%s.png",action.key);
            assert(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);
        }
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
    puts("PASS demo DLL, five native targets, missing service, both Dam orders and new category, two sections, five level 3 choices, two sidebar actions, six UI locations and all icon paths");
}
