// Included in plugin.cpp after the guarded call-site helpers.
constexpr int placeSlots=VUE_SETTINGS+1; // IDs 6 and 7 stay empty.
Place places[placeSlots];
Chain panelDraw,mousePosition,textureFactory,placeConsume;
using CreateTexture=void*(*)(void*,const char*);
using DrawPanel=void(*)(void*,float,float,float,float,float,bool);
struct Point3 {float x,y,z;};
struct PanelState {float w,h;Point3 position;};
using MousePosition=Point3*(*)(void*,Point3*);
using SetTexture=void(*)(void*,int,void*);

bool showPlaceTab(int target,void* object);
Action* selectedTab{};
int selectedPlace=-1;
void updateOverlayTable();
void activatePlace(int target,Action& action){
    if(!action.draw){
        if(!callbacks::click(action.key,action.click,action.context)&&target==VUE_OVERLAYS)
            updateOverlayTable();
        return;
    }
    selectedTab=&action;
    selectedPlace=target;
}
#include "tab_routes.inl"
#include "native_rows.inl"

namespace topbar { extern speed::Row row; }
namespace buildingActions { void clearIcons(); void loadIcons(void*,CreateTexture); }
namespace canvas {
void clearTextures();
void loadTextures(void*,CreateTexture);
void drawTab(TsmPlaceFrame&,void(*)(const TsmPlaceFrame*,void*),void*);
}
void* loadTextureUnchecked(void* manager,CreateTexture create,const char* path){
    auto texture=create(manager,path);
    if(!texture){host->log("Vanilla UI Extender cannot create %s",path);return nullptr;}
    auto methods=*static_cast<void***>(texture);
    int result=reinterpret_cast<icons::Load>(methods[2])(texture,path,0,0,1,0);
    if(icons::loaded(result))return texture;
    host->log("Vanilla UI Extender cannot load %s (result %d)",path,result);
    return nullptr;
}
void* loadTexture(void* manager,CreateTexture create,const char* path){
    void* texture=nullptr;
    auto request=[&]{texture=loadTextureUnchecked(manager,create,path);};
    if(callbacks::guarded(path,request))return texture;
    host->log("Vanilla UI Extender skipped %s after a texture load fault",path);
    return nullptr;
}
void* loadPlaceIcons(void* manager,const char* path){
    // Retire the entire old set before calling any factory or chained loader.
    selectedTab=nullptr;
    invalidateOverlays();
    for(auto& place:places)for(auto& texture:place.textures)texture=nullptr;
    for(auto& button:topbar::row.buttons)button.texture=nullptr;
    buildingActions::clearIcons();
    canvas::clearTextures();
    auto create=reinterpret_cast<CreateTexture>(textureFactory.get());
    if(!create)return nullptr;
    for(auto& place:places){
        place.seal();
        for(int i=0;i<place.entries.count;++i){
            if(!place.entries.actions[i].enabled())continue;
            char file[128];
            sprintf_s(file,"editor/maintab_%s.png",place.entries.actions[i].key);
            place.textures[i]=loadTexture(manager,create,file);
        }
    }
    for(auto& button:topbar::row.buttons){
        if(!button.icon[0])continue;
        button.texture=loadTexture(manager,create,button.icon);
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

// The C3D panel geometry and tint are shared with the rest of the game UI. Keep them.
struct PanelGuard {
    PanelState saved;
    float tint[4];
    PanelGuard(){
        saved=*reinterpret_cast<PanelState*>(host->exeBase+0xa082f8);
        memcpy(tint,host->exeBase+0xa0831c,sizeof tint);
    }
    ~PanelGuard(){
        *reinterpret_cast<PanelState*>(host->exeBase+0xa082f8)=saved;
        memcpy(host->exeBase+0xa0831c,tint,sizeof tint);
    }
};
// Draw one extra icon. over does the hit test for this geometry.
// Return the action if the player clicked it.
template<class Over>
Action* drawIcon(DrawPanel draw,void* panel,void* device,void* texture,const PanelState& geometry,
                 Action& action,bool selected,Over over){
    auto methods=*static_cast<void***>(texture);
    reinterpret_cast<SetTexture>(methods[14])(texture,0,device);
    *reinterpret_cast<PanelState*>(host->exeBase+0xa082f8)=geometry;
    const bool hover=over();
    Action* clicked=hover?handlePlace(action):nullptr;
    auto tint=reinterpret_cast<float*>(host->exeBase+0xa0831c);
    tint[0]=tint[1]=tint[2]=1;
    tint[3]=hover||selected?1.f:.82f;
    draw(panel,0,0,1,1,0,true);
    return clicked;
}

// Each hook runs after the original draw and before the next texture bind.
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
    if(!device||!getMouse||!hit)return;
    auto input=b+0xa9ec50;
    Action* clicked=nullptr;
    {
        PanelGuard guard;
        for(int i=0,visibleIndex=0;i<place.entries.count;++i){
            auto texture=place.textures[i];
            if(!texture||!place.entries.actions[i].enabled())continue;
            auto rect=cell(target,visibleIndex++,x,y,saved.w,scale,tabs);
            if(rect.x-rect.size*.5f<0||rect.x+rect.size*.5f>*reinterpret_cast<int*>(b+0x9e0374)*1.f)continue;
            auto& action=place.entries.actions[i];
            // Use the same panel and collision transform as the native trade tabs.
            auto over=[&]{
                Point3 mouse{}; // Collision can apply the panel offset in place.
                getMouse(input,&mouse);
                return !world[0xff3]&&hit(panel,&mouse,0,0);
            };
            if(auto pressed=drawIcon(draw,panel,device,texture,{rect.size,rect.size,{rect.x,rect.y,0}},
                                     action,selectedTab==&action,over))clicked=pressed;
        }
    }
    if(clicked)activatePlace(target,*clicked);
}
// Native icons in the "Other" row. Return -1 if the list of main tabs is not valid.
int settingsNative(const unsigned char* world){
    auto& list=*reinterpret_cast<const List*>(world+0xc6a8);
    if(!list.begin||list.begin%alignof(Tab)||list.end<=list.begin||list.end>list.limit||
       (list.end-list.begin)%sizeof(Tab)||list.end-list.begin>128*sizeof(Tab)||
       !host->readablePtr(reinterpret_cast<void*>(list.begin),list.end-list.begin))return -1;
    int count=0;
    for(auto at=list.begin;at<list.end;at+=sizeof(Tab)){
        auto key=reinterpret_cast<const Tab*>(at)->key;
        count+=!strncmp(key,"scripts",64)||!strncmp(key,"timelapse",64);
    }
    return std::min(count,5);
}
Finish previousSettings;
// The game draws the Settings panel. Then add the extra icons to its first page.
void drawSettings(void* object){
    previousSettings(object);
    auto b=host->exeBase;
    auto world=b+worldRva;
    auto& place=places[VUE_SETTINGS];
    if(object!=world||!place.entries.sealed||!place.entries.count)return;
    auto tab=*reinterpret_cast<Tab**>(world+0xc6f0);
    if(!tab||!host->readablePtr(tab,sizeof(Tab))||tab->title!=0x44c||
       *reinterpret_cast<int*>(world+0xc6fc)!=-1)return; // -1 is the first page.
    const float scale=*reinterpret_cast<float*>(b+0x9dc08c);
    const float top=*reinterpret_cast<float*>(world+0xae80);
    // The end of the page content. It is above the icon row if the game did not draw the page.
    const float end=*reinterpret_cast<float*>(world+0xae88)-730*scale;
    if(!(scale>0&&end>top+300*scale))return;
    const int native=settingsNative(world);
    auto draw=reinterpret_cast<DrawPanel>(panelDraw.get());
    auto getMouse=reinterpret_cast<MousePosition>(mousePosition.get());
    auto device=*reinterpret_cast<void**>(b+0xa34dc8);
    auto hit=reinterpret_cast<Collision>(placeCollision.get());
    if(native<0||!draw||!getMouse||!device||!hit)return;
    const float height=float(*reinterpret_cast<int*>(b+0x9e0370));
    auto panel=b+0xa08070;
    Action* clicked=nullptr;
    {
        PanelGuard guard;
        // The 92-unit art repeats every 85 units. Resolve the overlap before
        // changing the tooltip, the tint or the native press state.
        int shown[16],count=0,winner=-1;
        for(int i=0;i<place.entries.count;++i)
            if(place.textures[i]&&place.entries.actions[i].enabled())shown[count++]=i;
        auto geometry=[&](int slot){
            auto c=settingsCell(slot,native,top,end,scale);
            return PanelState{c.size,c.size,{c.x,c.y,0}};
        };
        if(count&&!world[0xff3]&&*reinterpret_cast<int*>(world+0xada4)==-1){
            Point3 mouse{};
            getMouse(b+0xa9ec50,&mouse);
            float best=0;
            auto& current=*reinterpret_cast<PanelState*>(b+0xa082f8);
            // The game has already handled the last native button. Keep its full area.
            for(int j=native?-1:0;j<count;++j){
                current=geometry(j);
                if(current.position.y+current.h/2>height)continue;
                auto point=mouse; // Collision changes its input.
                if(!hit(panel,&point,0,0))continue;
                if(j<0)break;
                const float dx=mouse.x-current.position.x,dy=mouse.y-current.position.y;
                const float distance=dx*dx+dy*dy;
                if(winner<0||distance<best){winner=j;best=distance;}
            }
        }
        for(int j=0;j<count;++j){
            auto cell=geometry(j);
            if(cell.position.y+cell.h/2>height)continue;
            int i=shown[j];
            if(auto pressed=drawIcon(draw,panel,device,place.textures[i],cell,
                                     place.entries.actions[i],false,[&]{return j==winner;}))clicked=pressed;
        }
    }
    if(clicked)activatePlace(VUE_SETTINGS,*clicked);
}
// The only call of the function that draws the Settings panel.
bool installSettings(){
    auto site=host->exeBase+0x33d5a6;
    return !memcmp(site-3,"\x49\x8b\xce",3)&&!memcmp(site+5,"\xe9\x18\x05\x00\x00",5)&&
           routeStartupCall<Finish>(site,drawSettings,previousSettings,"settings panel");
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
    if((target<0||target>=VUE_PLACE_COUNT)&&target!=VUE_SETTINGS)return 0;
    auto& place=places[target];
    if(!place.add(target,action,draw))return 0;
    const bool ready=ensureIcons();
    bool ok=ready;
    if(ok){
        auto route=[](size_t offset,DrawPanel fn){
            return routeSidebarCall(host->exeBase+offset,panelDraw.slot,reinterpret_cast<void*>(fn));
        };
        if(target==VUE_SETTINGS){
            static const bool settings=installSettings();
            ok=settings;
        }else if(target==VUE_MINIMAP){
            static const bool map=route(0x4e7433,drawPlace<VUE_MINIMAP>);
            ok=map;
        }else if(target>=VUE_VEHICLES&&target<=VUE_REPLACEMENT){
            ok=rowOriginal[target]||installRow(target);
        }else{
            ok=watchPanel();
        }
    }
    if(ok&&draw)ok=finishReady()&&watchPanel()&&installTabBody(target);
    if(!ok)selfProblem(L"Some extra panel buttons and tabs are off. The game version or another mod does not match.");
    else ok=iconReady(action->id,L"maintab");
    if(!ok)--place.entries.count;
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
