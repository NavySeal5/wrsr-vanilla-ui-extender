#pragma once
#include <algorithm>
#include "categories.h"
#include "callbacks.h"
#include <cwchar>
#include "vanilla_ui_extender_api.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>
#include <vector>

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
using DestroyItem=void(*)(Item*);
using Draw=bool(*)(void*,Tool*,Tool**,float,float,float,int,bool,bool);
using ReadOpen=Item*(*)();

constexpr int waterTitle=0x10633,sewageTitle=0x10634;
constexpr int maxCategoryItems=128;
// Section IDs grow with the sorted button list. Keep the two fixed ranges below them.
constexpr int categoryBase=0x424d0100,sidebarBase=0x424d0200,titleBase=0x424d0300;
using PushInt=void(*)(List*,const int*);
using PushChoice=void(*)(List*,Tool* const*);
struct Choice {
    Tool tool;
    void (*click)(void*){};
    void* context{};
    int parentIndex{};
    int result=VUE_MENU_BUILD_FAILED;
};
static_assert(offsetof(Choice,tool)==0);
// The handle is the registration index plus one. Only the game owns
// the parent button. A hide request uses tool.name for the native target.
struct NativeChoice {
    Tool tool;
    const Category* category{};
    char parent[64]{};
    int position{},status=VUE_CHOICE_PENDING;
    bool hide{},clicking{};
    void (*click)(void*){};
    void* context{};
};
struct Button {
    int firstChoice{},choiceCount{};
    int result=VUE_MENU_BUILD_FAILED;
    Tool tool;
    const Category* category{};
    int nativeTitle{},position{};
    char section[64]{};
    wchar_t title[128]{};
    int sectionOrder{},itemOrder{};
    void (*click)(void*){};
    void* context{};
    int columns{}; // 0 keeps the game layout of the choices.
    bool remember{}; // The face of the button shows the last used choice.
    bool clicking{}; // Keep native buttons if this callback rebuilds the menu.
    Choice* remembered{}; // Extender storage. The native item can move or close.
    const Tool* lastActive{}; // The active tool after the last use of a choice.
    void forgetChoice(){
        remembered=nullptr;
        lastActive=nullptr;
    }
    int (*isActive)(void*){};
    char alternateIcon[128]{};
    void* alternateTexture{};
    bool showingActive{};
    void showActive(bool active){
        if(showingActive==active)return;
        // Keep the Tool address for native selection. Each path owns one cached texture.
        std::swap_ranges(alternateIcon,alternateIcon+sizeof alternateIcon,tool.icon);
        std::swap(tool.texture,alternateTexture);
        showingActive=active;
    }
};
// One native button that the menu build removes.
struct Hidden {
    const Category* category{};
    char button[64]{};
    bool removed{};
    int result=VUE_MENU_BUILD_FAILED;
};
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
    // Both arrays can move during registration. Keep indices until the
    // registry is sealed and the game can use stable tool addresses.
    static constexpr unsigned maxChoicesPerButton=128;
    static constexpr unsigned maxChoiceColumns=12,maxChoiceRows=12;
    std::vector<Button> buttons;
    std::vector<Choice> choices;
    std::vector<NativeChoice> edits;
    // Built on the first result query after registration has closed.
    std::vector<const Tool*> resultIndex;
    bool sealed{};
    PushChoice pushChoice{};
    Button* findButton(const char* id){
        for(auto& b:buttons)if(!strcmp(b.tool.name,id))return &b;
        return nullptr;
    }
    bool hasChoice(const char* id) const {
        for(const auto& choice:choices)if(!strcmp(choice.tool.name,id))return true;
        for(const auto& edit:edits)if(!edit.hide&&!strcmp(edit.tool.name,id))return true;
        return false;
    }
    bool attach(const char* id,const TsmVanillaUIExtenderChoice* options,unsigned size,PushChoice push){
        if(sealed||!id||!options||!push||size<2||size>maxChoicesPerButton)return false;
        auto parent=findButton(id);
        if(!parent||parent->choiceCount||parent->isActive)return false;
        for(unsigned i=0;i<size;++i){
            auto& o=options[i];
            if(!o.id||!*o.id||strlen(o.id)>=64||!o.icon||!*o.icon||strlen(o.icon)>=128||
               !o.onClick||hasChoice(o.id)||findButton(o.id))return false;
            for(unsigned j=0;j<i;++j)if(!strcmp(options[j].id,o.id))return false;
        }
        const auto first=choices.size();
        try {
            choices.resize(first+size);
        }catch(const std::bad_alloc&){
            if(callbacks::log)callbacks::log("Vanilla UI Extender has insufficient memory for choices on %s",id);
            return false;
        }
        for(unsigned i=0;i<size;++i){
            auto& dst=choices[first+i];
            strcpy_s(dst.tool.name,options[i].id);
            strcpy_s(dst.tool.icon,options[i].icon);
            dst.click=options[i].onClick;
            dst.context=options[i].userData;
            dst.parentIndex=int(parent-buttons.data());
        }
        pushChoice=push;
        parent->firstChoice=int(first);
        parent->choiceCount=int(size);
        return true;
    }
    Button* groupTarget(const char* id){
        if(sealed||!id)return nullptr;
        auto b=findButton(id);
        return b&&b->choiceCount?b:nullptr;
    }
    // Remove the last attached choices. The direct action stays.
    void detach(const char* id){
        auto b=groupTarget(id);
        if(!b||b->firstChoice+b->choiceCount!=int(choices.size()))return;
        choices.resize(b->firstChoice);
        b->firstChoice=b->choiceCount=b->columns=0;
        b->remember=false;
        b->forgetChoice();
        cancelDraw();
    }
    // The choices must fill 1..12 complete rows of 2..12 columns.
    Button* columnTarget(const char* id,unsigned columns){
        auto b=groupTarget(id);
        if(!b||columns<2||columns>maxChoiceColumns)return nullptr;
        unsigned n=unsigned(b->choiceCount);
        return !(n%columns)&&n/columns<=maxChoiceRows?b:nullptr;
    }
    bool setColumns(const char* id,unsigned columns){
        auto b=columnTarget(id,columns);
        if(b)b->columns=int(columns);
        return b!=nullptr;
    }
    bool setRemember(const char* id){
        auto b=groupTarget(id);
        if(b)b->remember=true;
        return b!=nullptr;
    }
    // Check native tool addresses without scanning every button on each draw.
    template<class Record>
    static int toolIndex(const Tool* tool,const std::vector<Record>& records){
        if(records.empty())return -1;
        auto at=reinterpret_cast<uintptr_t>(tool);
        auto first=reinterpret_cast<uintptr_t>(&records.front().tool);
        if(at<first||at-first>=sizeof(Record)*records.size()||(at-first)%sizeof(Record))return -1;
        return int((at-first)/sizeof(Record));
    }
    Choice* choiceFor(const Tool* tool){
        int i=toolIndex(tool,choices);
        return i<0?nullptr:&choices[i];
    }
    Button* find(const Tool* tool){
        int i=toolIndex(tool,buttons);
        return i<0?nullptr:&buttons[i];
    }
    Button* owner(const Tool* tool){
        auto c=choiceFor(tool);
        return c?&buttons[c->parentIndex]:find(tool);
    }
    NativeChoice* nativeChoice(const Tool* tool){
        int i=toolIndex(tool,edits);
        return i<0||edits[i].hide?nullptr:&edits[i];
    }
    bool owns(const Tool* tool){return owner(tool)||nativeChoice(tool);}
    // The button with columns that owns the open group, or null.
    const Button* columnGroup(const Tool* open){
        auto b=owner(open);
        return b&&b->columns?b:nullptr;
    }
    // The game gets the number of rows from the square root of the number of choices.
    // Return the wanted number of rows, or 0 to keep the game calculation.
    int groupRows(const Tool* open,float choiceCount){
        auto b=columnGroup(open);
        return b&&float(b->choiceCount)==choiceCount?b->choiceCount/b->columns:0;
    }
    // The first row of a group that opens up is the lowest one. Mirror the rows.
    static int mirroredChoice(int index,int choiceCount,int columns){
        return (choiceCount/columns-1-index/columns)*columns+index%columns;
    }
    // The tool to draw at the position that the game gives to this tool.
    Tool* placedChoice(Tool* tool,const Tool* open,bool opensUp){
        auto b=columnGroup(open);
        if(!b||!opensUp)return tool;
        int i=toolIndex(tool,choices)-b->firstChoice;
        if(i<0||i>=b->choiceCount)return tool;
        return &choices[b->firstChoice+mirroredChoice(i,b->choiceCount,b->columns)].tool;
    }
    int groupDraws{}; // Draws of the open group that the game has still to do.
    // Never save a menu item. Tool selections expire with this menu.
    Tool* pending{};
    Tool* beforeClick{};
    bool repeat{};
    void cancelDraw(){
        pending=nullptr;
        beforeClick=nullptr;
        repeat=false;
        groupDraws=0;
    }
    // The game calls this directly before it draws the choices of the open group.
    void beginGroup(const Tool* open,float choiceCount){
        auto b=owner(open);
        groupDraws=b&&(b->columns||b->remember)&&float(b->choiceCount)==choiceCount?b->choiceCount:0;
    }
    // True if this draw is a choice of the open group (level 3).
    bool takeGroupDraw(){
        if(groupDraws<=0)return false;
        --groupDraws;
        return true;
    }
    uint64_t menuSerial{};
    void (*replacementFailed)(const char*){};
    bool (*replacementIcon)(const char*){};
    bool click(Button& parent,Choice* choice){
        const char* id=choice?choice->tool.name:parent.tool.name;
        auto& fn=choice?choice->click:parent.click;
        void* data=choice?choice->context:parent.context;
        if(!fn)return false;
        const auto serial=menuSerial;
        parent.clicking=true;
        bool ok=callbacks::click(id,fn,data);
        parent.clicking=false;
        if(ok)return true;
        if(serial==menuSerial&&replacementFailed){
            for(int i=0;i<hiddenCount;++i)
                if(hidden[i].category==parent.category&&hidden[i].removed){
                    replacementFailed(id);
                    break;
                }
        }
        return false;
    }
    // Run once after the game finishes the whole menu. Return true only if
    // a repeat click can close the same group that is still on the screen.
    bool finishClick(Tool*& selected,ReadOpen readOpen=nullptr){
        auto tool=pending;
        auto prior=selected?selected:beforeClick;
        bool fromFace=repeat;
        cancelDraw();
        if(!tool)return false;
        if(auto edit=nativeChoice(tool)){
            if(edit->clicking||edit->status!=VUE_CHOICE_APPLIED)return false;
            auto serial=menuSerial;
            edit->clicking=true;
            bool ok=callbacks::click(edit->tool.name,edit->click,edit->context);
            edit->clicking=false;
            if(!ok&&serial==menuSerial)selected=prior;
            return false;
        }
        auto b=owner(tool);
        if(!b||b->clicking)return false;
        const auto serial=menuSerial;
        auto c=choiceFor(tool);
        auto initial=readOpen?readOpen():nullptr;
        auto face=initial?initial->tool:nullptr;
        bool ok=click(*b,c);
        if(serial!=menuSerial)return false;
        // A callback can close the group or switch groups. Use the old
        // address only for comparison. Read the live item before a write.
        auto live=readOpen?readOpen():nullptr;
        bool same=live&&live==initial&&live->tool==face;
        if(!ok){
            if(!live||same)selected=prior;
            if(c&&b->remembered==c){
                b->forgetChoice();
                if(same&&face==tool)live->tool=&b->tool;
            }
            return false;
        }
        if(!c||!b->remember)return false;
        b->remembered=c;
        b->lastActive=selected;
        if(!same||owner(face)!=b)return false;
        live->tool=tool;
        return fromFace;
    }
    // A choice can succeed or fail while the group is closed. Draw the
    // current face and update the native item when it opens again.
    Tool* buttonFace(Tool* tool,ReadOpen readOpen){
        auto b=owner(tool);
        if(!b||!b->remember)return tool;
        auto face=b->remembered?&b->remembered->tool:&b->tool;
        if(tool==face)return tool;
        auto live=readOpen();
        if(live&&live->tool==tool)live->tool=face;
        return face;
    }
    struct BuildingChoice {
        const Category* category;
        char asset[128];
        int result=VUE_MENU_TARGET_MISSING;
    };
    std::vector<BuildingChoice> exclusions;
    bool addExclusion(const char* key,const char* asset){
        const auto category=key?lookup(key):nullptr;
        if(sealed||!category||!asset||strlen(asset)>=128)return false;
        const auto slash=strchr(asset,'/');
        if(!slash||slash==asset||!slash[1]||strchr(slash+1,'/')||
           asset[0]=='0'||asset+strspn(asset,"0123456789")!=slash)return false;
        for(const auto& e:exclusions)
            if(e.category==category&&!strcmp(e.asset,asset))return true;
        BuildingChoice entry{category,{}};
        strcpy_s(entry.asset,asset);
        try {exclusions.push_back(entry);}catch(const std::bad_alloc&){return false;}
        return true;
    }
    bool filters(const Category& category) const {
        for(const auto& e:exclusions)if(e.category==&category)return true;
        return false;
    }
    // A skipped group can still contain a requested asset.
    void filterFailed(const Category& category){
        for(auto& e:exclusions)if(e.category==&category)e.result=VUE_MENU_BUILD_FAILED;
    }
    // 91380 appends borrowed Tool pointers after the native buttons exist.
    // Keep the parent and the allocation. Only the logical end moves.
    template<class Readable,class Writable,class ReadAsset>
    int filterChoices(const Category& category,Item& item,Readable readable,Writable writable,ReadAsset readAsset){
        auto& v=item.choices;
        if(owner(item.tool)||v.begin==v.end)return 0;
        if(!item.tool||!v.begin||v.begin%8||v.end<v.begin||v.end>v.limit||
           (v.end-v.begin)%8||v.end-v.begin>32768*8||!readable(v.begin,v.end-v.begin))return -1;
        auto tools=reinterpret_cast<Tool**>(v.begin);
        const auto count=(v.end-v.begin)/sizeof(Tool*);
        if(std::find(tools,tools+count,item.tool)==tools+count||
           std::find(tools,tools+count,nullptr)!=tools+count)return -1;
        if(count<2)return 0;
        size_t kept=0;
        for(size_t i=0;i<count;++i){
            auto tool=tools[i];
            BuildingChoice* remove=nullptr;
            char id[128]{};
            if(tool&&tool!=item.tool&&readAsset(tool,id)&&memchr(id,0,sizeof id)){
                for(auto& e:exclusions)
                    if(e.category==&category&&!strcmp(e.asset,id)){remove=&e;break;}
            }
            if(remove){
                // Check both destinations at the first match, before any changes.
                if(kept==i&&(!writable(reinterpret_cast<uintptr_t>(&v.end),sizeof v.end)||
                             !writable(v.begin,v.end-v.begin)))return -1;
                if(remove->result!=VUE_MENU_BUILD_FAILED)remove->result=VUE_MENU_HIDDEN;
                continue;
            }
            if(kept!=i)tools[kept]=tool;
            ++kept;
        }
        if(kept==count)return 0;
        v.end=v.begin+kept*sizeof(Tool*);
        return int(count-kept);
    }
    Hidden hidden[32]{};
    int hiddenCount{};
    bool addHidden(const char* category,const char* button){
        if(sealed||!category||!button||!*button||strlen(button)>=64)return false;
        auto target=lookup(category);
        if(!target)return false;
        for(int i=0;i<hiddenCount;++i)
            if(hidden[i].category==target&&!strcmp(hidden[i].button,button))return true;
        if(hiddenCount==32)return false;
        auto& h=hidden[hiddenCount++];
        h.category=target;
        strcpy_s(h.button,button);
        return true;
    }
    // Remove the last entry. For a failed installation.
    void dropHidden(){--hiddenCount;}
    int hiddenIn(const Category& category) const {
        int n=0;
        for(int i=0;i<hiddenCount;++i)if(hidden[i].category==&category)++n;
        return n;
    }
    int buttonsIn(const Category& category) const {
        int n=0;
        for(const auto& b:buttons)if(b.category==&category)++n;
        return n;
    }
    bool add(const TsmVanillaUIExtenderItem* p,int native=0,int position=-1,const Category* customTarget=nullptr){
        if(sealed||!p||p->structSize<sizeof(*p)||!p->onClick||
           !p->category||!p->id||!*p->id||strlen(p->id)>=64||
           !p->icon||!*p->icon||strlen(p->icon)>=128)return false;
        if(hasChoice(p->id))return false;
        auto category=customTarget?customTarget:lookup(p->category);
        if(!category)return false;
        if(native){
            bool valid=false;
            for(int id:category->titles)if(id==native)valid=true;
            if(!valid||position< -1||position>maxCategoryItems)return false;
        }else if(!p->section||!*p->section||strlen(p->section)>=64||
                 !p->sectionTitle||!*p->sectionTitle||wcslen(p->sectionTitle)>=128)return false;
        int registered=0;
        for(const auto& b:buttons){
            if(!strcmp(p->id,b.tool.name))return false;
            if(category!=b.category)continue;
            ++registered;
            if(!native&&!b.nativeTitle&&!strcmp(p->section,b.section)&&
               (wcscmp(p->sectionTitle,b.title)||p->sectionOrder!=b.sectionOrder))return false;
        }
        // The game supplies the original item count later, when it builds the menu.
        if(registered>=maxCategoryItems){
            if(callbacks::log)callbacks::log("Vanilla UI Extender cannot add %s. Category %s is full.",p->id,p->category);
            return false;
        }
        try {
            buttons.emplace_back();
        }catch(const std::bad_alloc&){
            if(callbacks::log)callbacks::log("Vanilla UI Extender has insufficient memory for button %s",p->id);
            return false;
        }
        auto& b=buttons.back();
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
    Button* activeIconTarget(const char* id){
        if(sealed||!id)return nullptr;
        auto b=findButton(id);
        return b&&!b->choiceCount&&!b->isActive?b:nullptr;
    }
    void updateIcon(Tool* tool){
        if(auto b=find(tool);b&&b->isActive)
            b->showActive(callbacks::active(b->tool.name,b->isActive,b->context));
    }
    void beginMenu(){
        seal();
        resetMenu();
    }
    void resetMenu(){
        ++menuSerial;
        for(auto& edit:edits){
            edit.tool.texture=nullptr;
            edit.status=VUE_CHOICE_PENDING;
        }
        // The game owns these textures. Draw at RVA 0x3A15A0 loads the
        // icon only when the pointer is null. Tools survive world reloads.
        for(auto& b:buttons){
            b.result=VUE_MENU_BUILD_FAILED;
            b.showActive(false);
            b.tool.texture=b.alternateTexture=nullptr;
            b.forgetChoice();
        }
        for(auto& choice:choices){
            choice.result=VUE_MENU_BUILD_FAILED;
            choice.tool.texture=nullptr;
        }
        for(int i=0;i<hiddenCount;++i){
            hidden[i].removed=false;
            hidden[i].result=VUE_MENU_BUILD_FAILED;
        }
        for(auto& e:exclusions)e.result=VUE_MENU_TARGET_MISSING;
        cancelDraw();
    }
    void seal(){
        if(sealed)return;
        // Sort before any tool address is handed to the game.
        std::sort(buttons.begin(),buttons.end(),[](const Button& a,const Button& b){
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
        // Choices stay in registration order. Their parents can change position.
        for(size_t i=0;i<buttons.size();++i){
            const auto& b=buttons[i];
            for(int j=0;j<b.choiceCount;++j)choices[b.firstChoice+j].parentIndex=int(i);
        }
        sealed=true;
    }
    // The game can still read more choices with the original loop count.
    // Remove the temporary selection now. Do not call a plugin in that loop.
    bool dispatch(Tool* tool,Tool*& selected,bool clicked,bool inGroup=false,
                  Tool* before=nullptr){
        auto c=choiceFor(tool);
        auto b=c?&buttons[c->parentIndex]:find(tool);
        auto edit=b?nullptr:nativeChoice(tool);
        if(!b&&!edit)return clicked;
        if(selected!=tool)return false;
        selected=nullptr;
        if(!clicked||pending)return false;
        if(edit){
            if(edit->clicking||!edit->click||edit->status!=VUE_CHOICE_APPLIED)return false;
        }else if(b->clicking||(c ? !c->click : b->choiceCount||!b->click))return false;
        // A second press with the same tool active only opens the group.
        bool fromFace=c&&b->remember&&!inGroup;
        if(fromFace&&before&&before==b->lastActive)return false;
        pending=tool;
        // The native draw has already replaced the old selection with this button.
        // Never restore a temporary extender command as a construction tool.
        beforeClick=before&&!owns(before)?before:nullptr;
        repeat=fromFace;
        // Leave the native face unchanged until the callback succeeds.
        return false;
    }
    void bindButton(Item& item,Button& b,int group,int flags,Bind bind){
        // Native bind creates a one-element choices vector. For groups,
        // seed it with the first child and keep the parent as the face.
        if(!b.choiceCount){bind(&item,&b.tool,group,flags);return;}
        auto children=choices.data()+b.firstChoice;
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
        for(size_t i=0;i<buttons.size();){
            auto& first=buttons[i];
            if(first.category!=&category||first.nativeTitle){++i;continue;}
            int title=titleBase+int(i);
            do {
                if(!n&&!added){
                    // Same neutral binding as the native utility commands.
                    Item entry{};
                    bindButton(entry,buttons[i],0x947,0,bind);
                    push(&items,&entry);
                }else insertAt(items,n+added,n+added-1,buttons[i],push,bind);
                ++i;++added;
            }while(i<buttons.size()&&buttons[i].category==&category&&!strcmp(first.section,buttons[i].section));
            int end=n+added;
            pushInt(&titles,&title);
            pushInt(&ends,&end);
        }
        return added;
    }
    static bool validLists(List items,List titles,List ends){
        auto valid=[](List v,size_t stride){
            return v.begin&&v.begin%(stride==4?4:8)==0&&v.end>v.begin&&v.end<=v.limit&&
                   (v.end-v.begin)%stride==0&&v.end-v.begin<=maxCategoryItems*stride;
        };
        return valid(items,sizeof(Item))&&valid(titles,4)&&valid(ends,4)&&
               titles.end-titles.begin==ends.end-ends.begin;
    }
    static bool validSections(const int* names,const int* stops,int sections,int n){
        if(stops[sections-1]!=n)return false;
        for(int j=0;j<sections;++j){
            if(stops[j]<(j?stops[j-1]:0)||stops[j]>n)return false;
            for(int k=0;k<j;++k)if(names[j]==names[k])return false;
        }
        return true;
    }
    // Remove the requested native buttons of one category. Call it after apply, because
    // the positions of registerNative refer to the original sections. Returns the number
    // of removed buttons, -1 for an invalid layout or binding, or -2 for missing buttons.
    int hide(const Category& category,List& items,List& titles,List& ends,DestroyItem destroy,
             void (*missing)(const char*,const char*)=nullptr){
        seal();
        if(!destroy||!validLists(items,titles,ends))return -1;
        auto names=reinterpret_cast<int*>(titles.begin);
        auto stops=reinterpret_cast<int*>(ends.begin);
        int sections=int((ends.end-ends.begin)/4);
        int n=int((items.end-items.begin)/sizeof(Item));
        if(!validSections(names,stops,sections,n))return -1;
        auto entries=reinterpret_cast<Item*>(items.begin);
        // A missing section, gap or slot can leave a replacement out of the live menu.
        // Keep every original in the category until all registrations are present.
        bool complete=true;
        for(const auto& button:buttons){
            if(button.category!=&category)continue;
            int j=0;
            while(j<n&&entries[j].tool!=&button.tool)++j;
            bool usable=!button.clicking&&(button.choiceCount!=0||button.click!=nullptr);
            if(replacementIcon&&!replacementIcon(button.tool.icon))usable=false;
            for(int k=0;usable&&k<button.choiceCount;++k){
                const auto& choice=choices[button.firstChoice+k];
                if(!choice.click||(replacementIcon&&!replacementIcon(choice.tool.icon)))usable=false;
            }
            if(j==n||!usable){
                complete=false;
                if(missing)missing(category.key,button.tool.name);
            }
        }
        if(!complete){
            for(int h=0;h<hiddenCount;++h)
                if(hidden[h].category==&category)hidden[h].result=VUE_MENU_KEPT;
            return -2;
        }
        int removed=0;
        for(int h=0;h<hiddenCount;++h){
            if(hidden[h].category!=&category)continue;
            int i=0;
            while(i<n&&(!entries[i].tool||owner(entries[i].tool)||
                        strncmp(entries[i].tool->name,hidden[h].button,sizeof(Tool::name))))++i;
            // The category keeps at least one button.
            if(i==n||n==1){
                hidden[h].result=i==n?VUE_MENU_TARGET_MISSING:VUE_MENU_KEPT;
                continue;
            }
            destroy(entries+i);
            hidden[h].removed=true;
            hidden[h].result=VUE_MENU_HIDDEN;
            memmove(entries+i,entries+i+1,(n-i-1)*sizeof(Item));
            entries[n-1]={}; // Ownership moved to the preceding slot.
            --n;++removed;
            items.end-=sizeof(Item);
            int section=-1;
            for(int j=0;j<sections;++j)
                if(stops[j]>i){
                    if(section<0)section=j;
                    --stops[j];
                }
            if(stops[section]==(section?stops[section-1]:0)){
                memmove(names+section,names+section+1,(sections-section-1)*4);
                memmove(stops+section,stops+section+1,(sections-section-1)*4);
                --sections;
                titles.end-=4;ends.end-=4;
            }
        }
        return removed;
    }
    int apply(const Category& category,List& items,List& titles,List& ends,
              Append push,Bind bind,PushInt pushInt){
        seal();
        if(!validLists(items,titles,ends))return -1;
        auto names=reinterpret_cast<const int*>(titles.begin);
        auto stops=reinterpret_cast<int*>(ends.begin);
        int sections=int((ends.end-ends.begin)/4);
        int n=int((items.end-items.begin)/sizeof(Item));
        int requested=buttonsIn(category);
        if(!requested)return 0;
        if(!validSections(names,stops,sections,n))return -1;
        auto entries=reinterpret_cast<Item*>(items.begin);
        // On a second pass the game list already includes the plugin buttons.
        for(int i=0;i<n;++i)if(owner(entries[i].tool))return 0;
        if(n+requested>maxCategoryItems){
            for(auto& b:buttons)if(b.category==&category)b.result=VUE_MENU_CATEGORY_FULL;
            return -1;
        }
        for(auto& b:buttons)
            if(b.category==&category&&b.nativeTitle)b.result=VUE_MENU_SECTION_MISSING;
        int added=0;
        for(int j=0;j<sections;++j){
            int start=j?stops[j-1]:0;
            int length=stops[j]-start;
            if(!length)continue;
            int here=0;
            for(auto& b:buttons){
                if(b.category!=&category||!b.nativeTitle||b.nativeTitle!=names[j])continue;
                if(b.position>length){b.result=VUE_MENU_POSITION_INVALID;continue;}
                // Confirm insertion only after all mods and filters have run.
                b.result=VUE_MENU_BUILD_FAILED;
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
    for(size_t i=0;i<r.buttons.size();++i){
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
