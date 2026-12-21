#include "menu.h"
#include <cassert>
#include <cstdio>
using namespace menu;
int main(){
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
        assert(!r.append(entries,titles,ends,push,bind,pushInt));
        stops[1]=2;
        assert(r.append(entries,titles,ends,push,bind,pushInt));
        assert(!r.append(entries,titles,ends,push,bind,pushInt));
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
