#include "sidebar.h"
#include <cassert>
#include <cstdio>
using namespace menu;
void nativeTests();
void categoryTests();
void sidebarTests();
void choiceTests();
int main(){
    choiceTests();
    sidebarTests();
    nativeTests();
    categoryTests();
    Registry r;
    int clicks=0;
    TsmVanillaUIExtenderItem p{sizeof(p),"b","water","shared",L"Shared","gui/b.png",10,2,
        [](void* ctx){++*static_cast<int*>(ctx);},&clicks};
    assert(r.add(&p)&&!r.add(&p));
    p.id="a";p.itemOrder=1;p.sectionTitle=L"Wrong";
    assert(!r.add(&p));
    p.sectionTitle=L"Shared";assert(r.add(&p));
    p.id="c";p.section="other";p.sectionTitle=L"Other";p.sectionOrder=1;
    assert(r.add(&p));
    static Item moved[5]{};
    auto push=[](List* v,Item* item){
        auto bytes=v->end-v->begin;
        auto at=reinterpret_cast<uintptr_t>(moved);
        if(at!=v->begin)memcpy(moved,reinterpret_cast<void*>(v->begin),bytes);
        moved[bytes/sizeof(Item)]=*item;
        *v={at,at+bytes+sizeof(Item),at+sizeof moved};
    };
    auto bind=[](Item* item,Tool* t,int g,int f){item->tool=t;item->group=g;item->flags=f;};
    auto pushInt=[](List* v,const int* n){assert(v->end+4<=v->limit);memcpy(reinterpret_cast<void*>(v->end),n,4);v->end+=4;};
    Tool stock;
    for(int pass=0;pass<2;++pass){
        Item original[2]{};
        original[1].group=7;original[1].tool=&stock;
        auto base=reinterpret_cast<uintptr_t>(original);
        List entries{base,base+sizeof original,base+sizeof original};
        int names[4]={waterTitle,sewageTitle},stops[4]={1,1};
        auto list=[](int* a){auto x=reinterpret_cast<uintptr_t>(a);return List{x,x+8,x+16};};
        auto titles=list(names),ends=list(stops);
        assert(r.apply(*lookup("water"),entries,titles,ends,push,bind,pushInt)<=0);
        stops[1]=2;
        assert(r.apply(*lookup("water"),entries,titles,ends,push,bind,pushInt)==3);
        assert(r.apply(*lookup("water"),entries,titles,ends,push,bind,pushInt)<=0);
        assert(stops[2]==3&&stops[3]==5&&names[2]==titleBase&&names[3]==titleBase+1);
        assert(moved[1].tool==&stock&&moved[4].group==7);
        assert(!strcmp(moved[2].tool->name,"c")&&!strcmp(moved[3].tool->name,"a"));
        Tool* selected=&stock;
        assert(r.dispatch(&stock,selected,true)&&selected==&stock);
        assert(!r.dispatch(moved[3].tool,selected,true)&&selected==&stock);
        selected=moved[3].tool;
        assert(!r.dispatch(selected,selected,true)&&!selected&&clicks==pass+1);
    }
    p.id="late";assert(!r.add(&p));
    puts("PASS shared sections, ordering, relocation, rebuild, rejection and click isolation");
}

void nativeTests(){
    Registry r;
    Tool stock[4]{};
    auto bind=[](Item* item,Tool* t,int g,int f){item->tool=t;item->group=g;item->flags=f;};
    auto pushInt=[](List* v,const int* n){assert(v->end+4<=v->limit);memcpy(reinterpret_cast<void*>(v->end),n,4);v->end+=4;};
    static Item pool[2][16];
    auto push=[](List* v,Item* item){
        auto bytes=v->end-v->begin;
        auto dest=pool[bytes/sizeof(Item)%2];
        memcpy(dest,reinterpret_cast<void*>(v->begin),bytes);
        dest[bytes/sizeof(Item)]=*item;
        auto at=reinterpret_cast<uintptr_t>(dest);
        *v={at,at+bytes+sizeof(Item),at+16*sizeof(Item)};
    };
    TsmVanillaUIExtenderItem p{sizeof(p),"first","water",nullptr,nullptr,"gui/demo.png",0,10,[](void*){},nullptr};
    assert(!r.add(&p,0x105eb,0)&&!r.add(&p,waterTitle,-2));
    assert(r.add(&p,waterTitle,0));
    p.id="mid";assert(r.add(&p,waterTitle,1));
    p.id="last";assert(r.add(&p,waterTitle,-1));
    p.id="second";assert(r.add(&p,sewageTitle,0));
    p.id="absent";assert(r.add(&p,sewageTitle,8));
    p.id="custom";p.section="extra";p.sectionTitle=L"Extra";assert(r.add(&p));
    p.category="roads";p.id="different";p.sectionTitle=L"Road tools";assert(r.add(&p));
    auto list=[](auto& data,int n){
        auto at=reinterpret_cast<uintptr_t>(data);
        return List{at,at+n*sizeof(data[0]),at+sizeof(data)};
    };
    Item initial[4]{};
    for(int i=0;i<4;++i){
        initial[i].tool=stock+i;initial[i].group=i<2?7:9;
        initial[i].choices.begin=100+i;
    }
    int names[3]={waterTitle,sewageTitle},stops[3]={2,4};
    auto entries=list(initial,4),titles=list(names,2),ends=list(stops,2);
    assert(r.apply(*lookup("water"),entries,titles,ends,push,bind,pushInt)==5);
    assert(stops[0]==5&&stops[1]==8&&stops[2]==9&&names[0]==waterTitle&&names[1]==sewageTitle);
    auto a=reinterpret_cast<Item*>(entries.begin);
    assert(!strcmp(a[0].tool->name,"first")&&!strcmp(a[2].tool->name,"mid"));
    assert(!strcmp(a[4].tool->name,"last")&&a[4].group==7);
    assert(!strcmp(a[5].tool->name,"second")&&a[5].group==9&&!strcmp(a[8].tool->name,"custom"));
    int indices[]={1,3,6,7};
    for(int i=0;i<4;++i)assert(a[indices[i]].tool==stock+i&&a[indices[i]].choices.begin==uintptr_t(100+i));
    for(auto& c:catalog)for(int title:c.titles)if(title){
        r={};p.category=c.key;
        assert(r.add(&p,title,-1));
        names[0]=title;stops[0]=4;
        entries=list(initial,4);titles=list(names,1);ends=list(stops,1);
        assert(r.apply(c,entries,titles,ends,push,bind,pushInt)==1&&stops[0]==5);
    }
    puts("PASS native positions, boundaries, choices, relocation, category isolation and full catalog");
}
void categoryTests(){
    Registry r;
    TsmVanillaUIExtenderItem item{sizeof(item),"a","zz_demo","two",L"Second","gui/a.png",20,0,[](void*){},nullptr};
    assert(r.addCategoryItem(&item,L"Test"));
    assert(!r.addCategoryItem(&item,L"Test"));
    item.id="b";
    assert(!r.addCategoryItem(&item,L"Other"));
    item.category="roads";assert(!r.addCategoryItem(&item,L"Test"));
    item.category="../test";assert(!r.addCategoryItem(&item,L"Test"));
    item.category="zz_demo";item.section="one";item.sectionTitle=L"First";item.sectionOrder=10;
    assert(r.addCategoryItem(&item,L"Test"));
    item.category="aa_demo";item.id="c";
    assert(r.addCategoryItem(&item,L"Another")&&r.customCount==2);
    static NativeCategory moved[2][4];
    static Item entries[2][4];
    static int names[2][4],ends[2][4],next;
    Builders f{
        [](NativeCategory* p){return p;},[](NativeCategory*){},
        [](List* v,NativeCategory* p){
            size_t bytes=v->end-v->begin;
            auto dest=moved[bytes/sizeof(NativeCategory)-2];
            memcpy(dest,reinterpret_cast<void*>(v->begin),bytes);
            dest[bytes/sizeof(NativeCategory)]=*p;
            auto at=reinterpret_cast<uintptr_t>(dest);
            *v={at,at+bytes+sizeof(NativeCategory),at+sizeof moved[0]};
        },
        [](NativeCategory* p,const char* key,int title,int group,const float* color){
            auto list=[](auto& data){auto at=reinterpret_cast<uintptr_t>(data);return List{at,at,at+sizeof(data)};};
            strcpy_s(p->key,key);p->title=title;p->group=group;p->color[0]=color[0];
            p->items=list(entries[next]);p->titles=list(names[next]);p->ends=list(ends[next]);++next;
        },
        [](List* v,Item* p){memcpy(reinterpret_cast<void*>(v->end),p,sizeof(Item));v->end+=sizeof(Item);},
        [](Item* p,Tool* t,int g,int flags){p->tool=t;p->group=g;p->flags=flags;},
        [](List* v,const int* n){memcpy(reinterpret_cast<void*>(v->end),n,4);v->end+=4;}
    };
    for(int pass=0;pass<2;++pass){
        next=0;
        NativeCategory original[2]{};
        strcpy_s(original[0].key,"terraintools");original[0].group=5;original[0].color[0]=0.5f;
        original[1].items.begin=1234;
        auto at=reinterpret_cast<uintptr_t>(original);
        List list{at,at+sizeof original,at+sizeof original};
        assert(appendCategories(r,list,f)==-1&&next==0);
        strcpy_s(original[1].key,"editor_civ");
        assert(appendCategories(r,list,f)==3&&next==2);
        auto records=reinterpret_cast<NativeCategory*>(list.begin);
        assert(!strcmp(records[1].key,"aa_demo")&&records[1].title==categoryBase+1);
        assert(!strcmp(records[2].key,"zz_demo")&&records[2].title==categoryBase);
        assert(!strcmp(records[3].key,"editor_civ")&&records[3].items.begin==1234);
        assert(records[2].group==5&&records[2].color[0]==0.5f);
        assert(ends[1][0]==1&&ends[1][1]==2&&!strcmp(entries[1][0].tool->name,"b"));
        assert(!strcmp(entries[1][1].tool->name,"a")&&names[1][0]==titleBase+1);
        assert(appendCategories(r,list,f)==0&&next==2);
    }
    puts("PASS new categories, duplicate and conflict checks, relocation, editor slot and rebuild");
}
void sidebarTests(){
    Sidebar s;
    int a=0,b=0;
    TsmSidebarAction request{sizeof(request),"demo_b",L"Action B",20,[](void* p){++*static_cast<int*>(p);},&b};
    assert(s.add(&request)&&!s.add(&request));
    request.id="../bad";assert(!s.add(&request));
    request.id="demo_a";request.order=10;request.userData=&a;
    wchar_t title[]=L"Action A";request.title=title;
    assert(s.add(&request));title[0]=L'X';
    static Tab moved[2][4];
    auto push=[](List* list,Tab* tab){
        auto bytes=list->end-list->begin;
        auto dest=moved[bytes/sizeof(Tab)-2];
        memcpy(dest,reinterpret_cast<void*>(list->begin),bytes);
        dest[bytes/sizeof(Tab)]=*tab;
        auto at=reinterpret_cast<uintptr_t>(dest);
        *list={at,at+bytes+sizeof(Tab),at+sizeof moved[0]};
    };
    for(int pass=0;pass<2;++pass){
        Tab stock[2]{};
        auto at=reinterpret_cast<uintptr_t>(stock);
        List list{at,at+sizeof stock,at+sizeof stock};
        assert(s.append(list,push)==-1);
        strcpy_s(stock[0].key,"system");stock[0].title=0x44c;
        stock[0].children.begin=123;
        strcpy_s(stock[1].key,"population");stock[1].title=0x4b0;
        assert(s.append(list,push)==2&&s.append(list,push)==0);
        auto tabs=reinterpret_cast<Tab*>(list.begin);
        assert(!memcmp(tabs,stock,sizeof stock)&&!s.find(tabs[0].title));
        assert(!strcmp(tabs[2].key,"demo_a")&&!strcmp(tabs[3].key,"demo_b"));
        assert(!wcscmp(s.find(tabs[2].title)->title,L"Action A"));
        assert(!tabs[2].children.begin&&!tabs[2].texture);
    }
    request.id="late";assert(!s.add(&request));
    auto consume=[](void* input){
        bool& down=*static_cast<bool*>(input);
        bool result=down;down=false;return result;
    };
    Hover h{};
    bool down=true;
    assert(h.press(true,false,&down,consume)&&down);
    h.current=s.find(sidebarBase);
    assert(!h.press(false,false,&down,consume)&&!h.current&&down);
    h.current=s.find(sidebarBase);
    assert(h.press(true,true,&down,consume)&&down&&!h.current);
    h.current=s.find(sidebarBase);
    assert(!h.press(true,false,&down,consume)&&!down&&a==1&&b==0);
    h.current=s.find(sidebarBase+1);
    assert(!h.press(true,false,&down,consume)&&b==0);
    down=true;h.current=s.find(sidebarBase+1);
    assert(!h.press(true,false,&down,consume)&&b==1&&a==1);
    puts("PASS sidebar registration, native entries, relocation, rebuild, click consumption and blocked input");
}
void choiceTests(){
    Registry r;
    int hits[4]{};
    auto click=[](void* p){++*static_cast<int*>(p);};
    TsmVanillaUIExtenderItem parent{sizeof(parent),"group","water","s",L"Section","gui/group.png",0,10,click,hits};
    static Tool* first[1];
    static Tool* relocated[3];
    auto bind=[](Item* item,Tool* tool,int group,int flags){
        first[0]=tool;auto at=reinterpret_cast<uintptr_t>(first);
        item->choices={at,at+8,at+8};item->group=group;item->flags=flags;item->tool=tool;
    };
    auto push=[](List* list,Tool* const* option){
        auto bytes=list->end-list->begin;
        auto at=reinterpret_cast<uintptr_t>(relocated);
        if(list->begin!=at)memcpy(relocated,reinterpret_cast<void*>(list->begin),bytes);
        relocated[bytes/8]=*option;
        *list={at,at+bytes+8,at+sizeof relocated};
    };
    char id[]="first";
    TsmVanillaUIExtenderChoice choices[]={{id,"gui/first.png",click,hits+1},
        {"second","gui/second.png",click,hits+2},{"third","gui/third.png",click,hits+3}};
    assert(!r.attach("group",choices,3,push));
    assert(r.add(&parent));
    assert(!r.attach("group",choices,1,push)&&!r.attach("group",choices,129,push));
    choices[2].id="second";assert(!r.attach("group",choices,3,push)&&!r.used);
    choices[2].id="group";assert(!r.attach("group",choices,3,push));
    choices[2].id="third";assert(r.attach("group",choices,3,push));
    id[0]='X';
    assert(!r.attach("group",choices,3,push));
    parent.id="second";assert(!r.add(&parent));
    parent.id="direct";parent.itemOrder=1;assert(r.add(&parent));
    for(int pass=0;pass<2;++pass){
        r.beginMenu();
        for(int i=0;i<r.count;++i){
            assert(!r.buttons[i].tool.texture);
            r.buttons[i].tool.texture=&r;
        }
        for(int i=0;i<r.used;++i){
            assert(!r.choices[i].tool.texture);
            r.choices[i].tool.texture=&r;
        }
        assert(!strcmp(r.choices[0].tool.icon,"gui/first.png"));
        Item direct{},group{};
        r.bindButton(direct,r.buttons[0],7,1,bind);
        assert(direct.choices.end-direct.choices.begin==8&&first[0]==direct.tool);
        Tool* selected=direct.tool;
        assert(!r.dispatch(direct.tool,selected,true)&&!selected&&hits[0]==pass+1);
        r.bindButton(group,r.buttons[1],7,1,bind);
        assert(group.group==7&&group.flags==1&&!strcmp(group.tool->name,"group"));
        assert(group.choices.end-group.choices.begin==24&&!strcmp(relocated[0]->name,"first"));
        selected=group.tool;
        assert(!r.dispatch(group.tool,selected,true)&&!selected&&hits[0]==pass+1);
        for(int i=0;i<3;++i){
            assert(relocated[i]==&r.choices[i].tool&&relocated[i]!=group.tool);
            selected=direct.tool;
            assert(!r.dispatch(relocated[i],selected,true)&&selected==direct.tool);
            selected=relocated[i];
            assert(!r.dispatch(relocated[i],selected,true)&&!selected&&hits[i+1]==pass+1);
        }
    }
    puts("PASS optional third level, no duplicate parent, ordered choices, direct actions and rebuild");
}
