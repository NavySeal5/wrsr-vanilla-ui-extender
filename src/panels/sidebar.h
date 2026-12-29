#pragma once
#include "construction/menu.h"

namespace menu {
constexpr int sidebarBase=titleBase+0x200;
struct Tab {
    unsigned char flags;
    char key[64];
    int title;
    List children;
    void* texture;
};
static_assert(sizeof(Tab)==0x68&&offsetof(Tab,key)==1&&offsetof(Tab,title)==0x44&&
              offsetof(Tab,children)==0x48&&offsetof(Tab,texture)==0x60);
using PushTab=void(*)(List*,Tab*);
struct Action {
    char key[64]{};
    wchar_t title[64]{};
    int order{};
    void (*click)(void*){};
    void* context{};
    decltype(TsmPlaceTab::draw) draw{};
    int mainPosition=VUE_MAIN_END;
    bool enabled()const{return click||draw;}
};
struct Sidebar {
    Action actions[16]{};
    int count{};
    bool sealed{};
    bool add(const TsmSidebarAction* p,decltype(Action::draw) draw=nullptr){
        if(!p||p->structSize<sizeof(*p)||sealed||count==16||(!p->onClick&&!draw)||
           !p->id||!*p->id||strlen(p->id)>=64||!p->title||!*p->title||
           wcslen(p->title)>=64)return false;
        for(auto c=p->id;*c;++c)
            if(!((*c>='a'&&*c<='z')||(*c>='0'&&*c<='9')||*c=='_'))return false;
        for(int i=0;i<count;++i)if(!strcmp(actions[i].key,p->id))return false;
        auto& a=actions[count++];
        strcpy_s(a.key,p->id);
        wcscpy_s(a.title,p->title);
        a.order=p->order;a.click=p->onClick;a.draw=draw;a.context=p->userData;
        return true;
    }
    Action* find(int title){
        return sealed&&title>=sidebarBase&&title<sidebarBase+count?actions+(title-sidebarBase):nullptr;
    }
    int enabledCount()const{
        int n=0;
        for(int i=0;i<count;++i)if(actions[i].enabled())++n;
        return n;
    }
    void sortAndSeal(){
        if(!sealed){
            std::sort(actions,actions+count,[](const Action& a,const Action& b){
                return a.order!=b.order?a.order<b.order:strcmp(a.key,b.key)<0;
            });
            sealed=true;
        }
    }
    // fixed: the list must not move. Then add all the missing actions in the capacity, or none (-2).
    int append(List& list,PushTab push,bool fixed=false){
        sortAndSeal();
        if(!list.begin||list.begin%alignof(Tab)||list.end<=list.begin||list.end>list.limit||
           (list.end-list.begin)%sizeof(Tab)||list.end-list.begin>128*sizeof(Tab))return -1;
        int n=int((list.end-list.begin)/sizeof(Tab));
        auto tabs=reinterpret_cast<Tab*>(list.begin);
        if(n+enabledCount()>128||strncmp(tabs[0].key,"system",64)||tabs[0].title!=0x44c)return -1;
        auto exists=[&](int i){
            auto native=reinterpret_cast<Tab*>(list.begin);
            for(int j=0;j<n;++j)
                if(!strncmp(native[j].key,actions[i].key,64)||native[j].title==sidebarBase+i)return true;
            return false;
        };
        if(fixed){
            size_t missing=0;
            for(int i=0;i<count;++i)if(actions[i].enabled()&&!exists(i))++missing;
            if(list.limit-list.end<missing*sizeof(Tab))return -2;
        }
        int added=0;
        for(int i=0;i<count;++i){
            if(!actions[i].enabled()||exists(i))continue;
            Tab t{};
            strcpy_s(t.key,actions[i].key);
            t.title=sidebarBase+i;
            push(&list,&t);
            ++added;
        }
        return added;
    }
};
// A hover lookup and its press query occur together in the main tab loop.
struct Hover {
    Action* current{};
    bool press(bool pressed,bool blocked,void* input,bool (*consume)(void*)){
        auto action=current;
        current=nullptr;
        if(!pressed||!action||blocked)return pressed;
        // The native row still exists until the next rebuild. Block click-through
        // to the map and give the player a reason in both native title lookups.
        if(consume(input)&&action->click&&!callbacks::click(action->key,action->click,action->context))
            wcscpy_s(action->title,L"Disabled. The mod action failed. Check tesmioloader.log.");
        return false;
    }
};
}
