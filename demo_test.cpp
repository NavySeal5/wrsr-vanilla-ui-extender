#include <windows.h>
#include <d3d11.h>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <cmath>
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
static int textureCount,layerCount,windowCount,opened,keyboards,areaCalls;
static TsmMapLayer layers[2];
static TsmWindow windows[2];
static TsmRect area[2];
static int windowIndex(const char* id){
    for(int i=0;i<windowCount;++i)if(!strcmp(windows[i].id,id))return i;
    assert(false);
    return 0;
}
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
    api.registerTexture=[](const char* path){
        assert(!strcmp(path,"editor/maintab_vue_demo_h.png")&&GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);
        ++textureCount;
        return 7;
    };
    api.registerMapLayer=[](const TsmMapLayer* p){
        assert(layerCount<2&&p->structSize==sizeof(*p)&&p->draw&&p->visible);
        layers[layerCount++]=*p;
        return 1;
    };
    api.registerWindow=[](const TsmWindow* p){
        assert(windowCount<2&&p->structSize==sizeof(*p)&&p->draw&&p->input&&p->close);
        windows[windowCount++]=*p;
        return 1;
    };
    api.setWindowOpen=[](const char* id,int open){windowIndex(id);assert(open);++opened;};
    api.setWindowAreas=[](const char* id,const TsmRect* rects,unsigned n){
        assert(n==1);
        area[windowIndex(id)]=rects[0];
        ++areaCalls;
    };
    api.setWindowKeyboard=[](const char* id,int wanted){assert(windowIndex(id)==1&&wanted);++keyboards;};
    api.structSize=available&&legacy?unsigned(offsetof(TsmVanillaUIExtenderApi,registerBuildingSectionAt)):sizeof(api);
    return available?&api:nullptr;
}
// A canvas that records the calls of the demo.
static int fills,strokes,images,buttons,tooltips,texts;
static bool click,over;
static std::wstring lastText;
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
    [](const TsmCanvas*,float,float,float,float,const wchar_t* label){assert(label&&*label);++buttons;return int(click);},
    [](const TsmCanvas*,const wchar_t* text){assert(text&&*text);++tooltips;}};
static void testTools(const TsmBuildingSection& details,const menu::Place& economy){
    TsmBuildingFrame f{};
    f.structSize=sizeof f;f.asset="plant";f.x=100;f.y=50;f.scale=2;f.print=anyPrint;
    const float plain=details.draw(&f,nullptr);
    f.canvas=&canvas;
    fills=strokes=images=buttons=tooltips=0;logged.clear();
    assert(details.draw(&f,nullptr)==plain+95*2);
    assert(fills==1&&strokes==1&&images==1&&buttons==1&&!tooltips&&lastText==L"Button clicks: 0"&&logged.empty());
    click=over=true;
    assert(details.draw(&f,nullptr)==plain+95*2&&tooltips==1&&lastText==L"Button clicks: 1");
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
    click=true;logged.clear();
    action.draw(&tab,action.context);
    assert(buttons==1&&lastText==L"Button clicks: 1"&&logged.find("button in economy tab count=1")!=std::string::npos);
    tab.place=VUE_LINES;
    action.draw(&tab,action.context);
    assert(buttons==1);
    click=false;
    puts("PASS drawing tools, click count, tooltip, section height and old frames");
}
static int lineCalls,projected;
static void testMap(const TsmBuildingSection& details){
    assert(layerCount==2&&layers[0].phase==VUE_MAP_BELOW_UI&&layers[1].phase==VUE_MAP_ABOVE_UI);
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
    for(const auto& layer:layers)assert(layer.visible(layer.userData));
    lineCalls=projected=texts=0;
    layers[0].draw(&map,layers[0].userData);
    layers[1].draw(&map,layers[1].userData);
    assert(lineCalls==1&&projected==1&&texts==1&&lastText==L"Demo map layer");
    puts("PASS map layers, square position and projected label");
}
static void send(int w,int type,float x=0,float y=0,int button=0,unsigned code=0){
    const TsmWindowInput in{sizeof(in),type,x,y,button,0,code};
    windows[w].input(&in,windows[w].userData);
}
static void testWindows(){
    assert(windowCount==2&&keyboards>0);
    ID3D11Device* device{};
    ID3D11DeviceContext* context{};
    assert(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
                                       &device,nullptr,&context)));
    D3D11_TEXTURE2D_DESC size{800,600,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,
                              D3D11_BIND_RENDER_TARGET,0,0};
    D3D11_TEXTURE2D_DESC copy=size;
    copy.Usage=D3D11_USAGE_STAGING;copy.BindFlags=0;copy.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* buffer{},*staging{};
    ID3D11RenderTargetView* target{};
    assert(SUCCEEDED(device->CreateTexture2D(&size,nullptr,&buffer))&&
           SUCCEEDED(device->CreateTexture2D(&copy,nullptr,&staging))&&
           SUCCEEDED(device->CreateRenderTargetView(buffer,nullptr,&target)));
    auto draw=[&](int w,int front){
        TsmWindowFrame f{sizeof(f),device,context,target,nullptr,800,600,1,front};
        windows[w].draw(&f,windows[w].userData);
    };
    auto pixel=[&](float x,float y){
        context->CopyResource(staging,buffer);
        D3D11_MAPPED_SUBRESOURCE map{};
        assert(SUCCEEDED(context->Map(staging,0,D3D11_MAP_READ,0,&map)));
        auto value=*reinterpret_cast<const unsigned*>(static_cast<const char*>(map.pData)+
                                                      int(y)*map.RowPitch+int(x)*4);
        context->Unmap(staging,0);
        return value;
    };
    auto title=[&](int w){return pixel(area[w].left+100,area[w].top+10);};
    auto body=[&](int w){return pixel(area[w].left+100,area[w].top+80);};
    assert(area[0].right-area[0].left==260&&area[0].bottom-area[0].top==160);
    assert(area[1].left<area[0].right&&area[1].top<area[0].bottom); // They overlap.
    draw(0,0);
    const auto back=title(0),idle=body(0);
    draw(0,1);
    assert(title(0)!=back&&idle!=0);
    send(0,VUE_INPUT_MOVE,area[0].left+100,area[0].top+80);
    draw(0,1);
    const auto hovered=body(0);
    assert(hovered!=idle);
    send(0,VUE_INPUT_DOWN,area[0].left+100,area[0].top+80,1);
    draw(0,1);
    assert(body(0)!=hovered&&body(0)!=idle);
    send(0,VUE_INPUT_UP,0,0,1);
    send(0,VUE_INPUT_LEAVE);
    draw(0,1);
    assert(body(0)==idle);

    const TsmRect start=area[0];
    int calls=areaCalls;
    send(0,VUE_INPUT_DOWN,start.left+20,start.top+80); // The body does not drag.
    send(0,VUE_INPUT_MOVE,start.left+60,start.top+90);
    send(0,VUE_INPUT_UP);
    assert(areaCalls==calls);
    send(0,VUE_INPUT_DOWN,start.left+20,start.top+10);
    send(0,VUE_INPUT_MOVE,start.left+50,start.top+50);
    assert(areaCalls==calls+1&&area[0].left==start.left+30&&area[0].top==start.top+40);
    assert(area[0].right-area[0].left==260);
    send(0,VUE_INPUT_MOVE,-500,9000);
    assert(area[0].left==0&&area[0].top==570);
    send(0,VUE_INPUT_UP);
    calls=areaCalls;
    send(0,VUE_INPUT_MOVE,300,300);
    assert(areaCalls==calls);
    send(0,VUE_INPUT_DOWN,area[0].left+20,area[0].top+10);
    send(0,VUE_INPUT_CANCEL);
    send(0,VUE_INPUT_MOVE,300,300);
    assert(areaCalls==calls);
    send(0,VUE_INPUT_LEAVE);
    // Drag back into the target before the pixel check.
    send(0,VUE_INPUT_DOWN,area[0].left+20,area[0].top+10);
    send(0,VUE_INPUT_MOVE,start.left+20,start.top+10);
    send(0,VUE_INPUT_UP);
    send(0,VUE_INPUT_LEAVE);
    assert(area[0].left==start.left&&area[0].top==start.top);
    draw(0,1);
    assert(body(0)==idle);

    logged.clear();
    send(1,VUE_INPUT_CHAR,0,0,0,'q');
    assert(logged.find("vue_demo.window_two character 113")!=std::string::npos);
    send(1,VUE_INPUT_DOWN,area[1].left+20,area[1].top+10);
    windows[1].close(windows[1].userData);
    calls=areaCalls;
    send(1,VUE_INPUT_MOVE,100,100);
    assert(areaCalls==calls&&logged.find("closed vue_demo.window_two")!=std::string::npos);

    // A context without Direct3D 11.1 draws nothing.
    struct Old {void** table;} old{};
    void* table[3]{reinterpret_cast<void*>(+[](Old*,REFIID,void** out)->HRESULT{*out=nullptr;return E_NOINTERFACE;})};
    old.table=table;
    logged.clear();
    TsmWindowFrame f{sizeof(f),device,&old,target,nullptr,800,600,1,1};
    windows[0].draw(&f,windows[0].userData);
    assert(logged.find("Direct3D 11.1")!=std::string::npos);
    target->Release();staging->Release();buffer->Release();context->Release();device->Release();
    puts("PASS window colours, title drag, areas, CANCEL, characters and close");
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
        textureCount=layerCount=windowCount=opened=keyboards=areaCalls=0;
        logged.clear();
        assert(!start());
        for(const char* missing:{"1.16 for drawing tools","1.17 for map layers","1.18 for windows"})
            assert((logged.find(missing)!=std::string::npos)==legacy);
        assert(textureCount==(legacy?0:1)&&layerCount==(legacy?0:2)&&windowCount==(legacy?0:2));
        assert(keyboards==(legacy?0:1)&&areaCalls==(legacy?0:2));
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
        for(int i=0;i<2;++i){
            auto& action=sidebar.actions[i];
            assert(action.click&&action.context&&action.order==(2-i)*10);
            assert(!strcmp(action.key,i?"vue_demo_a":"vue_demo_b"));
            assert(!wcscmp(action.title,i?L"Vanilla UI Extender Demo A":L"Vanilla UI Extender Demo B"));
            char path[128];
            sprintf_s(path,"editor/maintab_%s.png",action.key);
            assert(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);
        }
        if(!legacy){
            logged.clear();
            sidebar.actions[1].click(sidebar.actions[1].context);
            assert(opened==2&&logged.find("clicked vue_demo_a")!=std::string::npos);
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
    // Load the demo again. No building section has drawn then.
    assert(FreeLibrary(dll));
    dll=LoadLibraryW(L".\\VanillaUIExtenderDemo.dll");
    assert(dll);
    init=(TsmPluginInitFn)GetProcAddress(dll,TSM_EXPORT_INIT);
    start=(TsmPluginStartFn)GetProcAddress(dll,TSM_EXPORT_START);
    registry={};sidebar={};
    for(auto& place:places)place={};
    legacy=false;registered=textureCount=layerCount=windowCount=0;
    assert(!init(&h,&info)&&!start()&&layerCount==2&&windowCount==2);
    for(const auto& layer:layers)assert(!layer.visible(layer.userData));
    testMap(sections[1]);
    testWindows();
    puts("PASS demo DLL, five native targets, missing service, both Dam orders and new category, two sections, five level 3 choices, two sidebar actions, six UI locations and all icon paths");
}
