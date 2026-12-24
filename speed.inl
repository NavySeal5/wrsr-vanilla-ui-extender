namespace topbar {
using Size=void(*)(void*,float,float);
using DrawPanel=void(*)(void*,float,float,float,float,float,bool);
using Mouse=float*(*)(void*,float*);
struct Point {float x,y,z;};
using Position=void(*)(void*,const Point*);
Chain dimensions,position,drawPanel,mouse,press,consume,centerText;
Chain rightText;
using Value=const wchar_t*(*)(double,void*);
Value panelValue{};
void* panelData{};
speed::Row row;
speed::Layout* positions;
unsigned draws;
bool visible;
bool speedPress;
float scale,midpoint;
using CreateTexture=void*(*)(void*,const char*);
using LoadTexture=void(*)(void*,const char*,int,int,int,int);
using SetTexture=void(*)(void*,int,void*);

void drawBar(void* panel,float u0,float v0,float u1,float v1,float depth,bool render){
    auto original=reinterpret_cast<DrawPanel>(drawPanel.get());
    if(!original)return;
    auto b=host->exeBase;
    draws=0;
    row.sealed=true;
    scale=building::read<float>(b+0x9dc08c);
    midpoint=building::read<int>(b+0x9e0374)*.5f;
    // The alternate HUD draws a fourth native button in this space.
    visible=(row.count||panelValue)&&scale>=.25f&&scale<=4&&midpoint>0&&!b[worldRva+0x10c0];
    *positions=speed::layout(visible?row.count:0,visible?2*midpoint/scale:0,visible&&panelValue);
    auto size=reinterpret_cast<Size>(dimensions.get());
    auto place=reinterpret_cast<Position>(position.get());
    if(!visible||!size||!place||positions->extension<=0){
        original(panel,u0,v0,u1,v1,depth,render);
        return;
    }
    // SetDimensions and SetPosition store these values on the verified engine build.
    auto bytes=static_cast<unsigned char*>(panel);
    float width=building::read<float>(bytes+0x288);
    float height=building::read<float>(bytes+0x28c);
    auto center=building::read<Point>(bytes+0x290);
    float extra=positions->extension*scale;
    float left=center.x-width*.5f;
    // Keep the logo, divider and end cap at their native sizes.
    auto strip=[&](float start,float end,float x0,float x1){
        Point at{(x0+x1)*.5f,center.y,center.z};
        size(panel,x1-x0,height);
        place(panel,&at);
        original(panel,u0+(u1-u0)*start,v0,u0+(u1-u0)*end,v1,depth,render);
    };
    // The divider is at column 1459 in the 2048-pixel texture. Center it
    // between the temperature field's right edge and the population icon.
    float gapCenter=(positions->weather+100+positions->population-positions->icon*.5f)*.5f;
    float shift=gapCenter*scale-width*(1459.f/2048-.5f);
    float fixedEnd=left+width*.625f;
    float dividerStart=left+width*.6875f+shift;
    float dividerEnd=left+width*.75f+shift;
    float cap=left+width*.9375f+extra;
    strip(0,.625f,left,fixedEnd);
    strip(.625f,.6875f,fixedEnd,dividerStart);
    strip(.6875f,.75f,dividerStart,dividerEnd);
    strip(.75f,.9375f,dividerEnd,cap);
    strip(.9375f,1,cap,left+width+extra);
    // Collision follows this draw. Cover all strips with one rectangle.
    center.x+=extra*.5f;
    size(panel,width+extra,height);
    place(panel,&center);
}
void drawSpeed(void* panel,float a,float b,float c,float d,float e,bool f){
    auto original=reinterpret_cast<DrawPanel>(drawPanel.get());
    if(!original)return;
    // Use the dimmer of pause and normal as the native idle color.
    static float idle[4]{};
    if(panel&&visible&&row.count&&draws<2){
        auto tint=reinterpret_cast<float*>(static_cast<unsigned char*>(panel)+0x2ac);
        if(!draws||tint[3]<idle[3])memcpy(idle,tint,sizeof idle);
    }
    if(visible&&row.count&&!draws){
        auto down=reinterpret_cast<Press>(press.get());
        speedPress=down&&down(host->exeBase+0xa9ec50);
    }
    if(!visible||++draws!=3||!row.count){
        original(panel,a,b,c,d,e,f);
        return;
    }
    auto base=host->exeBase;
    auto world=base+worldRva;
    auto input=base+0xa9ec50;
    auto font=building::read<void*>(base+0x9df328);
    auto device=building::read<void*>(base+0xa34dc8);
    auto print=reinterpret_cast<decltype(TsmBuildingFrame::print)>(centerText.get());
    auto cursor=reinterpret_cast<Mouse>(mouse.get());
    if(!font||!print||!cursor){
        original(panel,a,b,c,d,e,f);
        return;
    }
    float point[3]{};
    cursor(input,point);
    bool enabled=building::read<int>(world+0xada4)==-1&&!world[0xff3];
    speed::Button* selected=nullptr;
    for(unsigned i=0;i<row.count;++i){
        auto& item=row.buttons[i];
        if(item.active&&item.active(item.data)){selected=&item;break;}
    }
    if(panel&&selected&&(!strcmp(selected->id,"custom_time.first")||!strcmp(selected->id,"custom_time.second"))){
        // The native fast button still owns its click and collision state.
        float x=(point[0]-midpoint)/scale,y=point[1]/scale;
        bool overFast=enabled&&x>=207.5f&&x<252.5f&&y>=2&&y<57;
        auto nativeTint=reinterpret_cast<float*>(static_cast<unsigned char*>(panel)+0x2ac);
        float previous[4];
        memcpy(previous,nativeTint,sizeof previous);
        if(!overFast)memcpy(nativeTint,idle,sizeof idle);
        original(panel,a,b,c,d,e,f);
        memcpy(nativeTint,previous,sizeof previous);
        if(overFast){
            if(speedPress)selected->click(selected->data);
        }
    }else original(panel,a,b,c,d,e,f);
    for(unsigned i=0;i<row.count;++i){
        auto& button=row.buttons[i];
        bool hover=enabled&&positions->hit(i,(point[0]-midpoint)/scale,point[1]/scale);
        if(hover){
            auto down=reinterpret_cast<Press>(press.get());
            auto take=reinterpret_cast<Press>(consume.get());
            if(down&&take&&down(input)&&take(input))button.click(button.data);
        }
        bool active=selected==&button;
        unsigned color=active?0xffce2727u:hover?0xff24170fu:0xff785e52u;
        if(button.texture&&device){
            auto bytes=static_cast<unsigned char*>(panel);
            auto& geometry=*reinterpret_cast<PanelState*>(bytes+0x288);
            auto saved=geometry;
            auto tint=reinterpret_cast<float*>(bytes+0x2ac);
            float old[4];
            memcpy(old,tint,sizeof old);
            auto methods=*static_cast<void***>(button.texture);
            reinterpret_cast<SetTexture>(methods[14])(button.texture,0,device);
            // The speed PNGs have the same vertical margins as the native fast icon.
            float available=positions->pitch*scale;
            float width=saved.w<available?saved.w:available;
            geometry={width,saved.h,{midpoint+positions->center(i)*scale,saved.position.y,saved.position.z}};
            bool customTime=!strcmp(button.id,"custom_time.first")||!strcmp(button.id,"custom_time.second");
            unsigned iconColor=customTime?color:0xffffffffu;
            tint[0]=((iconColor>>16)&255u)/255.f;
            tint[1]=((iconColor>>8)&255u)/255.f;
            tint[2]=(iconColor&255u)/255.f;
            tint[3]=1.f;
            original(panel,0,0,1,1,0,true);
            geometry=saved;
            memcpy(tint,old,sizeof old);
            continue;
        }
        // PrintCenterUnicode takes an offset from the horizontal screen center.
        print(base+0x9e0fc0,font,positions->center(i)*scale,16*scale,
              color,L"%ls",button.label);
    }
}

// Redirect individual scalar loads. The original constants have other users.
// Until registration succeeds the replacement fields retain their vanilla values.
bool redirect(size_t rva,const char* expected,size_t length,float* value){
    auto site=host->exeBase+rva;
    auto delta=reinterpret_cast<intptr_t>(value)-reinterpret_cast<intptr_t>(site+length);
    if(delta<INT32_MIN||delta>INT32_MAX||memcmp(site,expected,length))return false;
    int32_t displacement=int32_t(delta);
    DWORD old,ignored;
    if(!VirtualProtect(site,length,PAGE_EXECUTE_READWRITE,&old))return false;
    bool ok=!memcmp(site,expected,length);
    if(ok)memcpy(site+length-4,&displacement,4);
    VirtualProtect(site,length,old,&ignored);
    FlushInstructionCache(GetCurrentProcess(),site,length);
    return ok;
}
bool bindLayout(){
    // Both the main weather value and its expanded details use the text origin.
    return redirect(0x33b1ca,"\xf3\x0f\x59\x0d\xc6\x71\x61\x00",8,&positions->weatherTextTerm)&&
        redirect(0x33b204,"\xf3\x44\x0f\x59\x2d\xe7\x71\x61\x00",9,&positions->weather)&&
        // The native hover pass repeats the drawing loop's start and spacing.
        redirect(0x3452ba,"\xf3\x0f\x59\x05\x16\xd2\x60\x00",8,&positions->population)&&
        redirect(0x345363,"\xf3\x0f\x59\x15\x1d\xce\x60\x00",8,&positions->step)&&
        redirect(0x345373,"\xf3\x0f\x59\x05\x2d\xcd\x60\x00",8,&positions->extra)&&
        redirect(0x339f8c,"\xf3\x0f\x59\x05\x44\x85\x61\x00",8,&positions->population)&&
        redirect(0x33a01c,"\xf3\x44\x0f\x59\x05\x63\x81\x61\x00",9,&positions->step)&&
        redirect(0x33a02c,"\xf3\x0f\x59\x05\x74\x80\x61\x00",8,&positions->extra);
}
bool install(){
    if(!host->allocNear||!verifiedModules()||
       !dimensions.resolve("?SetDimensions@C3D_PANEL2D@@QEAAXMM@Z",0x2da20,0x8b1948,"top bar size")||
       !position.resolve("?SetPosition@C3D_PANEL2D@@QEAAXAEBVC3DVECTOR3@@@Z",0x2da40,0x8b1940,"top bar position")||
       !drawPanel.resolve("?Draw@C3D_PANEL2D@@QEAAXMMMMM_N@Z",0xbb3c0,0x8b1900,"speed draw")||
       !mouse.resolve("?GetMouseSolid@C3D_INPUT@@QEAA?AVC3DVECTOR3@@XZ",0x7cc80,0x8b1908,"speed cursor")||
       !press.resolve("?GetMouseLeftPress@C3D_INPUT@@QEAA_NXZ",0x4d410,0x8b1958,"speed press")||
       !consume.resolve("?GetMouseLeftPressAOff@C3D_INPUT@@QEAA_NXZ",0x4d530,0x8b1950,"speed consume")||
       !centerText.resolve("?PrintCenterUnicode@C3D_FONTMANAGER@@QEAAXPEAVC3D_FONT@@MMKPEB_WZZ",0x57b60,0x8b1928,"speed text"))return false;
    auto base=host->exeBase;
    auto storage=host->allocNear(base+0x339f8c,sizeof(speed::Layout));
    DWORD old;
    if(!storage||!VirtualProtect(storage,sizeof(speed::Layout),PAGE_READWRITE,&old))return false;
    positions=new(storage) speed::Layout{};
    return bindLayout()&&
        routeSidebarCall(base+0x339296,drawPanel.slot,reinterpret_cast<void*>(drawSpeed))&&
        routeSidebarCall(base+0x3389ac,drawPanel.slot,reinterpret_cast<void*>(drawBar));
}
bool ensureBar(){static const bool ready=install();return ready;}
int registerButtons(const TsmSpeedButton* items,unsigned count){
    auto candidate=row;
    if(!candidate.add(items,count)){
        host->log("Vanilla UI Extender rejected invalid, duplicate, excess or late speed buttons");return 0;
    }
    if(!ensureBar()){
        host->log("Vanilla UI Extender speed controls unavailable. Check game bindings.");
        selfProblem(L"Extra speed buttons are off. The game version or another mod does not match.");
        return 0;
    }
    bool hasIcon=false;
    for(unsigned i=0;i<count;++i)if(items[i].icon&&*items[i].icon){
        // A missing file keeps the text label.
        if(icons::resolve(items[i].icon,items[i].icon)==icons::Unavailable)return 0;
        hasIcon=true;
    }
    if(hasIcon&&!ensureIcons())host->log("Vanilla UI Extender uses speed text because icon loading is unavailable");
    row=candidate;
    host->log("Vanilla UI Extender registered %u speed buttons",count);
    return 1;
}
// These two native calls have fixed formats, %ls and %.0f%% respectively.
void populationText(void* manager,void* font,float x,float y,unsigned color,const wchar_t* format,...){
    auto print=reinterpret_cast<decltype(TsmBuildingFrame::print)>(rightText.get());
    if(!print)return;
    va_list args;
    va_start(args,format);
    auto text=va_arg(args,const wchar_t*);
    va_end(args);
    print(manager,font,x+(positions->populationEnd-140)*scale,y,color,format,text);
}
void indicatorText(void* manager,void* font,float x,float y,unsigned color,const wchar_t* format,...){
    auto print=reinterpret_cast<decltype(TsmBuildingFrame::print)>(rightText.get());
    if(!print)return;
    va_list args;
    va_start(args,format);
    double percent=va_arg(args,double);
    va_end(args);
    auto text=panelValue?panelValue(percent,panelData):nullptr;
    if(text&&*text&&wcsnlen(text,5)<=4)print(manager,font,x,y,color,L"%ls",text);
    else print(manager,font,x,y,color,format,percent);
}
bool installPanel(){
    auto base=host->exeBase;
    auto limit=base+0x33a541;
    static constexpr unsigned char loop[]={0x83,0xfe,4,0x0f,0x8c,0xc6,0xfa,0xff,0xff};
    if(memcmp(limit,loop,sizeof loop)||
       !rightText.resolve("?PrintRightUnicode@C3D_FONTMANAGER@@QEAAXPEAVC3D_FONT@@MMKPEB_WZZ",0x57f30,0x8b1918,"indicator text")||
       !redirect(0x339fd9,"\xf3\x44\x0f\x10\x25\x0a\x80\x61\x00",9,&positions->icon)||
       !redirect(0x33a1f0,"\xf3\x0f\x59\x15\xf4\x7e\x61\x00",8,&positions->textEnd)||
       !redirect(0x33a26f,"\xf3\x0f\x59\x15\x75\x7e\x61\x00",8,&positions->textEnd)||
       !redirect(0x33a2fb,"\xf3\x0f\x59\x15\xe9\x7d\x61\x00",8,&positions->textEnd)||
       !redirect(0x33a387,"\xf3\x0f\x59\x15\x5d\x7d\x61\x00",8,&positions->textEnd)||
       !redirect(0x33a413,"\xf3\x0f\x59\x15\xd1\x7c\x61\x00",8,&positions->textEnd)||
       !routeSidebarCall(base+0x33a460,rightText.slot,reinterpret_cast<void*>(indicatorText))||
       !routeSidebarCall(base+0x33a1b6,rightText.slot,reinterpret_cast<void*>(populationText)))return false;
    // Enable the existing fifth iteration only after all dependencies are ready.
    DWORD old,ignored;
    if(!VirtualProtect(limit,sizeof loop,PAGE_EXECUTE_READWRITE,&old))return false;
    bool ok=!memcmp(limit,loop,sizeof loop);
    if(ok)limit[2]=5;
    VirtualProtect(limit,sizeof loop,old,&ignored);
    FlushInstructionCache(GetCurrentProcess(),limit,sizeof loop);
    return ok;
}
int registerPanel(Value value,void* data){
    if(!value||panelValue||row.sealed||!ensureBar()||!installPanel()){
        host->log("Vanilla UI Extender rejected satiety panel. Check registration and native bindings.");
        if(value&&!panelValue&&!row.sealed)selfProblem(L"The satiety panel is off. The game version or another mod does not match.");
        return 0;
    }
    panelValue=value;
    panelData=data;
    host->log("Vanilla UI Extender registered satiety panel");
    return 1;
}
}
