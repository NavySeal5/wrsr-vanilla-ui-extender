void stage(const float* x,int placement,const char* anchor=""){
    if(stopped)return;
    __try{append(pass.context,pass.window,x,pass.cursor,placement,anchor);}
    __except(host->faultFilter("Vanilla UI Extender building layout",GetExceptionInformation())){
        stopped=true;
        host->log("Vanilla UI Extender disabled building layout after native fault");
    }
}
bool current(void* context,Byte* window,float* y){
    return pass.window==window&&pass.context==context&&pass.cursor==y;
}
void begin(void* context,Byte* window,float* y){
    // The thresholds function returns a height. Bind its pass to the next
    // real cursor without losing the sections already drawn.
    if(!pass.cursor&&pass.window==window&&pass.context==context){
        pass.cursor=y;
        return;
    }
    pass={};
    pass.window=window;pass.context=context;pass.cursor=y;
}
void *oldAssignments{},*oldResources{},*oldThresholds{};
template<class Draw> void assignmentBlock(unsigned index,void* context,Byte* window,
                                           const float* x,float* y,Draw draw){
    if(pass.shared||!context||!window||!x||!y){draw();return;}
    if(!current(context,window,y))begin(context,window,y);
    float column=*x;
    stage(&column,VUE_TOP);
    stage(&column,VUE_BEFORE,assignmentNames[index]);
    draw();
    stage(&column,VUE_AFTER,assignmentNames[index]);
}
void assignments(void* context,float* x,float* y,Byte* window,void* list,const void* label){
    assignmentBlock(0,context,window,x,y,[&]{
        reinterpret_cast<decltype(&assignments)>(oldAssignments)(context,x,y,window,list,label);
    });
}
void resources(void* context,float* x,float* y,Byte* window,void* list,int mode,bool option){
    assignmentBlock(1,context,window,x,y,[&]{
        reinterpret_cast<decltype(&resources)>(oldResources)(context,x,y,window,list,mode,option);
    });
}
float thresholds(void* context,float x,float y,Byte* window){
    auto draw=reinterpret_cast<decltype(&thresholds)>(oldThresholds);
    if(pass.shared||!context||!window)return draw(context,x,y,window);
    float cursor=y;
    assignmentBlock(2,context,window,&x,&cursor,[&]{cursor+=draw(context,x,cursor,window);});
    pass.cursor=nullptr;
    return cursor-y;
}
void layout(void* context,Byte* window,const float* x,float* y){
    if(pass.shared){
        reinterpret_cast<Layout>(previous)(context,window,x,y);
        return;
    }
    if(!current(context,window,y))begin(context,window,y);
    if(x)pass.panelX=*x;
    pass.shared=true;
    stage(x,VUE_TOP);
    reinterpret_cast<Layout>(previous)(context,window,x,y);
    stage(x,VUE_BOTTOM);
    pass={};
}

// These renderers take the window last. Each can return without a heading.
using SharedBlock=void(*)(void*,float*,float*,Byte*);
void* oldBlock[4]{};
struct ActiveBlock {unsigned index;bool shown;};
thread_local ActiveBlock* activeBlock{};
float visibleBlock(unsigned index){
    if(!activeBlock||activeBlock->index!=index||activeBlock->shown)return 0;
    activeBlock->shown=true;
    float start=*pass.cursor;
    stage(&pass.panelX,VUE_BEFORE,sharedNames[index]);
    return *pass.cursor-start;
}
template<unsigned Index> void sharedBlock(void* context,float* x,float* y,Byte* window){
    ActiveBlock block{Index,false};
    auto outer=activeBlock;
    activeBlock=pass.shared&&current(context,window,y)&&!outer?&block:nullptr;
    reinterpret_cast<SharedBlock>(oldBlock[Index])(context,x,y,window);
    activeBlock=outer;
    if(block.shown)stage(&pass.panelX,VUE_AFTER,sharedNames[Index]);
}
void *oldPower{},*oldWater{},*oldStorage{};
void power(void* context,Byte* window,const float* x,float* y){
    bool active=pass.shared&&current(context,window,y)&&read<int>(static_cast<Byte*>(context)+0x5d8)!=0;
    if(active)stage(&pass.panelX,VUE_BEFORE,"electricity");
    float start=active?*y:0;
    reinterpret_cast<Layout>(oldPower)(context,window,x,y);
    if(active&&*y>start)stage(&pass.panelX,VUE_AFTER,"electricity");
}
using Water=void(*)(void*,Byte*,void*,const float*,float*);
void water(void* context,Byte* window,void* site,const float* x,float* y){
    bool active=pass.shared&&current(context,window,y);
    // Water receives the window edge, not the shared text column.
    if(active)stage(&pass.panelX,VUE_BEFORE,"water_sewage");
    float start=active?*y:0;
    reinterpret_cast<Water>(oldWater)(context,window,site,x,y);
    if(active&&*y>start)stage(&pass.panelX,VUE_AFTER,"water_sewage");
}
// The heading is part of the caller. The shared list also draws engineers
// and other vehicles. Match the return address before closing the section.
constexpr unsigned mechanismStart=10,storeStart=14,workerExit=38,mechanismExit=39;
int storeDirection(const Byte* store){
    auto kind=read<unsigned>(store+0x88);
    if(kind==5||kind==6)return -1;
    return store[0x84]?0:store[0x85]?1:-1;
}
void startList(unsigned index,void* context,Byte* window,float* x,float* y,Byte* store){
    if(pass.shared||!context||!window||!x||!y)return;
    if(!current(context,window,y))begin(context,window,y);
    if(index>=storeStart){
        // Plain storage titles have no direction. They can still be first.
        if(!pass.storageSeen)stage(x,VUE_TOP);
        if(!store)return;
        int dir=storeDirection(store);
        if(dir<0||pass.directionSeen[dir])return;
        stage(x,VUE_BEFORE,listNames[2+dir]);
        return;
    }
    pass.listX=*x;
    pass.listReturn=listSites[index].call+5;
    stage(x,VUE_TOP);
    stage(x,VUE_BEFORE,listNames[index>=mechanismStart]);
}
void finishList(unsigned index,uintptr_t caller){
    if(!pass.listReturn||caller!=pass.listReturn||pass.shared)return;
    pass.listReturn=0;
    stage(&pass.listX,VUE_AFTER,listNames[index==mechanismExit]);
}
// Preserve all twelve stack arguments of the native storage renderer.
// Track the first ordinary store and the first store of each direction.
// The internal garbage stand also uses this renderer inside the shared tail.
using Storage=void(*)(void*,Byte*,Byte*,float*,float*,int,bool,float,int,int,int,float,float,float,bool,bool);
bool separateHeading(uintptr_t call){
    for(unsigned i=storeStart;i<std::size(listSites);++i)
        if(listSites[i].call==call)return true;
    return false;
}
void storageBlock(uintptr_t call,void* context,Byte* window,Byte* store,float* x,float* y,int kind,bool input,
             float width,int a,int b,int index,float dx,float dy,float size,bool c,bool d){
    bool active=call>=0x750000&&call<0x810000&&!pass.shared&&window&&store&&x&&y&&
                (!kind||read<int>(store+0x90)!=16);
    int dir=active?storeDirection(store):-1;
    if(active){
        if(!current(context,window,y))begin(context,window,y);
        if(!pass.storageSeen){
            // Some callers draw the title first. Never split it from its
            // contents, even if the corresponding heading hook failed.
            if(!separateHeading(call))stage(x,VUE_TOP);
            if(index<0)stage(x,VUE_BEFORE,"storage");
        }
        if(index<0&&dir>=0&&!pass.directionSeen[dir])
            stage(x,VUE_BEFORE,listNames[2+dir]);
    }
    float start=active?*y:0;
    reinterpret_cast<Storage>(oldStorage)(context,window,store,x,y,kind,input,width,a,b,index,dx,dy,size,c,d);
    // A collapsed indexed store can draw its button without advancing y.
    if(active&&(index>=0||*y>start)){
        if(dir>=0&&!pass.directionSeen[dir]){
            pass.directionSeen[dir]=true;
            stage(x,VUE_AFTER,listNames[2+dir]);
        }
        if(!pass.storageSeen){
            pass.storageSeen=true;
            stage(x,VUE_AFTER,"storage");
        }
    }
}
void storage(void* context,Byte* window,Byte* store,float* x,float* y,int kind,bool input,
             float width,int a,int b,int index,float dx,float dy,float size,bool c,bool d){
    auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(host->exeBase);
    storageBlock(caller-5,context,window,store,x,y,kind,input,width,a,b,index,dx,dy,size,c,d);
}
void installListSites(bool top,const char* anchor){
    auto install=[&](unsigned i){
        if(listResume[i])return true;
        const auto& s=listSites[i];
        auto site=host->exeBase+s.heading;
        if(s.call){
            auto call=host->exeBase+s.call;
            unsigned target=i<mechanismStart?0x79c040:i<storeStart?0x7e2870:0x73cdb0;
            if(*call!=0xe8||s.call+5+read<unsigned>(call+1)!=target){
                host->log("Vanilla UI Extender unexpected %s list call at %x",anchor,s.call);
                return false;
            }
        }
        if(s.length>=14&&s.length<=sizeof s.bytes&&!memcmp(site,s.bytes,s.length)&&
           host->installInlineHook(site,s.entry,&listResume[i],s.bytes,s.length,anchor))return true;
        host->log("Vanilla UI Extender unavailable %s at %x",anchor,s.heading);
        selfProblem(L"Some building window sections are not at the selected position. The game version or another mod does not match.",site);
        return false;
    };
    if(top){
        // Only named after-anchors need the worker and mechanism exits.
        for(unsigned i=0;i<std::size(listSites);++i)
            if(listSites[i].call)install(i);
    }else if(!strcmp(anchor,"workers")){
        if(install(workerExit))for(unsigned i=0;i<mechanismStart;++i)install(i);
    }else if(!strcmp(anchor,"mechanisms")){
        if(install(mechanismExit))for(unsigned i=mechanismStart;i<storeStart;++i)install(i);
    }else if(oldStorage&&(!strcmp(anchor,"storage_input")||!strcmp(anchor,"storage_output"))){
        for(unsigned i=storeStart;i<workerExit;++i)install(i);
    }
}
void installRoutes(int placement,const char* anchor){
    const bool top=placement==VUE_TOP;
    constexpr Byte powerEntry[]{0x4c,0x8b,0xdc,0x55,0x56,0x41,0x54,0x49,0x8d,0xab,0xa8,0xfe,0xff,0xff};
    constexpr Byte waterEntry[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0xa8,0x38,0xfd,0xff,0xff};
    constexpr Byte storageEntry[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    auto route=[](size_t rva,void* fn,void** old,const auto& bytes,const char* name){
        auto site=host->exeBase+rva;
        if(memcmp(site,bytes,sizeof bytes)||!host->installInlineHook(site,fn,old,bytes,sizeof bytes,name)){
            host->log("Vanilla UI Extender unavailable anchor %s. Using missing anchor policy.",name);
            selfProblem(L"Some building window sections are not at the selected position. The game version or another mod does not match.",site);
            return false;
        }
        return true;
    };
    // Install the entry first. If the visibility hook fails the wrapper only forwards.
    auto block=[&](unsigned i,size_t entry,SharedBlock wrapper,const auto& prefix,
                   size_t heading,void(*visible)(),const auto& instructions){
        if(strcmp(anchor,sharedNames[i])||oldBlock[i])return;
        if(route(entry,reinterpret_cast<void*>(wrapper),&oldBlock[i],prefix,sharedNames[i]))
            route(heading,reinterpret_cast<void*>(visible),&sectionResume[i],instructions,sharedNames[i]);
    };
    constexpr Byte offices[]{0x48,0x89,0x54,0x24,0x10,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    constexpr Byte officeTitle[]{0xc6,0x44,0x24,0x38,0,0x48,0x89,0x44,0x24,0x28,0x48,0x8d,0x45,0xe8};
    constexpr Byte maintenance[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    constexpr Byte maintenanceTitle[]{0x44,0x0f,0xb6,0xf0,0x88,0x44,0x24,0x50,0xf3,0x45,0x0f,0x10,0x19,0xf3,0x44,0x0f,0x11,0x5c,0x24,0x68};
    constexpr Byte garbage[]{0x48,0x8b,0xc4,0x4c,0x89,0x40,0x18,0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57};
    constexpr Byte garbageTitle[]{0x0f,0x28,0xde,0x48,0x89,0x44,0x24,0x30,0xf3,0x0f,0x58,0xb4,0x24,0x18,0x01,0,0};
    constexpr Byte vehicles[]{0x48,0x8b,0xc4,0x4c,0x89,0x40,0x18,0x48,0x89,0x50,0x10,0x55,0x56,0x57};
    constexpr Byte vehicleTitle[]{0xf3,0x41,0x0f,0x59,0xc1,0xf3,0x0f,0x58,0xf0,0xba,0xb4,0x07,0,0};
    block(0,0x7af980,sharedBlock<0>,offices,0x7afb40,officesVisible,officeTitle);
    block(1,0x7b2820,sharedBlock<1>,maintenance,0x7b28df,maintenanceVisible,maintenanceTitle);
    block(2,0x7b2580,sharedBlock<2>,garbage,0x7b26ae,garbageVisible,garbageTitle);
    block(3,0x7e0940,sharedBlock<3>,vehicles,0x7e0a71,vehiclesVisible,vehicleTitle);
    constexpr Byte resourceEntry[]{0x48,0x8b,0xc4,0x4c,0x89,0x40,0x18,0x48,0x89,0x50,0x10,0x55,0x53,0x56};
    constexpr Byte thresholdEntry[]{0x4c,0x8b,0xdc,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x49,0x8d,0x6b,0x88};
    if((top||!strcmp(anchor,assignmentNames[0]))&&!oldAssignments)
        route(0x7a8970,reinterpret_cast<void*>(assignments),&oldAssignments,maintenance,assignmentNames[0]);
    if((top||!strcmp(anchor,assignmentNames[1]))&&!oldResources)
        route(0x7adfb0,reinterpret_cast<void*>(resources),&oldResources,resourceEntry,assignmentNames[1]);
    if((top||!strcmp(anchor,assignmentNames[2]))&&!oldThresholds)
        route(0x7a6860,reinterpret_cast<void*>(thresholds),&oldThresholds,thresholdEntry,assignmentNames[2]);
    static bool attempted{};
    if(!attempted){
        attempted=true;
        route(0x7388e0,reinterpret_cast<void*>(power),&oldPower,powerEntry,"VUE electricity");
        route(0x72aed0,reinterpret_cast<void*>(water),&oldWater,waterEntry,"VUE water and sewage");
        route(0x73cdb0,reinterpret_cast<void*>(storage),&oldStorage,storageEntry,"VUE storage");
    }
    installListSites(top,top?"VUE top":anchor);
}
