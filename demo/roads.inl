// Native construction tests. Run all callbacks on the game thread.
namespace roads {
struct Action {int number;const char* id;const char* icon;const char* tool;};
Action actions[]={
    {18,"vue_demo_18","gui/vue_demo_18.png","road_asphalt"},
    {19,"vue_demo_19","gui/vue_demo_19.png","road_gravel"},
    {20,"vue_demo_20","gui/vue_demo_20.png","road_mud"},
    {21,"vue_demo_21","gui/vue_demo_21.png",nullptr},
    {22,"vue_demo_22","gui/vue_demo_22.png",nullptr}
};
int handles[3]{};
struct State {
    unsigned before{},after{},errors{},clicks{};
    int last{};
    bool success{};
} state;
void before(void*){
    if(state.before!=state.after)++state.errors;
    ++state.before;
}
void after(void*){
    if(state.before!=++state.after)++state.errors;
}
void click(void* data){
    auto& action=*static_cast<Action*>(data);
    state.last=action.number;
    ++state.clicks;
    state.success=!action.tool||shared->selectNativeTool(action.tool)!=0;
    host->log("Vanilla UI Extender Demo clicked %s result=%d count=%u",action.id,int(state.success),state.clicks);
}
int gravel(void*){return shared->isNativeToolActive("road_gravel");}
const wchar_t* status(int handle){
    if(!handle)return L"Rejected";
    switch(shared->getNativeChoiceStatus(handle)){
    case VUE_CHOICE_PENDING:return L"Pending";
    case VUE_CHOICE_APPLIED:return L"Applied";
    case VUE_CHOICE_MISSING:return L"Missing";
    case VUE_CHOICE_CONFLICT:return L"Conflict";
    case VUE_CHOICE_FULL:return L"Full";
    case VUE_CHOICE_INVALID:return L"Invalid";
    default:return L"Unknown";
    }
}
void panel(const TsmMapFrame* f,void*){
    auto c=tools(f);
    if(!c||!c->fillRect||!f->print)return;
    const float s=f->scale,w=440*s,x=(f->width-w)/2,y=80*s;
    if(x<0||y+108*s>f->height)return;
    c->fillRect(c,x,y,w,108*s,0xe51b2832U);
    char id[64]{};
    bool active=shared->getActiveNativeToolId(id,sizeof id)!=0;
    wchar_t text[128]{};
    auto line=[&](int row,unsigned color){
        f->print(f->manager,f->font,x+10*s,y+(6+24*row)*s,color,L"%ls",text);
    };
    swprintf_s(text,L"Demo    Tool  %.30hs    Panel road %ls",active?id:"none",
               shared->hasNativeTool("road_panel")?L"present":L"absent");
    line(0,0xff8fe4dfU);
    swprintf_s(text,L"Before %u    After %u    Errors %u",state.before,state.after,state.errors);
    line(1,state.errors?0xffffa379U:0xffffffffU);
    swprintf_s(text,L"21 %ls    22 %ls    Hide panel %ls",status(handles[0]),status(handles[1]),status(handles[2]));
    line(2,0xffffffffU);
    if(state.last)swprintf_s(text,L"Last %d    %ls    Clicks %u",state.last,state.success?L"OK":L"Blocked",state.clicks);
    else wcscpy_s(text,L"Select a demo button from 18 to 22.");
    line(3,state.last&&!state.success?0xffffa379U:0xffffd681U);
}
void start(const TsmVanillaUIExtenderApi* a){
    state={};
    if(a->structSize<offsetof(TsmVanillaUIExtenderApi,getNativeChoiceStatus)+sizeof(a->getNativeChoiceStatus)||
       !a->enableNativeTools||!a->hasNativeTool||!a->getActiveNativeToolId||!a->isNativeToolActive||
       !a->registerConstructionDraw||!a->selectNativeTool||!a->setNativeToolIcon||!a->setNativeToolActiveIcon||
       !a->addNativeChoice||!a->hideNativeChoice||!a->getNativeChoiceStatus||!a->registerMapLayer||
       !a->registerRepublicReset||!a->enableNativeTools()||
       !a->registerRepublicReset("vue_demo.roads",[](void*){state={};},nullptr)||
       !a->registerConstructionDraw("vue_demo.roads",before,after,nullptr)){
        host->log("Vanilla UI Extender Demo road tests require 1.28 and the construction hooks.");
        return;
    }
    const TsmMapLayer layer{sizeof(layer),"vue_demo.roads",VUE_MAP_ABOVE_UI,120,
        [](void*){return 1;},panel,nullptr};
    if(!a->registerMapLayer(&layer)){
        host->log("Vanilla UI Extender Demo road panel unavailable. Skipped road tests.");
        return;
    }
    for(int i=0;i<3;++i){
        auto& e=actions[i];
        TsmVanillaUIExtenderItem item{sizeof item,e.id,"vue_demo","demo.roads",L"Road shortcuts",
            e.icon,30,e.number,click,&e};
        if(!a->registerCategoryItem(&item,L"Vanilla UI Extender Demo"))
            host->log("Vanilla UI Extender Demo rejected road shortcut %d",e.number);
    }
    if(!a->setNativeToolIcon("road_gravel","gui/vue_demo_gravel.png")||
       !a->setNativeToolActiveIcon("road_gravel","gui/vue_demo_gravel_active.png",gravel,nullptr))
        host->log("Vanilla UI Extender Demo could not set both gravel icons.");
    for(int i=0;i<2;++i){
        auto& e=actions[i+3];
        TsmVanillaUIExtenderChoice choice{e.id,e.icon,click,&e};
        handles[i]=a->addNativeChoice("roads","road_asphalt",&choice,-1);
    }
    handles[2]=handles[0]&&handles[1]?a->hideNativeChoice("roads","road_asphalt","road_panel"):0;
    host->log("Vanilla UI Extender Demo road requests 21=%d 22=%d hide=%d",handles[0],handles[1],handles[2]);
}
}
