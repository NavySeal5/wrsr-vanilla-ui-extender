#pragma once
#include <algorithm>
#include <cwchar>
#include "buildmenu_api.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace menu {
// Menu records for Steam 26953348. Neither the game building registry nor
// save data owns this command. The game owns both levels of menu vectors.
struct alignas(8) Tool {
    char name[64]{};
    unsigned char reserved[0xb5-64]{};
    char icon[0x200]{};
    unsigned char flags[0x1b]{};
};
struct List {uintptr_t begin,end,limit;};
struct Item {
    Tool* tool{};
    List choices{};
    int group{},flags{},extra=-1;
};
static_assert(sizeof(Tool)==0x2d0&&offsetof(Tool,icon)==0xb5);
static_assert(sizeof(Item)==0x30&&offsetof(Item,choices)==8);
using Bind=void(*)(Item*,Tool*,int,int);
using Append=void(*)(List*,Item*);
using Draw=bool(*)(void*,Tool*,Tool**,float,float,float,int,bool,bool);

constexpr int waterTitle=0x10633,sewageTitle=0x10634,titleBase=0x424d0000;
using PushInt=void(*)(List*,const int*);
struct Button {
    Tool tool;
    char section[64]{};
    wchar_t title[128]{};
    int sectionOrder{},itemOrder{};
    void (*click)(void*){};
    void* context{};
};
struct Registry {
    Button buttons[64]{};
    int count{};
    bool sealed{};
    bool add(const TsmBuildMenuItem* p){
        if(sealed||count==64||!p||p->structSize<sizeof(*p)||!p->onClick||
           !p->category||strcmp(p->category,"water")||!p->id||!*p->id||strlen(p->id)>=64||
           !p->section||!*p->section||strlen(p->section)>=64||
           !p->sectionTitle||!*p->sectionTitle||wcslen(p->sectionTitle)>=128||
           !p->icon||!*p->icon||strlen(p->icon)>=512)return false;
        for(int i=0;i<count;++i){
            auto& b=buttons[i];
            if(!strcmp(p->id,b.tool.name))return false;
            if(!strcmp(p->section,b.section)&&
               (wcscmp(p->sectionTitle,b.title)||p->sectionOrder!=b.sectionOrder))return false;
        }
        auto& b=buttons[count++];
        strcpy_s(b.tool.name,p->id);
        strcpy_s(b.tool.icon,p->icon);
        strcpy_s(b.section,p->section);
        wcscpy_s(b.title,p->sectionTitle);
        b.sectionOrder=p->sectionOrder;b.itemOrder=p->itemOrder;
        b.click=p->onClick;b.context=p->userData;
        return true;
    }
    void seal(){
        if(sealed)return;
        // Sort before any tool address is handed to the game.
        std::sort(buttons,buttons+count,[](const Button& a,const Button& b){
            if(a.sectionOrder!=b.sectionOrder)return a.sectionOrder<b.sectionOrder;
            int s=strcmp(a.section,b.section);
            if(s)return s<0;
            if(a.itemOrder!=b.itemOrder)return a.itemOrder<b.itemOrder;
            return strcmp(a.tool.name,b.tool.name)<0;
        });
        sealed=true;
    }
    Button* find(Tool* tool){
        for(int i=0;i<count;++i)if(&buttons[i].tool==tool)return buttons+i;
        return nullptr;
    }
    bool dispatch(Tool* tool,Tool*& selected,bool clicked){
        auto b=find(tool);
        if(!b)return clicked;
        if(selected==tool){
            selected=nullptr;
            if(clicked)b->click(b->context);
        }
        return false;
    }
    bool append(List& items,List& titles,List& ends,Append push,Bind bind,PushInt pushInt){
        seal();
        auto pair=[](List v){return v.begin&&v.begin%4==0&&v.end>v.begin&&
            v.end-v.begin==8&&v.end<=v.limit;};
        if(!count||!pair(titles)||!pair(ends)||!items.begin||items.begin%8||
           items.end<=items.begin||items.end>items.limit||
           (items.end-items.begin)%sizeof(Item)||items.end-items.begin>128*sizeof(Item))return false;
        auto names=reinterpret_cast<int*>(titles.begin);
        auto stops=reinterpret_cast<int*>(ends.begin);
        int n=int((items.end-items.begin)/sizeof(Item));
        if(names[0]!=waterTitle||names[1]!=sewageTitle||stops[0]<=0||
           stops[0]>=n||stops[1]!=n||n+count>128)return false;
        auto entries=reinterpret_cast<Item*>(items.begin);
        for(int i=0;i<n;++i)if(find(entries[i].tool))return false;
        const int group=entries[n-1].group,flags=entries[n-1].flags;
        for(int first=0;first<count;){
            int title=titleBase+first;
            int i=first;
            do {
                Item entry{};
                bind(&entry,&buttons[i].tool,group,flags);
                push(&items,&entry);
                ++n;++i;
            }while(i<count&&!strcmp(buttons[first].section,buttons[i].section));
            pushInt(&titles,&title);
            pushInt(&ends,&n);
            first=i;
        }
        return true;
    }
};
}
