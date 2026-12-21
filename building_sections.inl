namespace building {
using Byte=unsigned char;
using Layout=void(*)(void*,Byte*,const float*,float*);
using Toggle=bool(*)(void*,void*,float,float,bool,float);
using Boundary=void(*)(void*,float*);
struct State {
    uintptr_t window{},building{};
    ULONGLONG last{},expansion{};
};
struct Section {
    char id[64]{};
    wchar_t title[96]{};
    int order{};
    decltype(TsmBuildingSection::visible) visible{};
    decltype(TsmBuildingSection::draw) draw{};
    void* data{};
    bool disabled{};
    State states[32]{};
};
Section sections[32];
int count{};
bool sealed{},stopped{};
ULONGLONG serial{};
void* previous{};
Toggle toggle{};
Boundary boundary{};
template<class T> T read(const Byte* p){
    T v;
    memcpy(&v,p,sizeof v);
    return v;
}
bool add(const TsmBuildingSection* p){
    if(sealed||count==32||!p||p->structSize<sizeof(*p)||!p->draw||
       !p->id||!*p->id||strlen(p->id)>=64||!p->title||!*p->title||wcslen(p->title)>=96)return false;
    int pos=0;
    for(int i=0;i<count;++i){
        int cmp=strcmp(sections[i].id,p->id);
        if(!cmp)return false;
        if(sections[i].order<p->order||(sections[i].order==p->order&&cmp<0))++pos;
    }
    std::move_backward(sections+pos,sections+count,sections+count+1);
    auto& s=sections[pos];
    s={};
    strcpy_s(s.id,p->id);
    wcscpy_s(s.title,p->title);
    s.order=p->order;s.visible=p->visible;s.draw=p->draw;s.data=p->userData;
    ++count;
    return true;
}
void disable(Section& s){
    s.disabled=true;
    host->log("Vanilla UI Extender disabled building section %s after callback failure or invalid height",s.id);
}
void render(Section& s,TsmBuildingFrame f,float* cursor,ULONGLONG now){
    f.y=*cursor;
    if(s.visible&&!s.visible(&f,s.data))return;
    auto id=reinterpret_cast<uintptr_t>(f.window);
    auto site=reinterpret_cast<uintptr_t>(f.building);
    State* state=s.states;
    for(auto& entry:s.states){
        if(entry.window==id){state=&entry;break;}
        if(entry.last<state->last)state=&entry;
    }
    if(state->window!=id||state->building!=site||now-state->last>3000)*state={id,site,now,0};
    state->last=now;
    bool closed=toggle(f.context,f.window,f.x-20*f.scale,f.y+15*f.scale,!state->expansion,30);
    f.print(f.manager,f.font,f.x,f.y+4*f.scale,0xff990000U,L"%ls",s.title);
    f.y+=30*f.scale;
    *cursor=f.y;
    if(closed){state->expansion=0;return;}
    if(!state->expansion)state->expansion=++serial;
    f.expansionId=state->expansion;
    float height=s.draw(&f,s.data);
    if(!std::isfinite(height)||height<0||height>100000*f.scale){disable(s);return;}
    *cursor+=height;
}
void checked(Section& s,const TsmBuildingFrame& f,float* cursor,ULONGLONG now){
    try{render(s,f,cursor,now);}catch(...){disable(s);}
}
void guarded(Section& s,const TsmBuildingFrame& f,float* cursor,ULONGLONG now){
    __try{checked(s,f,cursor,now);}
    __except(host->faultFilter(s.id,GetExceptionInformation())){disable(s);}
}
void append(void* context,Byte* window,const float* x,float* y){
    sealed=true;
    if(!window||!context||!x||!y||!host->readablePtr(window,0x698)||read<int>(window+0x248)!=0)return;
    auto site=read<const Byte*>(window+0x240);
    if(!site||!host->readablePtr(site,0x608)||read<float>(site+0x604)!=1)return;
    auto def=read<const Byte*>(site+0x318);
    if(!def||!host->readablePtr(def,0x36c))return;
    auto b=host->exeBase;
    TsmBuildingFrame f{};
    f.structSize=sizeof f;
    f.asset=reinterpret_cast<const char*>(def);
    if(strnlen(f.asset,64)==64)return;
    f.buildingType=read<unsigned>(def+0x368);
    f.mapX=read<float>(site+0x350);f.mapZ=read<float>(site+0x358);
    f.x=*x;f.scale=read<float>(b+0x9dc08c);
    f.context=context;f.window=window;f.building=site;
    f.manager=b+0x9e0fc0;f.font=read<void*>(b+0x9df338);
    f.print=read<decltype(f.print)>(b+0x8b1920);
    if(!f.font||!f.print||!std::isfinite(*x)||!std::isfinite(*y)||!(f.scale>=.25f&&f.scale<=4))return;
    auto now=GetTickCount64();
    for(int i=0;i<count;++i){
        if(sections[i].disabled)continue;
        float start=*y;
        guarded(sections[i],f,y,now);
        if(*y>start)boundary(window+0x680,y);
    }
}
void layout(void* context,Byte* window,const float* x,float* y){
    reinterpret_cast<Layout>(previous)(context,window,x,y);
    if(stopped)return;
    __try{append(context,window,x,y);}
    __except(host->faultFilter("Vanilla UI Extender building layout",GetExceptionInformation())){
        stopped=true;
        host->log("Vanilla UI Extender disabled building layout after native fault");
    }
}
bool install(){
    auto b=host->exeBase;
    constexpr Byte entry[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x57,0x41,0x56};
    constexpr Byte button[]{0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x60};
    constexpr Byte end[]{0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x41,8};
    if(!host->faultFilter||!host->installInlineHook||host->exeSize!=0xae9000||
       b!=reinterpret_cast<Byte*>(GetModuleHandleW(nullptr))||
       !matches(host->exeModule,"3eb4649c01c6a4e01f86ace3bd8135d6359ec3774cf93e17ab69c0f1b65e6d28")||
       memcmp(b+0x72ac60,entry,sizeof entry)||memcmp(b+0x72aaf0,button,sizeof button)||
       memcmp(b+0x45c20,end,sizeof end)||!known(read<void*>(b+0x8b1920),"building text"))return false;
    toggle=reinterpret_cast<Toggle>(b+0x72aaf0);
    boundary=reinterpret_cast<Boundary>(b+0x45c20);
    return host->installInlineHook(b+0x72ac60,reinterpret_cast<void*>(layout),&previous,entry,
                                   sizeof entry,"Vanilla UI Extender building sections")!=0;
}
}
int registerBuildingSection(const TsmBuildingSection* p){
    if(!building::add(p))return 0;
    static const bool ready=building::install();
    if(!ready){
        building::count=0;
        host->log("Vanilla UI Extender building layout unavailable. Check game version and layout hooks.");
        return 0;
    }
    host->log("Vanilla UI Extender registered building section %s",p->id);
    return 1;
}
