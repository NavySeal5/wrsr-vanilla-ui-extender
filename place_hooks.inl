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

void* loadPlaceIcons(void* manager,const char* path){
    auto create=reinterpret_cast<CreateTexture>(textureFactory.get());
    if(!create)return nullptr;
    for(auto& place:places){
        place.seal();
        for(int i=0;i<place.entries.count;++i){
            char file[128];
            sprintf_s(file,"editor/maintab_%s.png",place.entries.actions[i].key);
            auto texture=create(manager,file);
            place.textures[i]=texture;
            if(!texture){host->log("Vanilla UI Extender cannot load %s",file);continue;}
            auto methods=*static_cast<void***>(texture);
            reinterpret_cast<LoadTexture>(methods[2])(texture,file,0,0,1,0);
        }
    }
    return create(manager,path);
}

// Each hook runs after the original draw and before the next texture bind.
// Save the shared C3D panel geometry and tint for the rest of the game UI.
template<int Target>
void drawPlace(void* panel,float u,float v,float w,float h,float angle,bool enabled){
    auto draw=reinterpret_cast<DrawPanel>(panelDraw.get());
    if(!draw)return;
    draw(panel,u,v,w,h,angle,enabled);
    auto b=host->exeBase;
    auto world=b+worldRva;
    if(panel!=b+0xa08070)return;
    auto& geometry=*reinterpret_cast<PanelState*>(b+0xa082f8);
    auto saved=geometry;
    float x=saved.position.x,y=saved.position.y;
    float scale=*reinterpret_cast<float*>(b+0x9dc08c);
    int target=Target;
    if constexpr(Target==-1){
        auto tab=*reinterpret_cast<Tab**>(world+0xc6f0);
        if(!tab||!host->readablePtr(tab,sizeof(Tab)))return;
        target=panelTarget(tab->title);
        if(target<0)return;
        x=*reinterpret_cast<float*>(world+0xae84)*scale;
        y=*reinterpret_cast<float*>(world+0xae80);
    }
    auto& place=places[target];
    if(!place.entries.sealed||!place.entries.count||!(scale>0&&x>0&&y>=0))return;
    auto getMouse=reinterpret_cast<MousePosition>(mousePosition.get());
    auto device=*reinterpret_cast<void**>(b+0xa34dc8);
    if(!device||!getMouse)return;
    auto input=b+0xa9ec50;
    Point3 mouse{};
    getMouse(input,&mouse);
    auto tint=reinterpret_cast<float*>(b+0xa0831c);
    float old[4];
    memcpy(old,tint,sizeof old);
    Action* clicked=nullptr;
    for(int i=0;i<place.entries.count;++i){
        auto texture=place.textures[i];
        if(!texture)continue;
        auto rect=cell(target,i,x,y,saved.w,scale);
        if(rect.x<0||rect.x+rect.size>*reinterpret_cast<int*>(b+0x9e0374)*1.f)continue;
        auto& action=place.entries.actions[i];
        bool hover=!world[0xff3]&&rect.contains(mouse.x,mouse.y);
        if(hover){
            world[0xfec]=world[0xc9b2]=1;
            wcscpy_s(reinterpret_cast<wchar_t*>(world+0xd640),0x800,action.title);
            auto consume=reinterpret_cast<Press>(placeConsume.get());
            if(consume&&consume(input))clicked=&action;
        }
        auto methods=*static_cast<void***>(texture);
        reinterpret_cast<SetTexture>(methods[14])(texture,0,device);
        geometry={rect.size,rect.size,{rect.x,rect.y,0}};
        tint[0]=tint[1]=tint[2]=1;
        tint[3]=hover?1.f:.82f;
        draw(panel,0,0,1,1,0,true);
    }
    geometry=saved;
    memcpy(tint,old,sizeof old);
    if(clicked)clicked->click(clicked->context);
}
bool installPlaces(){
    if(!host->allocNear||!ensureText()||
       !panelDraw.resolve("?Draw@C3D_PANEL2D@@QEAAXMMMMM_N@Z",0xbb3c0,0x8b1900,"panel draw")||
       !mousePosition.resolve("?GetMouseSolid@C3D_INPUT@@QEAA?AVC3DVECTOR3@@XZ",0x7cc80,0x8b1908,"pointer")||
       !placeConsume.resolve("?GetMouseLeftPressAOff@C3D_INPUT@@QEAA_NXZ",0x4d530,0x8b1950,"button press")||
       !textureFactory.resolve("?CreateManagedTexture@C3D_MIDDLEPOINT@@QEAAPEAVC3DAPI_TEXTURE@@PEBD@Z",0xb0610,0x8b1518,"icon load"))return false;
    auto b=host->exeBase;
    return routeSidebarCall(b+0x2b1f4a,textureFactory.slot,reinterpret_cast<void*>(loadPlaceIcons));
}
int registerPlaceAction(int target,const TsmSidebarAction* action){
    if(target<0||target>=VUE_PLACE_COUNT)return 0;
    auto& place=places[target];
    if(!place.add(target,action))return 0;
    static const bool ready=installPlaces();
    bool ok=ready&&iconReady(action->id,L"maintab");
    if(ok){
        auto route=[](size_t offset,DrawPanel fn){
            return routeSidebarCall(host->exeBase+offset,panelDraw.slot,reinterpret_cast<void*>(fn));
        };
        if(target==VUE_MINIMAP){
            static const bool map=route(0x4e7433,drawPlace<VUE_MINIMAP>);
            ok=map;
        }else if(target==VUE_VIEW){
            static const bool view=route(0x94ba1,drawPlace<VUE_VIEW>);
            ok=view;
        }else if(target==VUE_BUILD_SETTINGS){
            static const bool settings=route(0x96154,drawPlace<VUE_BUILD_SETTINGS>)&&
                                       route(0x9763d,drawPlace<VUE_BUILD_SETTINGS>);
            ok=settings;
        }else{
            static const bool panels=route(0x33d49a,drawPlace<-1>);
            ok=panels;
        }
    }
    if(!ok)--place.entries.count;
    host->log("Vanilla UI Extender %s action %s at %d",ok?"accepted":"rejected",action->id,target);
    return int(ok);
}
