// SOVIET64 1.2.0.9. The builder resets count each frame. The renderer
// at 0x290190 clears the previous event and records the next selection.
struct MainRow { wchar_t title[256]; int style; };
struct MainList { int count; MainRow rows[30]; };
static_assert(sizeof(MainRow)==0x204 && sizeof(MainList)==0x4e5c-0x11e0);
namespace problems { void frame(); }
Sidebar mainActions;
Finish previousMain;
// The native builder handles the selection from the previous frame before
// it writes the new list. Translate that selection before calling the builder.
struct MainLayout {
    MainList* owner{};
    int count{};
    struct Target { int original; Action* action; } targets[30]{};
    Action* translate(MainList& list,int& event,int& index) const {
        if(event!=1||owner!=&list)return nullptr;
        if(index<0||index>=count){event=0;return nullptr;}
        auto target=targets[index];
        index=target.original;
        if(target.action)event=0;
        return target.action;
    }
    void arrange(MainList& list){
        mainActions.sortAndSeal();
        owner=nullptr;
        const int extra=mainActions.enabledCount();
        if(!extra)return; // The hook is also there for problem reports only.
        int n=list.count;
        if(n<=0||n>30-extra){
            static bool warned=false;
            if(!warned){
                host->log("Vanilla UI Extender invalid or full main menu. Skipped extra entries.");
                warned=true;
            }
            return;
        }
        owner=&list;
        count=n+extra;
        // Fill backwards so each native row is read before it is overwritten.
        int out=count;
        for(int gap=n;gap>=0;--gap){
            for(int i=mainActions.count-1;i>=0;--i){
                auto& a=mainActions.actions[i];
                if(!a.enabled())continue;
                int pos=a.mainPosition;
                if(pos==VUE_MAIN_BEFORE_EXIT)pos=n-1;
                else if(pos==VUE_MAIN_END||pos>n)pos=n;
                if(pos!=gap)continue;
                targets[--out]={-1,&a};
                auto& row=list.rows[out];
                wcscpy_s(row.title,a.title);
                row.style=0;
            }
            if(gap){
                targets[--out]={gap-1,nullptr};
                list.rows[out]=list.rows[gap-1];
            }
        }
        list.count=count;
    }
} mainLayout;
void buildMain(void* object){
    republic.change(false);
    auto b=static_cast<unsigned char*>(object);
    auto& list=*reinterpret_cast<MainList*>(b+0x11e0);
    auto action=mainLayout.translate(list,*reinterpret_cast<int*>(b+0x5068),
                                     *reinterpret_cast<int*>(b+0x506c));
    previousMain(object);
    mainLayout.arrange(list);
    // A dialog can build the next frame before the callback returns.
    if(action)callbacks::click(action->key,action->click,action->context);
    problems::frame();
}
bool installMain(){
    auto site=host->exeBase+0x27cb17;
    return host->exeSize>=0xa9ef90&&matches(host->exeModule,"3eb4649c01c6a4e01f86ace3bd8135d6359ec3774cf93e17ab69c0f1b65e6d28")&&
        !memcmp(site-8,"\x83\xf8\x01\x75\x0a\x48\x8b\xcf",8)&&
        !memcmp(site+5,"\xeb\x2b\x83\xf8\x14",5)&&
        routeBuilder(site,buildMain,previousMain,"main menu");
}
// Patch only during startup. TsmPluginStart calls this, so later calls only read the result.
bool mainReady(){
    static const bool ready=installMain();
    return ready;
}
bool addMainAction(const TsmMainMenuAction* action){
    if(!action||action->structSize<sizeof(*action)||action->position<VUE_MAIN_BEFORE_EXIT||
       action->position>30)return false;
    TsmSidebarAction item{sizeof(item),action->id,action->title,action->order,action->onClick,action->userData};
    if(!mainActions.add(&item))return false;
    mainActions.actions[mainActions.count-1].mainPosition=action->position;
    return true;
}
int registerMainMenuAction(const TsmMainMenuAction* action){
    if(!addMainAction(action)){
        host->log("Vanilla UI Extender rejected invalid, duplicate, excess or late main menu entry");
        return 0;
    }
    if(!mainReady()){
        --mainActions.count;
        host->log("Vanilla UI Extender main menu disabled. Check game version and builder call.");
        return 0;
    }
    if(verboseLogging)host->log("Vanilla UI Extender accepted main menu entry %s",action->id);
    return 1;
}
