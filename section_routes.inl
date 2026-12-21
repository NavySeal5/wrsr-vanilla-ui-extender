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
void begin(void* context,Byte* window,const float* x,float* y){
    pass={};
    pass.window=window;pass.context=context;pass.cursor=y;
    stage(x,VUE_TOP);
}
void layout(void* context,Byte* window,const float* x,float* y){
    if(pass.shared){
        reinterpret_cast<Layout>(previous)(context,window,x,y);
        return;
    }
    if(!current(context,window,y))begin(context,window,x,y);
    pass.shared=true;
    reinterpret_cast<Layout>(previous)(context,window,x,y);
    stage(x,VUE_BOTTOM);
    pass={};
}

void *oldPower{},*oldWater{},*oldStorage{};
void power(void* context,Byte* window,const float* x,float* y){
    bool active=pass.shared&&current(context,window,y)&&read<int>(static_cast<Byte*>(context)+0x5d8)!=0;
    if(active)stage(x,VUE_BEFORE,"electricity");
    float start=active?*y:0;
    reinterpret_cast<Layout>(oldPower)(context,window,x,y);
    if(active&&*y>start)stage(x,VUE_AFTER,"electricity");
}
using Water=void(*)(void*,Byte*,void*,const float*,float*);
void water(void* context,Byte* window,void* site,const float* x,float* y){
    bool active=pass.shared&&current(context,window,y);
    if(active)stage(x,VUE_BEFORE,"water_sewage");
    float start=active?*y:0;
    reinterpret_cast<Water>(oldWater)(context,window,site,x,y);
    if(active&&*y>start)stage(x,VUE_AFTER,"water_sewage");
}
// Preserve all twelve stack arguments of the native storage renderer.
// A building can draw several stores. Use the first ordinary store only.
// The internal garbage stand also uses this renderer inside the shared tail.
using Storage=void(*)(void*,Byte*,Byte*,float*,float*,int,bool,float,int,int,int,float,float,float,bool,bool);
void storageBlock(bool ordinary,void* context,Byte* window,Byte* store,float* x,float* y,int kind,bool input,
             float width,int a,int b,int index,float dx,float dy,float size,bool c,bool d){
    bool active=ordinary&&!pass.shared&&window&&store&&x&&y&&
                (!kind||read<int>(store+0x90)!=16);
    if(active){
        if(!current(context,window,y))begin(context,window,x,y);
        stage(x,VUE_BEFORE,"storage");
    }
    float start=active?*y:0;
    reinterpret_cast<Storage>(oldStorage)(context,window,store,x,y,kind,input,width,a,b,index,dx,dy,size,c,d);
    if(active&&*y>start)stage(x,VUE_AFTER,"storage");
}
void storage(void* context,Byte* window,Byte* store,float* x,float* y,int kind,bool input,
             float width,int a,int b,int index,float dx,float dy,float size,bool c,bool d){
    auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(host->exeBase);
    storageBlock(caller>=0x750000&&caller<0x810000,context,window,store,x,y,kind,input,width,a,b,index,dx,dy,size,c,d);
}
void installRoutes(){
    static bool attempted{};
    if(attempted)return;
    attempted=true;
    constexpr Byte powerEntry[]{0x4c,0x8b,0xdc,0x55,0x56,0x41,0x54,0x49,0x8d,0xab,0xa8,0xfe,0xff,0xff};
    constexpr Byte waterEntry[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0xa8,0x38,0xfd,0xff,0xff};
    constexpr Byte storageEntry[]{0x48,0x8b,0xc4,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    auto route=[](size_t rva,void* fn,void** old,const auto& bytes,const char* name){
        auto site=host->exeBase+rva;
        if(memcmp(site,bytes,sizeof bytes)||!host->installInlineHook(site,fn,old,bytes,sizeof bytes,name))
            host->log("Vanilla UI Extender unavailable anchor %s. Using missing anchor policy.",name);
    };
    route(0x7388e0,reinterpret_cast<void*>(power),&oldPower,powerEntry,"VUE electricity");
    route(0x72aed0,reinterpret_cast<void*>(water),&oldWater,waterEntry,"VUE water and sewage");
    route(0x73cdb0,reinterpret_cast<void*>(storage),&oldStorage,storageEntry,"VUE storage");
}
