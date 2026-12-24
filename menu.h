#pragma once
#include <algorithm>
#include "categories.h"
#include <cwchar>
#include "vanilla_ui_extender_api.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace menu {
// Menu records for Steam 26953348. Neither the game building registry nor
// save data owns this command. The game owns both levels of menu vectors.
struct alignas(8) Tool {
    char name[64]{};
    unsigned char reserved[0x58-64]{};
    void* texture{};
    unsigned char padding[0xb5-0x60]{};
    char icon[0x200]{};
    unsigned char flags[0x1b]{};
};
struct List {uintptr_t begin,end,limit;};
struct Item {
    Tool* tool{};
    List choices{};
    int group{},flags{},extra=-1;
};
static_assert(sizeof(Tool)==0x2d0&&offsetof(Tool,texture)==0x58&&offsetof(Tool,icon)==0xb5);
static_assert(sizeof(Item)==0x30&&offsetof(Item,choices)==8);
using Bind=void(*)(Item*,Tool*,int,int);
using Append=void(*)(List*,Item*);
using Draw=bool(*)(void*,Tool*,Tool**,float,float,float,int,bool,bool);

constexpr int waterTitle=0x10633,sewageTitle=0x10634,titleBase=0x424d0000;
using PushInt=void(*)(List*,const int*);
using PushChoice=void(*)(List*,Tool* const*);
struct Choice {
    Tool tool;
    void (*click)(void*){};
    void* context{};
};
static_assert(offsetof(Choice,tool)==0);
struct Button {
    int firstChoice{},choiceCount{};
    Tool tool;
    const Category* category{};
    int nativeTitle{},position{};
    char section[64]{};
    wchar_t title[128]{};
    int sectionOrder{},itemOrder{};
    void (*click)(void*){};
    void* context{};
};
constexpr int categoryBase=titleBase+0x100;
struct NewCategory {
    Category category{};
    char key[64]{};
    wchar_t title[128]{};
};
struct NativeCategory {
    char key[64];
    void* texture;
    int title,padding;
    List items,titles,ends;
    int group;
    float color[4];
    int tail;
};
static_assert(sizeof(NativeCategory)==0xb0&&offsetof(NativeCategory,items)==0x50&&
              offsetof(NativeCategory,group)==0x98&&offsetof(NativeCategory,color)==0x9c);
struct Registry {
    NewCategory custom[16]{};
    int customCount{};
    bool addCategoryItem(const TsmVanillaUIExtenderItem* p,const wchar_t* title){
        if(sealed||!p||p->structSize<sizeof(*p)||!p->category||!*p->category||
           strlen(p->category)>=64||!title||!*title||wcslen(title)>=128||lookup(p->category))return false;
        for(auto c=p->category;*c;++c)
            if(!((*c>='a'&&*c<='z')||(*c>='0'&&*c<='9')||*c=='_'))return false;
        for(int i=0;i<customCount;++i){
            auto& current=custom[i];
            if(!strcmp(current.key,p->category))
                return !wcscmp(current.title,title)&&add(p,0,-1,&current.category);
        }
        if(customCount==16)return false;
        auto& next=custom[customCount];
        strcpy_s(next.key,p->category);
        wcscpy_s(next.title,title);
        next.category.key=next.key;
        if(!add(p,0,-1,&next.category))return false;
        ++customCount;
        return true;
    }
    Choice choices[128]{};
    int used{};
    PushChoice pushChoice{};
    bool hasChoice(const char* id) const {
        for(int i=0;i<used;++i)if(!strcmp(choices[i].tool.name,id))return true;
        return false;
    }
    bool attach(const char* id,const TsmVanillaUIExtenderChoice* options,unsigned size,PushChoice push){
        if(sealed||!id||!options||!push||size<2||size>unsigned(128-used))return false;
        Button* parent=nullptr;
        for(int i=0;i<count;++i)if(!strcmp(buttons[i].tool.name,id))parent=&buttons[i];
        if(!parent||parent->choiceCount)return false;
        for(unsigned i=0;i<size;++i){
            auto& o=options[i];
            if(!o.id||!*o.id||strlen(o.id)>=64||!o.icon||!*o.icon||strlen(o.icon)>=128||
               !o.onClick||hasChoice(o.id))return false;
            for(int j=0;j<count;++j)if(!strcmp(buttons[j].tool.name,o.id))return false;
            for(unsigned j=0;j<i;++j)if(!strcmp(options[j].id,o.id))return false;
        }
        pushChoice=push;
        parent->firstChoice=used;
        parent->choiceCount=int(size);
        for(unsigned i=0;i<size;++i){
            auto& dst=choices[used++];
            strcpy_s(dst.tool.name,options[i].id);
            strcpy_s(dst.tool.icon,options[i].icon);
            dst.click=options[i].onClick;
            dst.context=options[i].userData;
        }
        return true;
    }
    // Remove the last attached choices. The direct action stays.
    void detach(const char* id){
        for(int i=0;i<count;++i)
            if(!strcmp(buttons[i].tool.name,id)&&buttons[i].choiceCount){
                used-=buttons[i].choiceCount;
                buttons[i].firstChoice=buttons[i].choiceCount=0;
            }
    }
    Button buttons[64]{};
    int count{};
    bool sealed{};
    bool add(const TsmVanillaUIExtenderItem* p,int native=0,int position=-1,const Category* customTarget=nullptr){
        if(sealed||count==64||!p||p->structSize<sizeof(*p)||!p->onClick||
           !p->category||!p->id||!*p->id||strlen(p->id)>=64||
           !p->icon||!*p->icon||strlen(p->icon)>=128)return false;
        if(hasChoice(p->id))return false;
        auto category=customTarget?customTarget:lookup(p->category);
        if(!category)return false;
        if(native){
            bool valid=false;
            for(int id:category->titles)if(id==native)valid=true;
            if(!valid||position< -1||position>128)return false;
        }else if(!p->section||!*p->section||strlen(p->section)>=64||
                 !p->sectionTitle||!*p->sectionTitle||wcslen(p->sectionTitle)>=128)return false;
        for(int i=0;i<count;++i){
            auto& b=buttons[i];
            if(!strcmp(p->id,b.tool.name))return false;
            if(!native&&!b.nativeTitle&&category==b.category&&!strcmp(p->section,b.section)&&
               (wcscmp(p->sectionTitle,b.title)||p->sectionOrder!=b.sectionOrder))return false;
        }
        auto& b=buttons[count++];
        strcpy_s(b.tool.name,p->id);
        strcpy_s(b.tool.icon,p->icon);
        b.category=category;
        b.nativeTitle=native;
        b.position=position;
        if(!native){
            strcpy_s(b.section,p->section);
            wcscpy_s(b.title,p->sectionTitle);
        }
        b.sectionOrder=p->sectionOrder;b.itemOrder=p->itemOrder;
        b.click=p->onClick;b.context=p->userData;
        return true;
    }
    void beginMenu(){
        seal();
        // The game owns these textures. Draw at RVA 0x3A15A0 loads the
        // icon only when the pointer is null. Tools survive world reloads.
        for(int i=0;i<count;++i)buttons[i].tool.texture=nullptr;
        for(int i=0;i<used;++i)choices[i].tool.texture=nullptr;
    }
    void seal(){
        if(sealed)return;
        // Sort before any tool address is handed to the game.
        std::sort(buttons,buttons+count,[](const Button& a,const Button& b){
            int key=strcmp(a.category->key,b.category->key);
            if(key)return key<0;
            if(a.nativeTitle!=b.nativeTitle)return a.nativeTitle>b.nativeTitle;
            if(a.nativeTitle){
                if(a.position!=b.position)return unsigned(a.position)<unsigned(b.position);
                if(a.itemOrder!=b.itemOrder)return a.itemOrder<b.itemOrder;
                return strcmp(a.tool.name,b.tool.name)<0;
            }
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
        if(!b){
            // A false return prevents the game from replacing the parent
            // icon with the last clicked variant.
            if(!used||!tool)return clicked;
            auto at=reinterpret_cast<uintptr_t>(tool);
            auto first=reinterpret_cast<uintptr_t>(choices);
            if(at<first||at-first>=sizeof(Choice)*used||(at-first)%sizeof(Choice))return clicked;
            auto& c=choices[(at-first)/sizeof(Choice)];
            if(selected==tool){
                selected=nullptr;
                if(clicked)c.click(c.context);
            }
            return false;
        }
        if(selected==tool){
            selected=nullptr;
            if(clicked&&!b->choiceCount)b->click(b->context);
        }
        return false;
    }
    void bindButton(Item& item,Button& b,int group,int flags,Bind bind){
        // Native bind creates a one-element choices vector. For groups,
        // seed it with the first child and keep the parent as the face.
        if(!b.choiceCount){bind(&item,&b.tool,group,flags);return;}
        auto children=choices+b.firstChoice;
        bind(&item,&children[0].tool,group,flags);
        item.tool=&b.tool;
        for(int i=1;i<b.choiceCount;++i){
            Tool* child=&children[i].tool;
            pushChoice(&item.choices,&child);
        }
    }
    // A native push can relocate the whole vector. Move complete records,
    // including the choices allocation, only after the push returns.
    void insertAt(List& items,int index,int modelIndex,Button& button,Append push,Bind bind){
        int n=int((items.end-items.begin)/sizeof(Item));
        auto old=reinterpret_cast<Item*>(items.begin);
        auto& model=old[modelIndex];
        Item entry{};
        bindButton(entry,button,model.group,model.flags,bind);
        push(&items,&entry);
        if(index==n)return;
        auto now=reinterpret_cast<Item*>(items.begin);
        const Item added=now[n];
        memmove(now+index+1,now+index,(n-index)*sizeof(Item));
        now[index]=added;
    }
    int populate(const Category& category,List& items,List& titles,List& ends,
                 Append push,Bind bind,PushInt pushInt,int n=0,int added=0){
        for(int i=0;i<count;){
            auto& first=buttons[i];
            if(first.category!=&category||first.nativeTitle){++i;continue;}
            int title=titleBase+i;
            do {
                if(!n&&!added){
                    // Same neutral binding as the native utility commands.
                    Item entry{};
                    bindButton(entry,buttons[i],0x947,0,bind);
                    push(&items,&entry);
                }else insertAt(items,n+added,n+added-1,buttons[i],push,bind);
                ++i;++added;
            }while(i<count&&buttons[i].category==&category&&!strcmp(first.section,buttons[i].section));
            int end=n+added;
            pushInt(&titles,&title);
            pushInt(&ends,&end);
        }
        return added;
    }
    int apply(const Category& category,List& items,List& titles,List& ends,
              Append push,Bind bind,PushInt pushInt){
        seal();
        auto valid=[](List v,size_t stride){
            return v.begin&&v.begin%(stride==4?4:8)==0&&v.end>v.begin&&v.end<=v.limit&&
                   (v.end-v.begin)%stride==0&&v.end-v.begin<=128*stride;
        };
        if(!valid(items,sizeof(Item))||!valid(titles,4)||!valid(ends,4)||
           titles.end-titles.begin!=ends.end-ends.begin)return -1;
        auto names=reinterpret_cast<const int*>(titles.begin);
        auto stops=reinterpret_cast<int*>(ends.begin);
        int sections=int((ends.end-ends.begin)/4);
        int n=int((items.end-items.begin)/sizeof(Item));
        int requested=0;
        for(int i=0;i<count;++i)if(buttons[i].category==&category)++requested;
        if(!requested)return 0;
        if(stops[sections-1]!=n||n+requested>128)return -1;
        for(int j=0;j<sections;++j){
            if(stops[j]<(j?stops[j-1]:0)||stops[j]>n)return -1;
            for(int k=0;k<j;++k)if(names[j]==names[k])return -1;
        }
        auto entries=reinterpret_cast<Item*>(items.begin);
        for(int i=0;i<n;++i)if(find(entries[i].tool))return 0;
        int added=0;
        for(int j=0;j<sections;++j){
            int start=j?stops[j-1]:0;
            int length=stops[j]-start;
            if(!length)continue;
            int here=0;
            for(int i=0;i<count;++i){
                auto& b=buttons[i];
                if(b.category!=&category||!b.nativeTitle||b.nativeTitle!=names[j]||b.position>length)continue;
                int gap=b.position<0?length:b.position;
                int at=start+gap+here;
                // At the end, inherit flags from the same section.
                insertAt(items,at,at-(gap==length),b,push,bind);
                ++here;++added;
            }
            if(here)for(int k=j;k<sections;++k)stops[k]+=here;
        }
        return populate(category,items,titles,ends,push,bind,pushInt,n,added);
    }
};
using Create=NativeCategory*(*)(NativeCategory*);
using Destroy=void(*)(NativeCategory*);
using PushCategory=void(*)(List*,NativeCategory*);
using Initialize=void(*)(NativeCategory*,const char*,int,int,const float*);
struct Builders {
    Create create;
    Destroy destroy;
    PushCategory pushCategory;
    Initialize initialize;
    Append push;
    Bind bind;
    PushInt pushInt;
};
inline int appendCategories(Registry& r,List& list,const Builders& f){
    r.seal();
    int added=0;
    for(int i=0;i<r.count;++i){
        auto category=r.buttons[i].category;
        if(i&&r.buttons[i-1].category==category)continue;
        int id=0;
        while(id<r.customCount&&category!=&r.custom[id].category)++id;
        if(id==r.customCount)continue;
        auto records=reinterpret_cast<NativeCategory*>(list.begin);
        size_t n=(list.end-list.begin)/sizeof(NativeCategory);
        if(n<2||n>=128||strncmp(records[n-1].key,"editor_civ",64))return -1;
        bool exists=false;
        for(size_t j=0;j<n;++j)if(!strncmp(records[j].key,category->key,64))exists=true;
        if(exists)continue;
        NativeCategory temp{};
        f.create(&temp);
        f.pushCategory(&list,&temp);
        f.destroy(&temp);
        // The game can move the vector. The last slot is editor-only.
        records=reinterpret_cast<NativeCategory*>(list.begin);
        std::swap(records[n-1],records[n]);
        auto& entry=records[n-1];
        auto& previous=records[n-2];
        alignas(16) float color[4];
        memcpy(color,previous.color,sizeof color);
        f.initialize(&entry,category->key,categoryBase+id,previous.group,color);
        added+=r.populate(*category,entry.items,entry.titles,entry.ends,f.push,f.bind,f.pushInt);
    }
    return added;
}
}
