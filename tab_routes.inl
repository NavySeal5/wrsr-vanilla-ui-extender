// Each site follows a complete row. The displaced instructions have no
// relative operands and the following code does not read incoming flags.
// The selected path uses the game's own cleanup and stack checks.
struct BodyRoute {
    unsigned char* state{}; // 0 native, 1 custom requested, 2 body skipped
    bool install(size_t offset,const char* original,size_t n,size_t cleanup,const char* expected){
        if(state)return true;
        auto site=host->exeBase+offset;
        auto finish=host->exeBase+cleanup;
        if(n<5||n>8||memcmp(site,original,n)||memcmp(finish,expected,8))return false;
        auto code=host->allocNear(site,8192);
        if(!code)return false;
        auto flag=code+4096;
        // cmp byte ptr [flag],1 / jne replay / mov byte ptr [flag],2
        memcpy(code,"\x80\x3d\xf9\x0f\0\0\x01\x75\x0c\xc6\x05\xf0\x0f\0\0\x02",16);
        auto jump=[](unsigned char* out,unsigned char* from,unsigned char* to){
            auto d=reinterpret_cast<intptr_t>(to)-reinterpret_cast<intptr_t>(from+5);
            if(d<INT32_MIN||d>INT32_MAX)return false;
            auto displacement=int32_t(d);
            out[0]=0xe9;
            memcpy(out+1,&displacement,4);
            return true;
        };
        unsigned char patch[8]{};
        memset(patch,0x90,n);
        memcpy(code+21,original,n);
        if(!jump(patch,site,code)||!jump(code+16,code+16,finish)||
           !jump(code+21+n,code+21+n,site+n))return false;
        DWORD old,ignored;
        if(!VirtualProtect(flag,4096,PAGE_READWRITE,&ignored)||
           !VirtualProtect(code,4096,PAGE_EXECUTE_READ,&ignored)||
           !FlushInstructionCache(GetCurrentProcess(),code,26+n)||
           !VirtualProtect(site,n,PAGE_EXECUTE_READWRITE,&old))return false;
        bool ok=!memcmp(site,original,n);
        if(ok){
            state=flag;
            *state=0;
            memcpy(site,patch,n);
            FlushInstructionCache(GetCurrentProcess(),site,n);
        }
        VirtualProtect(site,n,old,&ignored);
        return ok;
    }
};
BodyRoute routes[VUE_PLACE_COUNT],tradeDetailRoute;
struct TabPass {
    int target;
    BodyRoute& route;
    float bottom{};
    bool highlight{};
    bool enabled;
    unsigned char saved{};
    TabPass* previous;
    static thread_local TabPass* current;
    TabPass(int id,BodyRoute& r,bool active=true):target(id),route(r),enabled(active),previous(current){
        current=this;
        if(route.state){saved=*route.state;*route.state=0;}
    }
    ~TabPass(){
        if(route.state)*route.state=saved;
        current=previous;
    }
    void icon(bool native,bool over,Action* action=nullptr){
        if(!route.state||!enabled)return;
        auto b=host->exeBase;
        auto& g=*reinterpret_cast<PanelState*>(b+0xa082f8);
        bottom=std::max(bottom,g.position.y+g.h);
        // All five native handlers read the same left press from C3D_INPUT.
        if(native&&over&&selectedPlace==target&&selectedTab&&!b[worldRva+0xff3]&&b[0xa9ef51])
            selectedTab=nullptr; // Leave the press for the game's own handler.
        *route.state=selectedTab&&selectedPlace==target?1:0;
        highlight=over||(!native&&action==selectedTab);
        if(*route.state)memcpy(b+0xa0831c,b+(highlight?0x953ba0:0x9537c0),16);
    }
    bool skipped()const{return route.state&&*route.state==2;}
};
thread_local TabPass* TabPass::current{};
