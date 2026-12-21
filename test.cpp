#include "menu.h"
#include <cassert>
#include <cstdio>
using namespace menu;
void nativeTests();
int main(){
    nativeTests();
    Registry r;
    int clicks=0;
    TsmBuildMenuItem p{sizeof(p),"b","water","shared",L"Shared","gui/b.png",10,2,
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
    TsmBuildMenuItem p{sizeof(p),"first","water",nullptr,nullptr,"gui/demo.png",0,10,[](void*){},nullptr};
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
