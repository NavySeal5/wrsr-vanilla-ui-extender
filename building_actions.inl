extern "C" {
    void actionExit();
    void* actionMore{};
    void* actionDone{};
}
namespace buildingActions {
using building::Byte;
struct Button {
    char key[64];
    wchar_t tooltip[96];
    int order;
    decltype(TsmBuildingAction::visible) visible;
    decltype(TsmBuildingAction::click) click;
    void* data;
    void* texture;
    bool disabled;
};
Button buttons[8]{};
int count{};
bool sealed{},stopped{};
bool add(const TsmBuildingAction* p){
    if(sealed||count==8||!p||p->structSize<sizeof(*p)||!p->click||
       !p->id||!*p->id||strlen(p->id)>=64||!p->tooltip||!*p->tooltip||wcslen(p->tooltip)>=96)return false;
    for(auto c=p->id;*c;++c)
        if(!((*c>='a'&&*c<='z')||(*c>='0'&&*c<='9')||*c=='_'))return false;
    int pos=0;
    for(int i=0;i<count;++i){
        int cmp=strcmp(buttons[i].key,p->id);
        if(!cmp)return false;
        if(buttons[i].order<p->order||(buttons[i].order==p->order&&cmp<0))++pos;
    }
    std::move_backward(buttons+pos,buttons+count,buttons+count+1);
    auto& a=buttons[pos];
    a={};
    strcpy_s(a.key,p->id);
    wcscpy_s(a.tooltip,p->tooltip);
    a.order=p->order;a.visible=p->visible;a.click=p->click;a.data=p->userData;
    ++count;
    return true;
}
void loadIcons(void* manager,CreateTexture create){
    sealed=true;
    for(int i=0;i<count;++i){
        auto& a=buttons[i];
        char path[128];
        sprintf_s(path,"editor/maintab_%s.png",a.key);
        a.texture=create(manager,path);
        if(!a.texture){host->log("Vanilla UI Extender cannot load %s",path);continue;}
        auto methods=*static_cast<void***>(a.texture);
        reinterpret_cast<LoadTexture>(methods[2])(a.texture,path,0,0,1,0);
    }
}
bool invoke(Button& a,const TsmBuildingFrame& f,bool click){
    __try{
        if(click){a.click(&f,a.data);return true;}
        return !a.visible||a.visible(&f,a.data);
    }__except(host->faultFilter(a.key,GetExceptionInformation())){
        a.disabled=true;
        host->log("Vanilla UI Extender disabled building action %s after callback fault",a.key);
        return false;
    }
}
template<class Draw>
int layout(TsmBuildingFrame& f,int eligible,bool more,float size,Draw draw){
    int hidden=0;
    for(int i=0;i<count;++i){
        auto& a=buttons[i];
        if(!a.texture||a.disabled||!invoke(a,f,false))continue;
        if((++eligible>=12)!=more){++hidden;continue;}
        draw(a,f);
        f.x+=size;
    }
    return more?0:hidden;
}
int render(void* context,Byte* window,int eligible,float* row){
    TsmBuildingFrame f{};
    canvas::Canvas tools{};
    if(!building::makeFrame(f,context,window,row,row+1,&tools)||!host->readablePtr(window,0x6c5))return 0;
    auto b=host->exeBase;
    auto device=building::read<void*>(b+0xa34dc8);
    auto mouse=reinterpret_cast<MousePosition>(mousePosition.get());
    auto hit=reinterpret_cast<Collision>(placeCollision.get());
    auto take=reinterpret_cast<Press>(placeConsume.get());
    auto draw=reinterpret_cast<DrawPanel>(panelDraw.get());
    if(!device||!mouse||!hit||!take||!draw)return 0;
    auto input=b+0xa9ec50;
    bool consumed=false;
    auto& panel=*reinterpret_cast<PanelState*>(b+0xa082f8);
    auto tint=reinterpret_cast<float*>(b+0xa0831c);
    auto size=row[2];
    auto world=static_cast<Byte*>(context);
    int extra=layout(f,eligible,window[0x6c4]!=0,size,[&](Button& a,const TsmBuildingFrame& frame){
        auto saved=panel;
        float old[4];
        memcpy(old,tint,sizeof old);
        auto methods=*static_cast<void***>(a.texture);
        reinterpret_cast<SetTexture>(methods[14])(a.texture,0,device);
        panel={size,size,{frame.x,frame.y,0}};
        // Match Rename (0x73746F): Collision changes the point in place.
        Point3 point{};
        mouse(input,&point);
        bool hover=hit(b+0xa08070,&point,5.f*frame.scale,0)&&window[0x20];
        bool clicked=false;
        if(hover){
            canvas::setTooltip(world,a.tooltip);
            clicked=!consumed&&take(input);
            if(clicked)consumed=true;
        }
        tint[0]=tint[1]=tint[2]=1;
        tint[3]=hover?1.f:.82f;
        draw(b+0xa08070,0,0,1,1,0,true);
        panel=saved;
        memcpy(tint,old,sizeof old);
        if(clicked)invoke(a,frame,true);
    });
    row[0]=f.x;
    return extra;
}
bool install(){
    auto b=host->exeBase;
    constexpr Byte code[]{0x85,0xdb,0x75,0x0d,0x41,0x38,0xb7,0xc4,6,0,0,0x0f,0x84,0xcc,1,0,0};
    if(!host->faultFilter||!host->installInlineHook||host->exeSize!=0xae9000||
       b!=reinterpret_cast<Byte*>(GetModuleHandleW(nullptr))||!verifiedModules()||
       memcmp(b+0x738693,code,sizeof code)||!ensureIcons())return false;
    building::bindPointer();
    actionMore=b+0x7386a4;
    actionDone=b+0x738870;
    static void* unused{};
    return host->installInlineHook(b+0x738693,reinterpret_cast<void*>(actionExit),&unused,
                                   code,sizeof code,"Vanilla UI Extender building actions")!=0;
}
int registerAction(const TsmBuildingAction* p){
    int before=count;
    if(!add(p))return 0;
    if(!iconReady(p->id,L"maintab")){
        int i=0;
        while(i<count&&strcmp(buttons[i].key,p->id))++i;
        if(i<count)std::move(buttons+i+1,buttons+count,buttons+i);
        count=before;
        return 0;
    }
    static const bool ready=install();
    if(!ready){
        count=0;
        host->log("Vanilla UI Extender building actions unavailable. Check game build and hooks.");
        selfProblem(L"Building action buttons are off. The game version or another mod does not match.");
        return 0;
    }
    host->log("Vanilla UI Extender registered building action %s",p->id);
    return 1;
}
}
extern "C" int drawBuildingActions(void* context,unsigned char* window,int eligible,float* row){
    if(buildingActions::stopped)return 0;
    __try{return buildingActions::render(context,window,eligible,row);}
    __except(host->faultFilter("Vanilla UI Extender building actions",GetExceptionInformation())){
        buildingActions::stopped=true;
        host->log("Vanilla UI Extender disabled building actions after native fault");
        return 0;
    }
}
