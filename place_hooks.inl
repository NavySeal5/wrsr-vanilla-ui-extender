// Included in plugin.cpp after the guarded call-site helpers.
Place places[VUE_PLACE_COUNT];
Chain panelDraw,mousePosition,textureFactory,placeConsume;
using CreateTexture=void*(*)(void*,const char*);
using DrawPanel=void(*)(void*,float,float,float,float,float,bool);
struct Point3 {float x,y,z;};
struct PanelState {float w,h;Point3 position;};
using MousePosition=Point3*(*)(void*,Point3*);
using LoadTexture=void(*)(void*,const char*,int,int,int,int);
using SetTexture=void(*)(void*,int,void*);

bool showPlaceTab(int target,void* object);
Action* selectedTab{};
int selectedPlace=-1;
void activatePlace(int target,Action& action){
    if(!action.draw){action.click(action.context);return;}
    selectedTab=&action;
    selectedPlace=target;
}
#include "tab_routes.inl"
#include "native_rows.inl"

namespace topbar { extern speed::Row row; }
namespace buildingActions { void loadIcons(void*,CreateTexture); }
namespace canvas {
void loadTextures(void*,CreateTexture);
void drawTab(TsmPlaceFrame&,void(*)(const TsmPlaceFrame*,void*),void*);
}
void* loadPlaceIcons(void* manager,const char* path){
    auto create=reinterpret_cast<CreateTexture>(textureFactory.get());
    if(!create)return nullptr;
    auto load=[&](const char* file)->void*{
        auto texture=create(manager,file);
        if(!texture){host->log("Vanilla UI Extender cannot load %s",file);return nullptr;}
        auto methods=*static_cast<void***>(texture);
        reinterpret_cast<LoadTexture>(methods[2])(texture,file,0,0,1,0);
        return texture;
    };
    selectedTab=nullptr;
    for(auto& place:places){
        place.seal();
        for(int i=0;i<place.entries.count;++i){
            char file[128];
            sprintf_s(file,"editor/maintab_%s.png",place.entries.actions[i].key);
            place.textures[i]=load(file);
        }
    }
    for(auto& button:topbar::row.buttons){
        if(!button.icon[0])continue;
        button.texture=load(button.icon);
        if(button.texture)host->log("Vanilla UI Extender loaded speed icon %s",button.icon);
    }
    buildingActions::loadIcons(manager,create);
    canvas::loadTextures(manager,create);
    updateOverlayTable();
    return create(manager,path);
}

// The game hides some trade tabs. Use the same conditions as its two row loops
// at 0x380D40 and 0x392F22. The second loop also shows the last tab.
int tradeTabs(const unsigned char* world,const Tab& tab){
    if(*reinterpret_cast<const int*>(world+0xc874)!=-1)return 1; // Only the return button.
    const int total=int((tab.children.end-tab.children.begin)/0x50);
    const int count=world[0x10438]?total:total-1;
    if(count<1||count>16)return 8;
    int shown=0;
    for(int i=0;i<count;++i){
        if((i==3||i==4)&&*reinterpret_cast<const int*>(world+0x5a0))continue;
        if(i==6&&!*reinterpret_cast<const int*>(world+0x608))continue;
        ++shown;
    }
    return shown;
}

// Each hook runs after the original draw and before the next texture bind.
// Save the shared C3D panel geometry and tint for the rest of the game UI.
template<int Target>
void drawPlace(void* panel,float u,float v,float w,float h,float angle,bool enabled){
    auto draw=reinterpret_cast<DrawPanel>(panelDraw.get());
    if(!draw)return;
    draw(panel,u,v,w,h,angle,enabled);
    int target=Target,tabs=0;
    auto b=host->exeBase;
    auto world=b+worldRva;
    if(panel!=b+0xa08070)return;
    auto& geometry=*reinterpret_cast<PanelState*>(b+0xa082f8);
    auto saved=geometry;
    float x=saved.position.x,y=saved.position.y;
    float scale=*reinterpret_cast<float*>(b+0x9dc08c);
    if constexpr(Target==-1){
        auto tab=*reinterpret_cast<Tab**>(world+0xc6f0);
        if(!tab||!host->readablePtr(tab,sizeof(Tab)))return;
        target=panelTarget(tab->title);
        if(selectedPlace!=target)selectedTab=nullptr;
        if(target!=VUE_ECONOMY)return;
        x=*reinterpret_cast<float*>(world+0xae84)*scale;
        y=*reinterpret_cast<float*>(world+0xae80);
        tabs=tradeTabs(world,*tab);
    }
    auto& place=places[target];
    if(!place.entries.sealed||!place.entries.count||!(scale>0&&x>0&&y>=0))return;
    auto getMouse=reinterpret_cast<MousePosition>(mousePosition.get());
    auto device=*reinterpret_cast<void**>(b+0xa34dc8);
    auto hit=reinterpret_cast<Collision>(placeCollision.get());
    if(!device||!getMouse||(target==VUE_ECONOMY&&!hit))return;
    auto input=b+0xa9ec50;
    Point3 mouse{};
    getMouse(input,&mouse);
    auto tint=reinterpret_cast<float*>(b+0xa0831c);
    float old[4];
    memcpy(old,tint,sizeof old);
    auto bind=[&](void* texture){
        auto methods=*static_cast<void***>(texture);
        reinterpret_cast<SetTexture>(methods[14])(texture,0,device);
    };
    Action* clicked=nullptr;
    for(int i=0;i<place.entries.count;++i){
        auto texture=place.textures[i];
        if(!texture)continue;
        auto rect=cell(target,i,x,y,saved.w,scale,tabs);
        if(rect.x<0||rect.x+rect.size>*reinterpret_cast<int*>(b+0x9e0374)*1.f)continue;
        auto& action=place.entries.actions[i];
        bind(texture);
        geometry={rect.size,rect.size,{rect.x,rect.y,0}};
        // Use the same panel and collision transform as the native trade tabs.
        bool hover=!world[0xff3]&&(target==VUE_ECONOMY
            ?hit(panel,&mouse,0,0):rect.contains(mouse.x,mouse.y));
        if(hover){
            if(auto pressed=handlePlace(action))clicked=pressed;
        }
        tint[0]=tint[1]=tint[2]=1;
        tint[3]=hover||selectedTab==&action?1.f:.82f;
        draw(panel,0,0,1,1,0,true);
    }
    geometry=saved;
    memcpy(tint,old,sizeof old);
    if(clicked)activatePlace(target,*clicked);
}
bool installPlaces(){
    if(!host->allocNear||!ensureText()||
       !placeCollision.resolve("?Collision@C3D_PANEL2D@@QEAA_NVC3DVECTOR3@@MM@Z",0xbcb10,0x8b18f0,"panel hit test")||
       !panelDraw.resolve("?Draw@C3D_PANEL2D@@QEAAXMMMMM_N@Z",0xbb3c0,0x8b1900,"panel draw")||
       !mousePosition.resolve("?GetMouseSolid@C3D_INPUT@@QEAA?AVC3DVECTOR3@@XZ",0x7cc80,0x8b1908,"pointer")||
       !placeConsume.resolve("?GetMouseLeftPressAOff@C3D_INPUT@@QEAA_NXZ",0x4d530,0x8b1950,"button press")||
       !textureFactory.resolve("?CreateManagedTexture@C3D_MIDDLEPOINT@@QEAAPEAVC3DAPI_TEXTURE@@PEBD@Z",0xb0610,0x8b1518,"icon load"))return false;
    auto b=host->exeBase;
    return routeSidebarCall(b+0x2b1f4a,textureFactory.slot,reinterpret_cast<void*>(loadPlaceIcons));
}
bool ensureIcons(){static const bool ready=installPlaces();return ready;}
#include "place_tabs.inl"
bool watchPanel(){
    static const bool watch=routeSidebarCall(host->exeBase+0x33d49a,panelDraw.slot,reinterpret_cast<void*>(drawPlace<-1>));
    return watch;
}
int registerPlace(int target,const TsmSidebarAction* action,decltype(Action::draw) draw){
    if(target<0||target>=VUE_PLACE_COUNT)return 0;
    auto& place=places[target];
    if(!place.add(target,action,draw))return 0;
    const bool ready=ensureIcons();
    bool ok=ready&&iconReady(action->id,L"maintab");
    const bool icon=ok;
    if(ok){
        auto route=[](size_t offset,DrawPanel fn){
            return routeSidebarCall(host->exeBase+offset,panelDraw.slot,reinterpret_cast<void*>(fn));
        };
        if(target==VUE_MINIMAP){
            static const bool map=route(0x4e7433,drawPlace<VUE_MINIMAP>);
            ok=map;
        }else if(target>=VUE_VEHICLES&&target<=VUE_REPLACEMENT){
            ok=rowOriginal[target]||installRow(target);
        }else{
            ok=watchPanel();
        }
    }
    if(ok&&draw)ok=watchPanel()&&installTabBody(target);
    if(!ok)--place.entries.count;
    if(!ready||(icon&&!ok))selfProblem(L"Some extra panel buttons and tabs are off. The game version or another mod does not match.");
    host->log("Vanilla UI Extender %s action %s at %d",ok?"accepted":"rejected",action->id,target);
    return int(ok);
}

int registerPlaceAction(int target,const TsmSidebarAction* action){
    return registerPlace(target,action,nullptr);
}
int registerPlaceTab(int target,const TsmPlaceTab* tab){
    if(!tab||tab->structSize<sizeof(*tab)||!tab->draw||
       (target!=VUE_ECONOMY&&target!=VUE_VEHICLES&&target!=VUE_LINES&&target!=VUE_REPLACEMENT&&target!=VUE_OVERLAYS))return 0;
    TsmSidebarAction action{sizeof(action),tab->id,tab->title,tab->order,nullptr,tab->userData};
    return registerPlace(target,&action,tab->draw);
}
