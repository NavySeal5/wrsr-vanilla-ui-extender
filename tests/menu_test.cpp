#include "panels/sidebar.h"
#include <cassert>
#include <cstdio>
using namespace menu;
void nativeTests();
void categoryTests();
void sidebarTests();
void choiceTests();
void fullChoiceTests();
void columnTests();
void hideTests();
void rememberTests();
void activeIconTests(){
    Registry r;
    int active=0;
    TsmVanillaUIExtenderItem p{sizeof(p),"plan","terraintools","shared",L"Shared","gui/plan.png",
        10,1,[](void*){},&active};
    assert(r.add(&p)&&!r.activeIconTarget("missing"));
    auto b=r.activeIconTarget(p.id);
    assert(b);
    strcpy_s(b->alternateIcon,"gui/open.png");
    b->isActive=[](void* data){return *static_cast<int*>(data);};
    assert(!r.activeIconTarget(p.id));
    r.beginMenu();
    auto tool=&r.buttons[0].tool;
    int normalTexture{},activeTexture{};
    tool->texture=&normalTexture;
    r.updateIcon(tool);
    assert(tool->texture==&normalTexture&&!strcmp(tool->icon,p.icon));
    active=1;
    r.updateIcon(tool);
    assert(!tool->texture&&!strcmp(tool->icon,"gui/open.png"));
    tool->texture=&activeTexture;
    r.updateIcon(tool);
    assert(tool->texture==&activeTexture);
    active=0;
    r.updateIcon(tool);
    assert(tool->texture==&normalTexture&&!strcmp(tool->icon,p.icon));
    active=1;
    r.updateIcon(tool);
    assert(tool->texture==&activeTexture);
    r.beginMenu();
    assert(!tool->texture&&!strcmp(tool->icon,p.icon));
    r.updateIcon(tool);
    assert(!tool->texture&&!strcmp(tool->icon,"gui/open.png"));
    puts("PASS active icons, texture reuse and map reload");
}
void buildingChoiceTests(){
    Registry r;
    Tool parent{"coal"},house{"control"},other{"foreign"},similar{"similar"};
    Tool* choices[]={&parent,&house,&other,&similar,&house};
    auto start=reinterpret_cast<uintptr_t>(choices);
    Item item{&parent,{start,start+sizeof choices,start+sizeof choices}};
    auto category=lookup("electric");
    assert(category&&!r.addExclusion("electric","control"));
    assert(r.addExclusion("electric","123/control")&&r.addExclusion("electric","123/control"));
    assert(r.exclusions.size()==1);
    auto accessible=[](uintptr_t,size_t){return true;};
    auto read=[&](Tool* t,char (&id)[128]){
        strcpy_s(id,t==&house?"123/control":t==&other?"456/control":"123/control2");
        return true;
    };
    r.seal();
    assert(!r.addExclusion("electric","123/extra"));
    assert(!r.filterChoices(*lookup("terraintools"),item,accessible,accessible,read));
    --item.choices.end;
    assert(r.filterChoices(*category,item,accessible,accessible,read)==-1);
    ++item.choices.end;
    assert(r.filterChoices(*category,item,accessible,accessible,read)==2);
    assert(item.tool==&parent&&choices[0]==&parent&&choices[1]==&other&&choices[2]==&similar);
    assert(item.choices.end==start+3*sizeof(Tool*)&&item.choices.limit==start+sizeof choices);
    assert(!r.filterChoices(*category,item,accessible,accessible,read));
    choices[1]=&house;
    item.choices.end=start+2*sizeof(Tool*);
    assert(r.filterChoices(*category,item,accessible,accessible,read)==1&&item.choices.end==start+sizeof(Tool*));
}
int main(){
    buildingChoiceTests();
    activeIconTests();
    columnTests();
    hideTests();
    rememberTests();
    choiceTests();
    fullChoiceTests();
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
        assert(!r.dispatch(selected,selected,true)&&!selected&&clicks==pass);
        r.finishClick(selected);
        assert(!selected&&clicks==pass+1);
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
    {
        // A panel is open: the list must not move.
        static int pushes;
        pushes=0;
        auto inPlace=[](List* list,Tab* tab){
            assert(list->end+sizeof(Tab)<=list->limit);
            memcpy(reinterpret_cast<void*>(list->end),tab,sizeof(Tab));
            list->end+=sizeof(Tab);
            ++pushes;
        };
        Tab stock[2]{};
        strcpy_s(stock[0].key,"system");stock[0].title=0x44c;
        strcpy_s(stock[1].key,"population");stock[1].title=0x4b0;
        Tab buffer[4]{};
        memcpy(buffer,stock,sizeof stock);
        auto at=reinterpret_cast<uintptr_t>(buffer);
        List list{at,at+sizeof stock,at+sizeof buffer};
        assert(s.append(list,inPlace,true)==2&&s.append(list,inPlace,true)==0&&pushes==2);
        assert(list.begin==at&&list.end==at+sizeof buffer&&!memcmp(buffer,stock,sizeof stock));
        assert(!strcmp(buffer[2].key,"demo_a")&&!strcmp(buffer[3].key,"demo_b"));
        // A reload: the game sets end=begin and adds its tabs again in the same buffer.
        list.end=list.begin;
        for(auto& tab:stock)inPlace(&list,&tab);
        assert(s.append(list,inPlace,true)==2&&list.begin==at&&list.end==at+sizeof buffer);
        assert(!memcmp(buffer,stock,sizeof stock));
        assert(!strcmp(buffer[2].key,"demo_a")&&!strcmp(buffer[3].key,"demo_b"));
        // No room for all the actions: no change.
        Tab full[3]{};
        memcpy(full,stock,sizeof stock);
        Tab copy[3];
        memcpy(copy,full,sizeof full);
        at=reinterpret_cast<uintptr_t>(full);
        list={at,at+sizeof stock,at+sizeof full};
        pushes=0;
        assert(s.append(list,inPlace,true)==-2&&pushes==0);
        assert(list.begin==at&&list.end==at+sizeof stock&&list.limit==at+sizeof full);
        assert(!memcmp(full,copy,sizeof full));
        // No room, but no action is missing.
        at=reinterpret_cast<uintptr_t>(buffer);
        list={at,at+sizeof buffer,at+sizeof buffer};
        assert(s.append(list,inPlace,true)==0&&pushes==0);
    }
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
    auto broken=s.find(sidebarBase);
    broken->click=[](void*){throw 1;};
    down=true;h.current=broken;
    assert(!h.press(true,false,&down,consume)&&!down&&!broken->enabled());
    assert(wcsstr(broken->title,L"Disabled")&&s.enabledCount()==1);
    down=true;h.current=broken;
    assert(!h.press(true,false,&down,consume)&&!down); // No click on the map behind it.
    Tab row[2]{};
    strcpy_s(row[0].key,"system");row[0].title=0x44c;
    auto base=reinterpret_cast<uintptr_t>(row);
    List rebuilt{base,base+sizeof(Tab),base+sizeof row};
    assert(s.append(rebuilt,[](List* list,Tab* tab){
        *reinterpret_cast<Tab*>(list->end)=*tab;
        list->end+=sizeof(Tab);
    },true)==1);
    assert(row[1].title==sidebarBase+1&&!strcmp(row[1].key,"demo_b"));
    down=true;h.current=s.find(row[1].title);
    assert(!h.press(true,false,&down,consume)&&!down&&b==2);
    puts("PASS failed sidebar action has a reason and is absent on rebuild with a fixed list");
    puts("PASS sidebar registration, native entries, relocation, rebuild, fixed list, click consumption and blocked input");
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
    choices[2].id="second";assert(!r.attach("group",choices,3,push)&&r.choices.empty());
    choices[2].id="group";assert(!r.attach("group",choices,3,push));
    choices[2].id="third";assert(r.attach("group",choices,3,push));
    id[0]='X';
    assert(!r.attach("group",choices,3,push));
    parent.id="second";assert(!r.add(&parent));
    parent.id="direct";parent.itemOrder=1;assert(r.add(&parent));
    for(int pass=0;pass<2;++pass){
        r.beginMenu();
        for(auto& button:r.buttons){
            assert(!button.tool.texture);
            button.tool.texture=&r;
        }
        for(auto& child:r.choices){
            assert(!child.tool.texture);
            child.tool.texture=&r;
        }
        assert(!strcmp(r.choices[0].tool.icon,"gui/first.png"));
        Item direct{},group{};
        r.bindButton(direct,r.buttons[0],7,1,bind);
        assert(direct.choices.end-direct.choices.begin==8&&first[0]==direct.tool);
        Tool* selected=direct.tool;
        assert(!r.dispatch(direct.tool,selected,true)&&!selected&&hits[0]==pass);
        r.finishClick(selected);
        assert(!selected&&hits[0]==pass+1);
        r.bindButton(group,r.buttons[1],7,1,bind);
        assert(group.group==7&&group.flags==1&&!strcmp(group.tool->name,"group"));
        assert(group.choices.end-group.choices.begin==24&&!strcmp(relocated[0]->name,"first"));
        selected=group.tool;
        assert(!r.dispatch(group.tool,selected,true)&&!selected&&!r.pending&&hits[0]==pass+1);
        for(int i=0;i<3;++i){
            assert(relocated[i]==&r.choices[i].tool&&relocated[i]!=group.tool);
            selected=direct.tool;
            assert(!r.dispatch(relocated[i],selected,true)&&selected==direct.tool);
            selected=relocated[i];
            assert(!r.dispatch(relocated[i],selected,true)&&!selected&&hits[i+1]==pass);
            r.finishClick(selected);
            assert(!selected&&hits[i+1]==pass+1);
        }
    }
    puts("PASS optional third level, no duplicate parent, ordered choices, direct actions and rebuild");
}
void fullChoiceTests(){
    Registry r;
    auto click=[](void*){};
    static Tool* bound[128];
    auto bind=[](Item* item,Tool* tool,int,int){
        bound[0]=tool;
        auto start=reinterpret_cast<uintptr_t>(bound);
        item->choices={start,start+sizeof(Tool*),start+sizeof bound};
    };
    auto push=[](List* list,Tool* const* option){
        assert(list->end<list->limit);
        *reinterpret_cast<Tool**>(list->end)=*option;
        list->end+=sizeof(Tool*);
    };
    char name[32],ids[128][32];
    TsmVanillaUIExtenderItem parent{sizeof(parent),name,"roads","tools",L"Tools","gui/group.png",0,0,click,nullptr};
    TsmVanillaUIExtenderChoice choices[128];
    constexpr int groups=65;
    for(int i=0;i<groups;++i){
        sprintf_s(name,"group_%d",i);
        parent.itemOrder=groups-1-i;
        assert(r.add(&parent));
        for(int j=0;j<128;++j){
            sprintf_s(ids[j],"choice_%d_%d",i,j);
            choices[j]={ids[j],"gui/choice.png",click,nullptr};
        }
        if(i==groups-1){
            choices[127].id="choice_0_0";
            assert(!r.attach(name,choices,128,push)&&r.choices.size()==(groups-1)*128);
            choices[127].id=ids[127];
        }
        assert(r.attach(name,choices,128,push));
    }
    assert(r.choices.size()==groups*128);
    r.beginMenu();
    for(int i=0;i<groups;++i){
        auto& b=r.buttons[i];
        Item item{};
        r.bindButton(item,b,0,0,bind);
        assert(item.tool==&b.tool&&item.choices.end==item.choices.limit);
        for(int j=0;j<128;++j){
            sprintf_s(name,"choice_%d_%d",groups-1-i,j);
            assert(!strcmp(bound[j]->name,name)&&r.owner(bound[j])==&b);
        }
    }
    puts("PASS 65 buttons with 8320 choices, duplicate IDs, sorted buttons and native choice lists");
}
void columnTests(){
    Registry r;
    auto click=[](void*){};
    auto push=[](List*,Tool* const*){};
    TsmVanillaUIExtenderItem parent{sizeof(parent),"ten","water","s",L"Section","gui/ten.png",0,10,click,nullptr};
    char ids[24][8]{};
    TsmVanillaUIExtenderChoice options[24]{};
    for(int i=0;i<24;++i){
        snprintf(ids[i],sizeof ids[i],"c%d",i);
        options[i]={ids[i],"gui/c.png",click,nullptr};
    }
    assert(r.add(&parent)&&!r.setColumns("ten",5));
    assert(r.attach("ten",options,10,push));
    parent.id="twelve";parent.itemOrder=20;assert(r.add(&parent)&&r.attach("twelve",options+10,12,push));
    assert(!r.setColumns(nullptr,5)&&!r.setColumns("absent",5)&&!r.setColumns("c0",5));
    assert(!r.setColumns("ten",0)&&!r.setColumns("ten",1)&&!r.setColumns("ten",13));
    assert(!r.setColumns("ten",3)&&!r.setColumns("ten",4));
    Tool* ten=&r.buttons[0].tool;
    Tool* choice=&r.choices[0].tool;
    // No call: the game layout stays.
    assert(!r.groupRows(ten,10)&&r.placedChoice(choice,ten,true)==choice);
    assert(r.setColumns("ten",2)&&r.groupRows(ten,10)==5);
    assert(r.setColumns("ten",5)&&r.setColumns("twelve",3));
    r.seal();
    assert(!r.setColumns("ten",2));
    ten=&r.buttons[0].tool;
    Tool* twelve=&r.buttons[1].tool;
    assert(r.groupRows(ten,10)==2&&r.groupRows(twelve,12)==4);
    assert(!r.groupRows(ten,12)&&!r.groupRows(nullptr,10));
    // A choice on the button opens the same group.
    assert(r.groupRows(choice,10)==2&&!r.groupRows(&r.choices[10].tool,10));
    auto draw=[&r](Tool* open,int first,int i,bool up){
        return int(reinterpret_cast<Choice*>(r.placedChoice(&r.choices[first+i].tool,open,up))-r.choices.data())-first;
    };
    constexpr int tenUp[]={5,6,7,8,9,0,1,2,3,4};
    constexpr int twelveUp[]={9,10,11,6,7,8,3,4,5,0,1,2};
    for(int i=0;i<10;++i)assert(draw(ten,0,i,false)==i&&draw(ten,0,i,true)==tenUp[i]);
    for(int i=0;i<12;++i)assert(draw(twelve,10,i,false)==i&&draw(twelve,10,i,true)==twelveUp[i]);
    // The open group is another one: no change.
    assert(r.placedChoice(&r.choices[10].tool,ten,true)==&r.choices[10].tool);
    assert(r.placedChoice(ten,ten,true)==ten&&r.placedChoice(&r.choices[0].tool,nullptr,true)==&r.choices[0].tool);
    Registry large;
    parent.id="large";assert(large.add(&parent));
    TsmVanillaUIExtenderChoice many[26]{};
    char names[26][8]{};
    for(int i=0;i<26;++i){
        snprintf(names[i],sizeof names[i],"m%d",i);
        many[i]={names[i],"gui/m.png",click,nullptr};
    }
    assert(large.attach("large",many,26,push)&&!large.setColumns("large",2)&&!large.setColumns("large",13));
    large.detach("large");
    assert(large.attach("large",many,24,push)&&large.setColumns("large",2));
    large.detach("large");
    assert(large.attach("large",many,24,push)&&!large.groupRows(&large.buttons[0].tool,24));
    puts("PASS choice columns, row count, row order for groups that open up or down");
}
void rememberTests(){
    Registry r;
    static int hits[24];
    static Tool* active;
    static Tool** game;
    // The callback of a mod selects its own tool.
    static Tool modTools[24];
    auto click=[](void* p){
        auto i=static_cast<int*>(p)-hits;
        ++hits[i];
        *game=&modTools[i];
    };
    game=&active;
    static Tool* built[24];
    static int builtCount;
    auto bind=[](Item* item,Tool* tool,int,int){item->tool=tool;builtCount=0;};
    auto push=[](List*,Tool* const* option){built[builtCount++]=*option;};
    TsmVanillaUIExtenderItem parent{sizeof(parent),"one","water","s",L"Section","gui/one.png",0,10,[](void*){},nullptr};
    char ids[24][8]{};
    TsmVanillaUIExtenderChoice options[24]{};
    for(int i=0;i<24;++i){
        snprintf(ids[i],sizeof ids[i],"c%d",i);
        options[i]={ids[i],"gui/c.png",click,hits+i};
    }
    assert(r.add(&parent)&&!r.setRemember("one"));
    assert(r.attach("one",options,10,push));
    parent.id="two";parent.itemOrder=20;assert(r.add(&parent)&&r.attach("two",options+10,6,push));
    parent.id="plain";parent.itemOrder=30;assert(r.add(&parent)&&r.attach("plain",options+16,4,push));
    parent.id="direct";parent.itemOrder=40;assert(r.add(&parent)&&!r.setRemember("direct"));
    assert(!r.setRemember(nullptr)&&!r.setRemember("absent")&&!r.setRemember("c0"));
    assert(r.setRemember("one")&&r.setRemember("one")&&r.setRemember("two"));
    assert(r.setColumns("one",5));
    r.beginMenu();
    assert(!r.setRemember("plain"));
    Item one{},two{},plain{};
    r.bindButton(one,r.buttons[0],0,0,bind);
    r.bindButton(two,r.buttons[1],0,0,bind);
    r.bindButton(plain,r.buttons[2],0,0,bind);
    auto choice=[&r](int i){return &r.choices[i].tool;};
    // The game writes a pressed tool before the draw returns.
    auto press=[&r](Tool* tool,bool inGroup,Item* open){
        static Item* current;
        current=open;
        Tool* before=active;
        active=tool;
        assert(!r.dispatch(tool,active,true,inGroup,before));
        if(inGroup)r.finishClick(active,[](){return current;});
    };
    // One frame of an open group. Returns the drawn tools.
    Tool* drawn[24]{};
    auto frame=[&](Item& open,int first,int n,bool up){
        r.beginGroup(open.tool,float(n));
        for(int i=0;i<n;++i){
            const bool inGroup=r.takeGroupDraw();
            assert(inGroup);
            drawn[i]=r.placedChoice(choice(first+i),open.tool,up);
        }
        assert(!r.takeGroupDraw());
    };
    // The first click on the icon of the button does nothing.
    Tool* face=one.tool;
    press(face,false,nullptr);
    assert(!active&&!r.pending&&one.tool==face);
    // Level 3 click in mirrored rows: the face gets the drawn tool.
    frame(one,0,10,true);
    assert(drawn[1]==choice(6));
    press(drawn[1],true,&one);
    assert(one.tool==choice(6)&&hits[6]==1&&active==&modTools[6]&&!r.pending);
    assert(r.buttons[0].lastActive==&modTools[6]);
    // The group keeps its layout with the choice as the face.
    assert(r.groupRows(one.tool,10)==2);
    frame(one,0,10,true);
    assert(drawn[0]==choice(5)&&drawn[5]==choice(0));
    // The face is a level 2 draw: it is not mirrored and not part of the group.
    assert(!r.takeGroupDraw());
    // A second click while the tool is active only clears.
    press(one.tool,false,nullptr);
    assert(!active&&!r.pending&&hits[6]==1);
    // A click after cancellation runs the choice once at the end of the menu.
    press(one.tool,false,nullptr);
    assert(!active&&r.pending==choice(6)&&hits[6]==1);
    r.finishClick(active);
    assert(!r.pending&&!r.finishClick(active));
    assert(hits[6]==2&&active==&modTools[6]&&one.tool==choice(6));
    // Another parent has its own state.
    press(two.tool,false,nullptr);
    assert(!r.pending&&active==nullptr);
    frame(two,10,6,false);
    press(drawn[2],true,&two);
    assert(two.tool==choice(12)&&one.tool==choice(6)&&hits[12]==1);
    assert(r.buttons[1].lastActive==&modTools[12]&&r.buttons[0].lastActive==&modTools[6]);
    // A click after another tool was selected runs again.
    press(one.tool,false,nullptr);
    assert(r.pending==choice(6));
    r.finishClick(active);
    assert(hits[6]==3&&active==&modTools[6]);
    // The record of another button does not change.
    frame(one,0,10,false);
    press(drawn[2],true,&two);
    assert(two.tool==choice(12)&&one.tool==choice(6)&&hits[2]==1);
    // No click: nothing runs.
    active=one.tool;
    assert(!r.dispatch(one.tool,active,false)&&!active&&!r.pending);
    // Without rememberChoice the behaviour does not change.
    Tool* plainFace=plain.tool;
    r.beginGroup(plain.tool,4);
    assert(!r.takeGroupDraw());
    press(choice(17),true,&plain);
    assert(hits[17]==1&&plain.tool==plainFace&&!r.pending&&!r.buttons[2].lastActive);
    // A wrong number of choices starts no group.
    r.beginGroup(one.tool,6);
    assert(!r.takeGroupDraw());
    // apply() twice does not add a second button when the face is a choice.
    {
        static Item list[32];
        auto at=reinterpret_cast<uintptr_t>(list);
        list[0]=one;
        List entries{at,at+sizeof(Item),at+sizeof list};
        int names[1]={waterTitle},stops[1]={1};
        auto n=reinterpret_cast<uintptr_t>(names);
        auto s=reinterpret_cast<uintptr_t>(stops);
        List titles{n,n+4,n+4},ends{s,s+4,s+4};
        auto noPush=[](List*,Item*){assert(false);};
        auto noInt=[](List*,const int*){assert(false);};
        assert(r.apply(*lookup("water"),entries,titles,ends,noPush,bind,noInt)==0);
        assert(entries.end==at+sizeof(Item)&&stops[0]==1);
    }
    // A new menu build resets the state.
    press(one.tool,false,nullptr);
    active=nullptr;
    press(one.tool,false,nullptr);
    assert(r.pending);
    r.beginGroup(one.tool,10);
    r.beginMenu();
    assert(!r.pending&&!r.groupDraws&&!r.buttons[0].lastActive&&!r.buttons[1].lastActive);
    r.bindButton(one,r.buttons[0],0,0,bind);
    assert(one.tool==face);
    // detach clears the request.
    Registry d;
    parent.id="one";assert(d.add(&parent)&&d.attach("one",options,10,push)&&d.setRemember("one"));
    d.detach("one");
    assert(!d.buttons[0].remember&&d.attach("one",options,10,push)&&!d.buttons[0].remember);
    puts("PASS last used choice on the button, deferred level 2 click, second click and reset");
}
void hideTests(){
    auto empty=[](Item* item){assert(!item->choices.begin);};
    static Tool stock[6]{};
    const char* stockNames[6]={"a","b","c","d","e","f"};
    for(int i=0;i<6;++i)strcpy_s(stock[i].name,stockNames[i]);
    static Item pool[2][16];
    auto push=[](List* v,Item* item){
        auto bytes=v->end-v->begin;
        auto dest=pool[bytes/sizeof(Item)%2];
        memcpy(dest,reinterpret_cast<void*>(v->begin),bytes);
        dest[bytes/sizeof(Item)]=*item;
        auto at=reinterpret_cast<uintptr_t>(dest);
        *v={at,at+bytes+sizeof(Item),at+16*sizeof(Item)};
    };
    auto bind=[](Item* item,Tool* t,int g,int f){item->tool=t;item->group=g;item->flags=f;};
    auto pushInt=[](List* v,const int* n){assert(v->end+4<=v->limit);memcpy(reinterpret_cast<void*>(v->end),n,4);v->end+=4;};
    const Category& water=*lookup("water");
    Item items[6]{};
    int names[4]{},stops[4]{};
    List entries{},titles{},ends{};
    // Sections: a b c | d | e f
    auto build=[&](int n=6){
        for(int i=0;i<6;++i){items[i]={};items[i].tool=stock+i;items[i].flags=i;}
        auto at=reinterpret_cast<uintptr_t>(items);
        entries={at,at+n*sizeof(Item),at+sizeof items};
        names[0]=11;names[1]=22;names[2]=33;
        stops[0]=n<3?n:3;stops[1]=4;stops[2]=6;
        const size_t sections=n<=3?1:3;
        at=reinterpret_cast<uintptr_t>(names);titles={at,at+sections*4,at+sizeof names};
        at=reinterpret_cast<uintptr_t>(stops);ends={at,at+sections*4,at+sizeof stops};
    };
    auto order=[&](const char* wanted){
        auto a=reinterpret_cast<Item*>(entries.begin);
        size_t n=(entries.end-entries.begin)/sizeof(Item);
        if(n!=strlen(wanted))return false;
        for(size_t i=0;i<n;++i)if(a[i].tool->name[0]!=wanted[i]||a[i].flags!=wanted[i]-'a')return false;
        return true;
    };
    auto hide=[&](std::initializer_list<const char*> buttons,int removed,const char* wanted){
        Registry r;
        for(auto name:buttons)assert(r.addHidden("water",name));
        build();
        assert(r.hide(water,entries,titles,ends,empty)==removed&&order(wanted));
        // A second call finds nothing.
        assert(r.hide(water,entries,titles,ends,empty)==0&&order(wanted));
        // The game builds the menu again on each world load.
        build();
        assert(r.hide(water,entries,titles,ends,empty)==removed&&order(wanted));
    };
    hide({"b"},1,"acdef");
    assert(stops[0]==2&&stops[1]==3&&stops[2]==5&&ends.end-ends.begin==12);
    hide({"a"},1,"bcdef");
    assert(stops[0]==2&&stops[1]==3&&stops[2]==5);
    hide({"f"},1,"abcde");
    assert(stops[0]==3&&stops[1]==4&&stops[2]==5);
    hide({"d"},1,"abcef");
    assert(ends.end-ends.begin==8&&titles.end-titles.begin==8);
    assert(names[0]==11&&names[1]==33&&stops[0]==3&&stops[1]==5);
    hide({"e","f"},2,"abcd");
    assert(ends.end-ends.begin==8&&names[1]==22&&stops[1]==4);
    hide({"zz"},0,"abcdef");
    hide({"zz","c"},1,"abdef");
    {
        Registry r;
        assert(r.addHidden("water","a")&&r.addHidden("water","b"));
        build(2);
        assert(r.hide(water,entries,titles,ends,empty)==1&&order("b")&&stops[0]==1);
        build();stops[2]=5;
        assert(r.hide(water,entries,titles,ends,empty)==-1&&order("abcdef"));
    }
    {
        Registry r;
        assert(!r.addHidden("absent","a")&&!r.addHidden("water","")&&!r.addHidden(nullptr,"a")&&
               !r.addHidden("water",nullptr));
        char name[65]{};memset(name,'x',64);
        assert(!r.addHidden("water",name));name[63]=0;assert(r.addHidden("water",name));
        assert(r.addHidden("water",name)&&r.hiddenCount==1);
        for(int i=1;i<32;++i){snprintf(name,sizeof name,"n%d",i);assert(r.addHidden("roads",name));}
        assert(!r.addHidden("water","late")&&r.addHidden("roads","n1")&&r.hiddenCount==32);
        assert(r.hiddenIn(water)==1&&r.hiddenIn(*lookup("roads"))==31);
        r.seal();assert(!r.addHidden("roads","n1"));
    }
    {
        // registerNative positions refer to the original section. Own buttons stay.
        Registry r;
        TsmVanillaUIExtenderItem p{sizeof(p),"own","water",nullptr,nullptr,"gui/demo.png",0,10,[](void*){},nullptr};
        assert(r.add(&p,waterTitle,2));
        assert(r.addHidden("water","a")&&r.addHidden("water","b")&&r.addHidden("water","own"));
        for(int pass=0;pass<2;++pass){
            build();names[0]=waterTitle;
            assert(r.apply(water,entries,titles,ends,push,bind,pushInt)==1);
            assert(r.hide(water,entries,titles,ends,empty)==2);
            auto a=reinterpret_cast<Item*>(entries.begin);
            assert((entries.end-entries.begin)/sizeof(Item)==5&&stops[0]==2&&stops[2]==5);
            assert(!strcmp(a[0].tool->name,"own")&&a[1].tool==stock+2&&a[4].tool==stock+5);
        }
    }
    {
        static Registry r;
        TsmVanillaUIExtenderItem p{sizeof(p),"first","water",nullptr,nullptr,"gui/a.png",0,1,[](void*){},nullptr};
        assert(r.add(&p,waterTitle,0));
        p.id="second";
        assert(r.add(&p,sewageTitle,2)&&r.addHidden("water","a"));
        build();
        assert(!r.apply(water,entries,titles,ends,push,bind,pushInt));
        assert(r.hide(water,entries,titles,ends,empty)==-2&&order("abcdef"));
        for(int title:{22,sewageTitle}){
            build();names[0]=waterTitle;names[1]=title; // Missing section or a gap beyond the end.
            assert(r.apply(water,entries,titles,ends,push,bind,pushInt)==1);
            static int reports;
            reports=0;
            assert(r.hide(water,entries,titles,ends,empty,[](const char* category,const char* id){
                assert(!strcmp(category,"water")&&!strcmp(id,"second"));
                ++reports;
            })==-2&&reports==1);
            assert(reinterpret_cast<Item*>(entries.begin)[1].tool==stock&&stops[2]==7);
        }
        Item full[128]{};
        for(auto& record:full)record.tool=stock;
        auto at=reinterpret_cast<uintptr_t>(full);
        entries={at,at+sizeof full,at+sizeof full};stops[2]=128;
        assert(r.apply(water,entries,titles,ends,push,bind,pushInt)==-1);
        assert(r.hide(water,entries,titles,ends,empty)==-2&&stops[2]==128&&full[0].tool==stock);
        build();names[0]=waterTitle;names[2]=sewageTitle;
        assert(r.apply(water,entries,titles,ends,push,bind,pushInt)==2);
        assert(r.hide(water,entries,titles,ends,empty)==1&&stops[2]==7);
        puts("PASS missing, partial and full categories keep originals until a complete rebuild");
    }
    {
        static Registry r;
        assert(r.addHidden("water","b")&&r.addHidden("water","f"));
        static int released;
        auto destroy=[](Item* item){
            auto choices=reinterpret_cast<Tool**>(item->choices.begin);
            assert(choices&&choices[0]==item->tool);
            delete[] choices;
            item->choices={};
            ++released;
        };
        int allocated=0;
        for(int pass=0;pass<100;++pass){
            build();
            for(auto& item:items){
                auto at=reinterpret_cast<uintptr_t>(new Tool*[1]{item.tool});
                item.choices={at,at+sizeof(Tool*),at+sizeof(Tool*)};
                ++allocated;
            }
            assert(r.hide(water,entries,titles,ends,nullptr)==-1&&order("abcdef"));
            assert(r.hide(water,entries,titles,ends,destroy)==2&&order("acde"));
            assert(allocated-released==4&&!items[4].choices.begin&&!items[5].choices.begin);
            for(int i=0;i<4;++i)destroy(items+i);
            assert(allocated==released);
        }
        puts("PASS game item destruction and choice ownership across 100 rebuilds");
    }
    puts("PASS hidden native buttons, section removal, limits, rebuild and native positions");
}
