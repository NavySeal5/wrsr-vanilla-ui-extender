// Native icon rows for Steam 26953348. Only the row loop sees extra records.
struct ChildIcon {
    char key[64];
    int title;
    void* texture;
};
struct ReplacementType {
    int title;
    unsigned char reserved[12];
    void* texture;
    unsigned char tail[48];
};
struct ReplacementPanel {
    ReplacementType* types;
    int count;
    unsigned char reserved[0xd0-12];
    void* special;
};
static_assert(sizeof(ChildIcon)==80&&offsetof(ChildIcon,texture)==72);
static_assert(sizeof(ReplacementType)==72&&offsetof(ReplacementPanel,special)==0xd0);

using Collision=bool(*)(void*,Point3*,float,float);
Chain placeCollision;
void* rowOriginal[VUE_PLACE_COUNT]{};
constexpr int overlayBase=11;
void** overlayTable{};
int overlayExtras{};

Action* handlePlace(Action& action){
    auto b=host->exeBase;
    auto world=b+worldRva;
    if(world[0xff3])return nullptr;
    world[0xfec]=world[0xc9b2]=1;
    wcscpy_s(reinterpret_cast<wchar_t*>(world+0xd640),0x800,action.title);
    auto consume=reinterpret_cast<Press>(placeConsume.get());
    return consume&&consume(b+0xa9ec50)?&action:nullptr;
}

struct IconRow {
    int target,base=0,extra=0,index=0,typeCount=0;
    Action* clicked=nullptr;
    List* children=nullptr;
    List saved{};
    ChildIcon icons[20]{};
    ReplacementPanel* replacement=nullptr;
    ReplacementType* types=nullptr;
    ReplacementType extended[20]{};
    void* special=nullptr;
    float start=0,ratio=1;

    explicit IconRow(int location):target(location){}
    void restore(){
        if(children){*children=saved;children=nullptr;}
        if(replacement){
            replacement->types=types;
            replacement->count=typeCount;
            replacement->special=special;
            replacement=nullptr;
        }
    }
    void prepare(void* object){
        auto& p=places[target];
        if(!p.entries.sealed)return;
        while(extra<p.entries.count&&p.textures[extra])++extra;
        if(!extra)return;
        auto world=host->exeBase+worldRva;
        if(target==VUE_OVERLAYS){
            base=overlayBase;
            extra=overlayExtras;
            return;
        }
        if(target==VUE_REPLACEMENT){
            auto panel=static_cast<ReplacementPanel*>(object);
            if(!host->readablePtr(panel,sizeof(*panel))||panel->count<1||panel->count>15||
               !panel->special||!host->readablePtr(panel->types,panel->count*sizeof(ReplacementType)))return;
            typeCount=panel->count;
            // The game skips empty texture slots before the hit test.
            base=1;
            for(int i=0;i<typeCount;++i)if(panel->types[i].texture)++base;
            replacement=panel;
            types=panel->types;
            special=panel->special;
            return;
        }
        auto tab=*reinterpret_cast<Tab**>(world+0xc6f0);
        if(object!=world||!tab||!host->readablePtr(tab,sizeof(Tab))||panelTarget(tab->title)!=target)return;
        // The game hides all types after the sixth in filtered vehicle modes.
        if(target==VUE_VEHICLES&&(world[0xcd8c]||world[0xcd8d]))return;
        saved=tab->children;
        auto bytes=saved.end-saved.begin;
        if(!bytes||bytes%sizeof(ChildIcon)||bytes>16*sizeof(ChildIcon)||saved.end>saved.limit||
           !host->readablePtr(reinterpret_cast<void*>(saved.begin),bytes))return;
        base=int(bytes/sizeof(ChildIcon));
        if(target==VUE_LINES)extra=std::min(extra,std::max(0,8-base));
        if(!extra)return;
        memcpy(icons,reinterpret_cast<void*>(saved.begin),bytes);
        for(int i=0;i<extra;++i){
            auto& item=icons[base+i];
            strcpy_s(item.key,p.entries.actions[i].key);
            item.texture=p.textures[i];
        }
        children=&tab->children;
        auto begin=reinterpret_cast<uintptr_t>(icons);
        auto end=begin+(base+extra)*sizeof(ChildIcon);
        *children={begin,end,end};
    }
    // The game treats index count as a special tab. Wait until it has
    // finished handling that tab before extending the iteration range.
    void afterSpecial(){
        if(!replacement||index!=base)return;
        auto& p=places[target];
        memcpy(extended,types,typeCount*sizeof(ReplacementType));
        extended[typeCount].texture=special;
        for(int i=0;i<extra-1;++i)extended[typeCount+1+i].texture=p.textures[i];
        replacement->types=extended;
        replacement->special=p.textures[extra-1];
        replacement->count=typeCount+extra;
    }
    // Keep the game's relative spacing when a full row needs to shrink.
    void fit(PanelState& g){
        if(!index){
            start=g.position.x;
            auto b=host->exeBase;
            float scale=*reinterpret_cast<float*>(b+0x9dc08c);
            float edge=*reinterpret_cast<float*>(b+worldRva+0xae84)*scale;
            float step=target==VUE_OVERLAYS?60.f:(target==VUE_REPLACEMENT?72.f:85.f);
            float span=(base+extra-1)*step*scale+g.w;
            if(target==VUE_REPLACEMENT)span+=85*scale;
            if(edge>start+20*scale&&span>0)ratio=std::min(1.f,(edge-start-20*scale)/span);
        }
        g.position.x=start+(g.position.x-start)*ratio;
        g.w*=ratio;
        g.h*=ratio;
    }
};
thread_local IconRow* activeRow=nullptr;
bool rowCollision(void* panel,Point3* mouse,float dx,float dy){
    auto hit=reinterpret_cast<Collision>(placeCollision.get());
    if(!hit)return false;
    auto row=activeRow;
    if(!row||!row->base||!row->extra||row->index>=row->base+row->extra)
        return hit(panel,mouse,dx,dy);
    auto b=host->exeBase;
    row->fit(*reinterpret_cast<PanelState*>(b+0xa082f8));
    bool over=hit(panel,mouse,dx,dy);
    int action=row->index++-row->base;
    auto pass=TabPass::current;
    if(action<0){
        if(pass)pass->icon(true,over);
        return over;
    }
    auto& entry=places[row->target].entries.actions[action];
    if(over){
        if(auto clicked=handlePlace(entry)){
            if(clicked->draw)activatePlace(row->target,*clicked);
            else row->clicked=clicked;
        }
        if(!b[worldRva+0xff3])memcpy(b+0xa0831c,b+0x953ba0,16);
    }
    if(pass)pass->icon(false,over,&entry);
    if(action+1==row->extra)row->restore();
    // The native true branch writes a filter index and clears selections.
    return false;
}
void replacementDraw(void* panel,float u,float v,float w,float h,float angle,bool enabled){
    auto draw=reinterpret_cast<DrawPanel>(panelDraw.get());
    if(draw)draw(panel,u,v,w,h,angle,enabled);
    if(activeRow&&activeRow->target==VUE_REPLACEMENT)activeRow->afterSpecial();
}
bool replacementTool(void* panel,Point3* mouse,float dx,float dy){
    auto hit=reinterpret_cast<Collision>(placeCollision.get());
    if(activeRow&&activeRow->target==VUE_REPLACEMENT&&activeRow->ratio<1)
        activeRow->fit(*reinterpret_cast<PanelState*>(host->exeBase+0xa082f8));
    return hit&&hit(panel,mouse,dx,dy);
}
template<int Target>
void runRow(void* object,bool alternate=false){
    TabPass pass(Target,routes[Target],!alternate);
    IconRow row(Target);
    auto prior=activeRow;
    activeRow=&row;
    if constexpr(Target==VUE_OVERLAYS){
        if(overlayTable)memcpy(overlayTable,host->exeBase+0xa2a8a8,overlayBase*sizeof(void*));
        if(!alternate)row.prepare(object);
        reinterpret_cast<void(*)(void*,bool)>(rowOriginal[Target])(object,alternate);
    }else{
        row.prepare(object);
        reinterpret_cast<void(*)(void*)>(rowOriginal[Target])(object);
    }
    row.restore();
    activeRow=prior;
    if(pass.skipped())showPlaceTab(Target,object);
    if(row.clicked)activatePlace(Target,*row.clicked);
}
template<int Target> void singleRow(void* object){runRow<Target>(object);}

// The overlay loop addresses a fixed table directly. Redirect only this
// reference and its adjacent loop limit, leaving the global table untouched.
void updateOverlayTable(){
    auto& p=places[VUE_OVERLAYS];
    if(!rowOriginal[VUE_OVERLAYS])return;
    auto b=host->exeBase;
    auto address=b+0x4c797b;
    auto limit=b+0x4c7b27;
    int count=0;
    while(count<p.entries.count&&p.textures[count])++count;
    if(!overlayTable&&!count)return;
    if(!overlayTable){
        overlayTable=reinterpret_cast<void**>(host->allocNear(address,(overlayBase+4)*sizeof(void*)));
        if(!overlayTable){host->log("Vanilla UI Extender cannot allocate overlay table");return;}
    }
    auto delta=reinterpret_cast<intptr_t>(overlayTable)-reinterpret_cast<intptr_t>(address+7);
    if(delta<INT32_MIN||delta>INT32_MAX||memcmp(address,"\x48\x8d\x3d",3)||
       memcmp(limit,"\x83\xfb",2)||limit[2]!=overlayBase+overlayExtras||
       memcmp(limit+3,"\x0f\x8c\x65\xfe\xff\xff",6)){
        host->log("Vanilla UI Extender overlay loop mismatch");
        selfProblem(L"Extra overlay buttons are off. The game version or another mod does not match.",address);
        return;
    }
    int32_t old;
    memcpy(&old,address+3,4);
    if(address+7+old!=b+0xa2a8a8&&old!=delta){
        host->log("Vanilla UI Extender overlay table already modified");
        selfProblem(L"Extra overlay buttons are off. The game version or another mod does not match.",address);
        return;
    }
    DWORD protection,ignored;
    size_t length=limit+3-address;
    if(!VirtualProtect(address,length,PAGE_EXECUTE_READWRITE,&protection)){
        host->log("Vanilla UI Extender cannot update overlay row");return;
    }
    memcpy(overlayTable,b+0xa2a8a8,overlayBase*sizeof(void*));
    memcpy(overlayTable+overlayBase,p.textures,count*sizeof(void*));
    int32_t offset=int32_t(delta);
    memcpy(address+3,&offset,4);
    limit[2]=static_cast<unsigned char>(overlayBase+count);
    overlayExtras=count;
    VirtualProtect(address,length,protection,&ignored);
    FlushInstructionCache(GetCurrentProcess(),address,length);
}
bool installRow(int target){
    if(!host->installInlineHook)return false;
    auto b=host->exeBase;
    auto install=[&](size_t entry,size_t collision,void* fn,const char* expected,size_t size){
        return !memcmp(b+entry,expected,size)&&
            routeSidebarCall(b+collision,placeCollision.slot,reinterpret_cast<void*>(rowCollision))&&
            host->installInlineHook(b+entry,fn,&rowOriginal[target],
                reinterpret_cast<const unsigned char*>(expected),size,"Vanilla UI Extender icon row");
    };
    switch(target){
    case VUE_VEHICLES:
        return install(0x36c200,0x36c456,reinterpret_cast<void*>(singleRow<VUE_VEHICLES>),
            "\x40\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xac\x24\x00\xed\xff\xff",18);
    case VUE_LINES:
        return install(0x377700,0x37797b,reinterpret_cast<void*>(singleRow<VUE_LINES>),
            "\x48\x8b\xc4\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xa8\xc8\xfc\xff\xff",19);
    case VUE_REPLACEMENT:
        return routeSidebarCall(b+0x63a79d,panelDraw.slot,reinterpret_cast<void*>(replacementDraw))&&
            routeSidebarCall(b+0x63a887,placeCollision.slot,reinterpret_cast<void*>(replacementTool))&&
            install(0x63a420,0x63a646,reinterpret_cast<void*>(singleRow<VUE_REPLACEMENT>),
            "\x48\x8b\xc4\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\x68\xc8",16);
    case VUE_OVERLAYS:
        return !memcmp(b+0x4c797b,"\x48\x8d\x3d\x26\x2f\x56\x00",7)&&
            !memcmp(b+0x4c7b27,"\x83\xfb\x0b\x0f\x8c\x65\xfe\xff\xff",9)&&
            install(0x4c7760,0x4c7a39,reinterpret_cast<void*>(runRow<VUE_OVERLAYS>),
            "\x48\x8b\xc4\x55\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xa8\x78\xfa\xff\xff",19);
    default:return false;
    }
}
