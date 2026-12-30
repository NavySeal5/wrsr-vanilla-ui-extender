// Failures that cross a menu build, a deferred draw, or a texture reload.
#include <cassert>
#include <cstdlib>
#include <new>
#include "plugin.cpp"

// Count temporary C++ objects in this single-threaded test executable only.
static long allocations;
static bool failNextAllocation;
void* operator new(size_t size){
    if(failNextAllocation){failNextAllocation=false;throw std::bad_alloc();}
    if(void* p=std::malloc(size?size:1)){++allocations;return p;}
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {
    if(p){--allocations;std::free(p);}
}
void operator delete(void* p,size_t) noexcept {::operator delete(p);}

namespace {
unsigned char game[0xae9000];
int notices,goodCalls;
void fail(void*){throw 1;}
void good(void*){++goodCalls;}
void bindItem(Item* item,Tool* tool,int,int){item->tool=tool;}
void append(List* list,Item* item){
    assert(list->end+sizeof(Item)<=list->limit);
    *reinterpret_cast<Item*>(list->end)=*item;
    list->end+=sizeof(Item);
}
void pushInt(List* list,const int* n){
    assert(list->end+sizeof(int)<=list->limit);
    *reinterpret_cast<int*>(list->end)=*n;
    list->end+=sizeof(int);
}
template<class T> List listOf(T* p,int n,int capacity){
    auto start=reinterpret_cast<uintptr_t>(p);
    return {start,start+n*sizeof(T),start+capacity*sizeof(T)};
}
void testReplacement(bool group,bool icon){
    Registry r;
    r.replacementFailed=[](const char*){++notices;};
    notices=0;
    TsmVanillaUIExtenderItem p{sizeof(p),"pipe","heatpipes",nullptr,nullptr,"gui/a.png",0,1,icon?good:fail,nullptr};
    assert(r.add(&p,0x105f0,0)&&r.addHidden("heatpipes","heating_pipe_small"));
    if(group){
        TsmVanillaUIExtenderChoice choices[]={{"broken","gui/b.png",fail,nullptr},{"other","gui/c.png",good,nullptr}};
        assert(r.attach(p.id,choices,2,[](List*,Tool* const*){}));
    }
    if(icon)r.buttons[0].isActive=[](void*)->int{throw 1;};
    Tool native{};
    strcpy_s(native.name,"heating_pipe_small");
    const auto& cat=*lookup("heatpipes");
    for(int pass=0;pass<3;++pass){
        r.beginMenu();
        Item entries[2]{};
        entries[0].tool=&native;
        int name=0x105f0,stop=1;
        auto items=listOf(entries,1,2),titles=listOf(&name,1,1),ends=listOf(&stop,1,1);
        assert(r.apply(cat,items,titles,ends,append,bindItem,[](List*,const int*){assert(false);})==1);
        int removed=r.hide(cat,items,titles,ends,[](Item*){});
        assert(entries[0].tool==&r.buttons[0].tool);
        if(!pass||icon)assert(removed==1&&stop==1);
        else assert(removed==-2&&stop==2&&entries[1].tool==&native);
        if(icon){
            r.updateIcon(entries[0].tool);
            assert(!r.buttons[0].isActive&&r.buttons[0].click);
        }else{
            auto tool=group?&r.choices[0].tool:entries[0].tool;
            Tool* selected=tool;
            r.dispatch(tool,selected,true,group);
            r.finishClick(selected);
            assert(!selected);
            if(group)assert(r.choices[1].click);
        }
    }
    assert(notices==int(!icon));
}
void testWarning(){
    static int dialogs;
    problems::dialog=[](const wchar_t* text,const wchar_t*){
        assert(wcsstr(text,L"pipe")&&wcsstr(text,L"Reload the republic"));
        ++dialogs;
    };
    problems::hookReady=[](){return true;};
    for(int expected:{0,-1,-2,1}){
        Registry r;
        r.replacementFailed=registry.replacementFailed;
        TsmVanillaUIExtenderItem p{sizeof p,"pipe","heatpipes",nullptr,nullptr,"gui/a.png",0,1,fail,nullptr};
        assert(r.add(&p,0x105f0,0)&&r.addHidden("heatpipes","requested"));
        if(expected==-2){p.id="missing";assert(r.add(&p,0x105f0,0));}
        r.beginMenu();
        Tool native{};
        strcpy_s(native.name,expected?"requested":"different");
        Item entries[2]{};
        entries[0].tool=&native;
        entries[1].tool=&r.buttons.back().tool;
        int title=0x105f0,end=2;
        auto items=listOf(entries,2,2),titles=listOf(&title,1,1),ends=listOf(&end,1,1);
        auto destroy=+[](Item*){};
        assert(r.hide(*lookup("heatpipes"),items,titles,ends,expected==-1?nullptr:destroy)==expected);
        auto& button=r.buttons.back();
        Tool* selected=&button.tool;
        r.dispatch(selected,selected,true);
        r.finishClick(selected);
        assert(!button.click&&!selected);
        assert(dialogs==int(expected==1)&&!problems::pending());
        r.beginMenu();
        // A new build has the same request, but has not removed any button.
        button.click=fail;
        selected=&button.tool;
        r.dispatch(selected,selected,true);
        r.finishClick(selected);
        for(int i=0;i<=problems::delay;++i)problems::frame();
        assert(dialogs==int(expected==1)&&!problems::pending());
    }
    puts("PASS only a real removal warns in the current republic, with no advice after a rebuild");
    const int before=dialogs;
    for(bool grouped:{false,true})for(bool throws:{false,true}){
        struct Replacement {
            Registry r;
            Tool native{};
            Item entries[2]{};
            int count{};
            bool throws{};
            int build(){
                r.beginMenu();
                entries[0].tool=&native;
                entries[1].tool=&r.buttons[0].tool;
                count=2;
                int title=0x105f0;
                auto items=listOf(entries,2,2),titles=listOf(&title,1,1),ends=listOf(&count,1,1);
                return r.hide(*lookup("heatpipes"),items,titles,ends,[](Item*){});
            }
        } scene;
        auto& r=scene.r;
        r.replacementFailed=registry.replacementFailed;
        strcpy_s(scene.native.name,"requested");
        scene.throws=throws;
        auto rebuild=+[](void* data){
            auto& s=*static_cast<Replacement*>(data);
            assert(s.build()==-2&&s.count==2&&!s.r.hidden[0].removed);
            if(s.throws)throw 1;
        };
        TsmVanillaUIExtenderItem p{sizeof p,"pipe","heatpipes",nullptr,nullptr,"gui/a.png",0,1,rebuild,&scene};
        assert(r.add(&p,0x105f0,0)&&r.addHidden("heatpipes","requested"));
        if(grouped){
            TsmVanillaUIExtenderChoice choices[]={{"first","gui/b.png",rebuild,&scene},{"other","gui/c.png",good,nullptr}};
            assert(r.attach(p.id,choices,2,[](List*,Tool* const*){}));
        }
        assert(scene.build()==1&&scene.count==1&&r.hidden[0].removed);
        Tool* selected=grouped?&r.choices[0].tool:&r.buttons[0].tool;
        r.dispatch(selected,selected,true,grouped);
        r.finishClick(selected);
        assert(!r.buttons[0].clicking&&scene.count==2&&scene.entries[0].tool==&scene.native);
        assert(bool(grouped?r.choices[0].click:r.buttons[0].click)==!throws);
        assert(scene.build()==(throws?-2:1)&&scene.count==(throws?2:1));
        assert(!problems::pending());
    }
    for(int i=0;i<=problems::delay;++i)problems::frame();
    assert(dialogs==before);
    puts("PASS a rebuild inside a direct or grouped replacement keeps the native button without a stale warning");
}
void testChoiceAllocation(){
    Registry r;
    TsmVanillaUIExtenderItem parent{sizeof(parent),"first","roads","s",L"Tools","gui/a.png",0,0,good,nullptr};
    TsmVanillaUIExtenderChoice choices[]={{"a","gui/a.png",good,nullptr},{"b","gui/b.png",good,nullptr}};
    auto push=[](List*,Tool* const*){};
    assert(r.add(&parent)&&r.attach(parent.id,choices,2,push));
    parent.id="second";
    parent.category="extra";
    failNextAllocation=true;
    assert(!r.addCategoryItem(&parent,L"Extra")&&!failNextAllocation);
    assert(!r.customCount&&r.buttons.size()==1&&r.owner(&r.choices[1].tool)==&r.buttons[0]);
    parent.category="roads";
    assert(r.add(&parent));
    choices[0].id="c";
    choices[1].id="d";
    failNextAllocation=true;
    assert(!r.attach(parent.id,choices,2,push)&&!failNextAllocation);
    assert(r.choices.size()==2&&r.hasChoice("a")&&!r.hasChoice("c"));
    assert(!r.buttons[1].choiceCount&&r.buttons[1].click==good);
    assert(r.attach(parent.id,choices,2,push));
    puts("PASS failed button and choice allocations preserve earlier groups and allow a retry");
}
void testLargeButtonSets(){
    registry={};
    sidebar={};
    static wchar_t fallback[]=L"Native title";
    previousText=reinterpret_cast<void*>(+[](void*,int){return fallback;});
    TsmSidebarAction action{sizeof(action),"side",L"Sidebar",0,good,nullptr};
    assert(sidebar.add(&action));
    sidebar.sortAndSeal();

    // Register the last group first. Both arrays can move before the menu opens.
    int hits[1024]{};
    auto click=[](void* data){++*static_cast<int*>(data);};
    char name[32],key[32];
    wchar_t section[32],category[32];
    TsmVanillaUIExtenderItem p{sizeof(p),name,key,name,section,"gui/a.png",0,0,click,nullptr};
    for(int i=1023;i>=0;--i){
        sprintf_s(name,"button_%d",i);
        sprintf_s(key,"category_%d",i/128);
        swprintf_s(section,L"Section %d",i);
        swprintf_s(category,L"Category %d",i/128);
        p.sectionOrder=i;
        p.userData=hits+i;
        assert(registry.addCategoryItem(&p,category));
        if(i==1023){
            TsmVanillaUIExtenderChoice choices[]={{"left","gui/a.png",good,nullptr},{"right","gui/b.png",click,hits+i}};
            assert(registry.attach(name,choices,2,[](List*,Tool* const*){})&&registry.setRemember(name));
        }
        if(i%128==0){
            strcpy_s(name,"overflow");
            assert(!registry.addCategoryItem(&p,category));
        }
    }
    assert(registry.buttons.size()==1024&&registry.customCount==8);
    assert(sectionText(nullptr,titleBase)==fallback);
    // The test host has no game bindings. A rejected registration must release both records.
    strcpy_s(key,"failed_category");
    assert(!api.registerCategoryItem(&p,L"Failed"));
    assert(registry.buttons.size()==1024&&registry.customCount==8);
    registry.beginMenu();
    assert(!registry.addCategoryItem(&p,L"Late"));
    assert(!wcscmp(sectionText(nullptr,sidebarBase),L"Sidebar"));
    assert(sectionText(nullptr,titleBase+1024)==fallback);
    for(int k=0;k<8;++k){
        Item entries[128]{};
        int names[128]{},stops[128]{};
        auto items=listOf(entries,0,128),titles=listOf(names,0,128),ends=listOf(stops,0,128);
        swprintf_s(category,L"Category %d",k);
        assert(!wcscmp(sectionText(nullptr,categoryBase+7-k),category));
        assert(registry.populate(registry.custom[7-k].category,items,titles,ends,append,bindItem,pushInt)==128);
        for(int j=0;j<128;++j){
            int i=k*128+j;
            swprintf_s(section,L"Section %d",i);
            assert(stops[j]==j+1&&!wcscmp(sectionText(nullptr,names[j]),section));
            auto tool=entries[j].tool;
            assert(registry.find(tool)==&registry.buttons[i]);
            if(i==1023)tool=&registry.choices[1].tool;
            auto selected=tool;
            assert(!registry.dispatch(tool,selected,true,i==1023)&&!selected&&!hits[i]);
            registry.finishClick(selected);
            assert(hits[i]==1);
        }
    }
    auto& last=registry.buttons.back();
    assert(last.remembered==&registry.choices[1]);
    auto title=sectionText(nullptr,titleBase+1023);
    registry.beginMenu();
    assert(&last==&registry.buttons.back()&&!last.remembered);
    assert(title==sectionText(nullptr,titleBase+1023));
    puts("PASS 1024 buttons across eight categories, title ranges, registration rollback, clicks and reload");
}
void testMixedCategory(){
    Registry r;
    char name[32];
    TsmVanillaUIExtenderItem item{sizeof(item),name,"water","tools",L"Tools","gui/a.png",0,0,good,nullptr};
    for(int i=0;i<96;++i){
        sprintf_s(name,"button_%d",i);
        item.itemOrder=i;
        assert(i<48?r.add(&item,waterTitle,-1):r.add(&item));
    }
    Tool native{};
    for(int original:{33,32,32}){
        r.beginMenu();
        Item entries[128]{};
        for(int i=0;i<original;++i)entries[i].tool=&native;
        int names[2]={waterTitle},stops[2]={original};
        auto items=listOf(entries,original,128),titles=listOf(names,1,2),ends=listOf(stops,1,2);
        auto apply=[&](){return r.apply(*lookup("water"),items,titles,ends,append,bindItem,pushInt);};
        if(original==33){
            assert(apply()==-1&&stops[0]==33&&!stops[1]&&!entries[33].tool);
            continue;
        }
        assert(apply()==96&&items.end==items.limit&&stops[0]==80&&stops[1]==128);
        assert(names[1]==titleBase+48&&entries[31].tool==&native);
        for(int i=0;i<96;++i)assert(entries[32+i].tool==&r.buttons[i].tool);
        assert(apply()==0&&items.end==items.limit);
    }
    puts("PASS 96 mod buttons and 32 game buttons, a repeated build and rejection at 129 items");
}
void testChoices(){
    auto& selected=*reinterpret_cast<Tool**>(game+worldRva+0xd4c8);
    auto& opened=game[worldRva+0xc9a4];
    static int uses;
    TsmVanillaUIExtenderItem p{sizeof(p),"menu","water",nullptr,nullptr,"gui/a.png",0,1,good,nullptr};
    TsmVanillaUIExtenderChoice choices[]={
        {"broken","gui/b.png",fail,nullptr},
        {"once","gui/c.png",[](void*){
            *reinterpret_cast<Tool**>(game+worldRva+0xd4c8)=&registry.choices[1].tool;
            if(++uses==2)throw 2;
        },nullptr},
        {"other","gui/d.png",good,nullptr}};
    assert(registry.add(&p,waterTitle,0)&&registry.attach(p.id,choices,3,[](List*,Tool* const*){}));
    assert(registry.setRemember(p.id));
    registry.beginMenu();
    auto& parent=registry.buttons[0];
    Item group{};
    registry.bindButton(group,parent,0,0,bindItem);
    auto& current=*reinterpret_cast<Item**>(game+worldRva+0xc988);
    current=&group;
    static Tool* drawn;
    originalDraw=reinterpret_cast<void*>(+[](void*,Tool* tool,Tool**,float,float,float,int,bool,bool){
        drawn=tool;
        return false;
    });
    auto choose=[&](int i){
        selected=&registry.choices[i].tool;
        registry.dispatch(selected,selected,true,true);
        assert(!registry.finishClick(selected,openItem));
    };
    auto press=[&]{
        opened=1;
        auto before=selected;
        selected=group.tool;
        registry.dispatch(group.tool,selected,true,false,before);
        if(registry.finishClick(selected,openItem))opened=0;
    };
    choose(0);
    assert(!registry.choices[0].click&&group.tool==&parent.tool&&!parent.lastActive);
    press();
    assert(opened&&!registry.pending);
    choose(1);
    assert(group.tool==&registry.choices[1].tool&&selected&&parent.lastActive==selected);
    selected=nullptr; // Cancel the tool. A press on the face now runs the last choice.
    press();
    assert(uses==2&&!registry.choices[1].click&&opened&&!selected&&!parent.lastActive);
    assert(group.tool==&parent.tool);
    for(int i=0;i<3;++i){press();assert(opened&&!registry.pending);}
    choose(2);
    assert(group.tool==&registry.choices[2].tool&&goodCalls==1);
    choose(0); // A disabled sibling cannot overwrite the last working face.
    assert(group.tool==&registry.choices[2].tool);
    press();
    assert(!opened&&goodCalls==2);
    puts("PASS failed first and deferred choices keep the group accessible and preserve the working sibling");

    Tool native{};
    Item other{};
    other.tool=&native;
    auto& choice=registry.choices[2];
    auto prepare=[&]{
        registry.beginMenu();
        current=&group;
        opened=1;
        group.tool=&parent.tool;
        choice.context=&native;
        choice.click=[](void* data){*reinterpret_cast<Tool**>(game+worldRva+0xd4c8)=static_cast<Tool*>(data);};
        choose(2);
        assert(group.tool==&choice.tool&&parent.lastActive==&native);
        selected=nullptr;
    };
    struct Change {Item* other;bool rebuild,throws;};
    for(bool deferred:{false,true})for(bool rebuild:{false,true})for(bool throws:{false,true}){
        prepare();
        Change scenario{&other,rebuild,throws};
        choice.context=&scenario;
        choice.click=[](void* data){
            auto& change=*static_cast<Change*>(data);
            auto& open=*reinterpret_cast<Item**>(game+worldRva+0xc988);
            if(change.rebuild){
                registry.beginMenu();
                // Keep the retired record allocated so a stale write is observable.
                open->tool=&registry.buttons[0].tool;
            }
            open=change.other;
            game[worldRva+0xc9a4]=1;
            *reinterpret_cast<Tool**>(game+worldRva+0xd4c8)=open->tool;
            if(change.throws)throw 1;
        };
        if(deferred)press();
        else choose(2);
        assert(current==&other&&other.tool==&native&&opened&&selected==&native);
        assert(group.tool==(rebuild?&parent.tool:&choice.tool));
        if(rebuild)assert(!parent.lastActive);
    }
    puts("PASS group switches and rebuilds during choice and repeat clicks, including faults");

    static Tool partial{},previous{};
    for(bool repeat:{false,true})for(bool hadSelection:{false,true}){
        prepare();
        choice.click=[](void*){
            *reinterpret_cast<Tool**>(game+worldRva+0xd4c8)=&partial;
            *reinterpret_cast<Item**>(game+worldRva+0xc988)=nullptr;
            game[worldRva+0xc9a4]=0;
            throw 3;
        };
        auto prior=hadSelection?&previous:nullptr;
        selected=&choice.tool;
        registry.dispatch(selected,selected,true,!repeat,prior);
        assert(!selected);
        assert(!registry.finishClick(selected,openItem));
        assert(!current&&!opened&&!choice.click&&!parent.lastActive&&!parent.remembered);
        assert(group.tool==&choice.tool); // No write to the retired item.
        current=&group;
        for(int i=0;i<3;++i)drawItem(game+worldRva,group.tool,nullptr,0,0,1,0,true,false);
        assert(selected==prior&&drawn==&parent.tool&&group.tool==&parent.tool);
    }
    puts("PASS a choice that closes the group and fails restores the prior selection");

    for(Item* away:{static_cast<Item*>(nullptr),&other}){
        prepare();
        choice.click=fail;
        current=away;
        press();
        assert(!choice.click&&!parent.lastActive&&opened&&other.tool==&native);
        drawItem(game+worldRva,group.tool,nullptr,0,0,1,0,true,false);
        assert(drawn==&parent.tool&&other.tool==&native);
        current=&group;
        drawItem(game+worldRva,group.tool,nullptr,0,0,1,0,true,false);
        assert(group.tool==&parent.tool&&drawn==&parent.tool);
        press();
        assert(opened&&!registry.pending);
    }
    current=nullptr;
    puts("PASS failed deferred choice resets its icon and tool with no group or a different group open");

    static int runs;
    static Tool a{},b{};
    choice.click=[](void*){*reinterpret_cast<Tool**>(game+worldRva+0xd4c8)=++runs==1?&a:&b;};
    current=&group;
    choose(2);
    assert(runs==1&&selected==&a&&group.tool==&choice.tool);
    selected=nullptr;
    current=nullptr;
    press();
    assert(runs==2&&selected==&b&&parent.lastActive==&b);
    current=&group;
    press();
    assert(runs==2&&!selected&&opened&&!registry.pending);
    // The parent can become the open item after the game drew its icon.
    current=nullptr;
    group.tool=&parent.tool;
    auto displayed=registry.buttonFace(group.tool,openItem);
    assert(displayed==&choice.tool&&group.tool==&parent.tool);
    selected=displayed;
    registry.dispatch(displayed,selected,true);
    current=&group;
    assert(registry.finishClick(selected,openItem)&&group.tool==displayed&&runs==3);
    puts("PASS a repeat click with the group closed records the new tool and the next press opens the group");
    current=nullptr;
}

// Exercise the real call wrapper and item hook with the three choices above.
void testConstructionDraw(){
    static auto world=game+worldRva;
    static auto& open=*reinterpret_cast<Item**>(world+0xc988);
    static auto& selected=*reinterpret_cast<Tool**>(world+0xd4c8);
    static auto& opened=world[0xc9a4];
    static auto& parent=registry.buttons[0];
    static Item group{},shorter{};
    static Tool stock{},active{};
    static Tool* tools[]={&registry.choices[0].tool,&registry.choices[1].tool,&registry.choices[2].tool};
    static Tool* pair[]={&stock,&active};
    group.choices=listOf(tools,3,3);
    shorter.choices=listOf(pair,2,2);
    shorter.tool=&stock;
    enum Change {Switch,Close,Rebuild,CancelBuild,EarlyBuild,Exit,Keep};
    static Change change;
    static int hit,index,calls,draws;
    static Tool* drawn;
    originalDraw=reinterpret_cast<void*>(+[](void* object,Tool* tool,Tool**,float,float,float,int,bool,bool){
        assert(world==object);
        drawn=tool;
        if(index!=hit)return false;
        selected=tool;
        return true;
    });
    auto callback=+[](void*){
        assert(index==3&&!drawingConstruction&&!registry.pending);
        ++calls;
        selected=&active;
        if(change==Rebuild)registry.beginMenu();
        if(change==Close){open=nullptr;opened=0;}
        if(change==Switch||change==Rebuild)open=&shorter;
    };
    for(int i=0;i<3;++i){
        registry.choices[i].click=callback;
        registry.choices[i].context=nullptr;
    }
    auto native=+[](void* object){
        assert(object==world&&open==&group);
        ++draws;
        if(change==EarlyBuild)registry.beginMenu();
        index=-1; // The face is drawn before the three choices.
        assert(!drawItem(object,group.tool,nullptr,0,0,1,0,true,false));
        auto count=int((open->choices.end-open->choices.begin)/sizeof(Tool*));
        assert(count==3);
        if(parent.remember)registry.beginGroup(open->tool,float(count));
        for(index=0;index<count;++index){
            // The game reads the open item again, but keeps its first count.
            assert(open&&open->choices.begin+sizeof(Tool*)*(index+1)<=open->choices.end);
            auto tool=reinterpret_cast<Tool**>(open->choices.begin)[index];
            assert(!drawItem(object,tool,nullptr,0,0,1,0,true,false));
            assert(drawn==tools[index]&&open==&group&&!calls);
        }
        if(change==CancelBuild)registry.beginMenu();
        if(change==Exit)republic.change(false);
    };
    auto site=game+0x33a5c2;
    memcpy(site-3,"\x49\x8b\xce\xe8\0\0\0\0\x41\x80\xbe\xea\x0f\0\0\0",16);
    auto target=int32_t(reinterpret_cast<intptr_t>(native)-reinterpret_cast<intptr_t>(site+5));
    memcpy(site+1,&target,4);
    for(int at:{-3,0,5,12}){
        site[at]^=1;
        assert(!installConstruction()&&!previousConstruction&&!memcmp(site+1,&target,4));
        site[at]^=1;
    }
    assert(installConstruction()&&previousConstruction==native);
    int32_t delta;
    memcpy(&delta,site+1,4);
    assert(site+5+delta==game+0xaa0000);
    Finish wrapper;
    memcpy(&wrapper,game+0xaa0006,sizeof wrapper);
    assert(wrapper==drawConstruction);
    for(bool remember:{false,true})for(int pressed:{-1,0,2}){
        if(!remember&&pressed<0)continue;
        for(auto action:{Switch,Close,Rebuild,CancelBuild,EarlyBuild,Exit,Keep}){
            republic.change(true);
            registry.beginMenu();
            change=action;
            parent.remember=remember;
            if(pressed<0)parent.remembered=&registry.choices[1];
            group.tool=pressed<0?tools[1]:&parent.tool;
            open=&group;
            opened=1;
            selected=nullptr;
            hit=pressed;
            draws=calls=0;
            wrapper(world);
            assert(draws==1&&!registry.pending&&!registry.groupDraws);
            if(action==CancelBuild||action==EarlyBuild||action==Exit){
                assert(!calls&&!selected&&open==&group);
                continue;
            }
            assert(calls==1&&selected==&active);
            if(action==Switch||action==Rebuild)assert(open==&shorter&&shorter.tool==&stock&&opened);
            if(action==Rebuild)assert(!parent.remembered&&!parent.lastActive);
            if(action==Keep)assert(open==&group&&opened==(pressed>=0));
            if(action==Close){
                assert(!open&&!opened);
                if(pressed>=0)assert(group.tool==&parent.tool);
                open=&group;
                drawItem(world,group.tool,nullptr,0,0,1,0,true,false);
                auto expected=remember?tools[pressed<0?1:pressed]:&parent.tool;
                assert(group.tool==expected&&drawn==expected);
            }
        }
    }
    // Start with a native selection and let the real wrapper dispatch a failed choice.
    for(auto action:{Keep,Rebuild,Exit}){
        republic.change(true);
        registry.beginMenu();
        change=action;
        parent.remember=true;
        group.tool=&parent.tool;
        open=&group;
        opened=1;
        selected=&stock;
        hit=0;draws=calls=0;
        registry.choices[0].click=[](void*){
            ++calls;
            assert(!selected);
            selected=&active;
            if(change==Rebuild)registry.beginMenu();
            throw 1;
        };
        wrapper(world);
        assert(draws==1&&!registry.pending&&!registry.beforeClick);
        assert(calls==int(action!=Exit));
        assert(selected==(action==Keep?&stock:action==Rebuild?&active:nullptr));
    }
    open=nullptr;
    selected=nullptr;
    puts("PASS a failed tool change restores the prior native selection only within the same menu");
    puts("PASS construction call checks, chaining, complete choice loops, shorter groups, closure and rebuild");
    puts("PASS closed groups restore the successful choice icon and pending clicks expire on rebuild or exit");
}

void* textureMethods[15];
void** oldTexture=textureMethods;
void** newTexture=textureMethods;
int generation,nativeCalls,filters;
void* factory(void*,const char* path){
    if(!strcmp(path,"native"))++nativeCalls;
    if(generation)assert(!strstr(path,"disabled.png"));
    if(generation==1&&strstr(path,"vehicle.png")){
        assert(!canvas::textures[1].object&&!buildingActions::buttons[0].texture&&!topbar::row.buttons[0].texture);
        throw 1;
    }
    return generation?&newTexture:&oldTexture;
}
int load(void*,const char* path,int,int,unsigned,int){
    if(generation==1){
        if(strstr(path,"building.png")||strstr(path,"fault.png"))throw 4;
        if(strstr(path,"speed.png"))RaiseException(0xe0012345,0,0,nullptr);
    }
    return 0;
}
void testReload(){
    textureMethods[2]=reinterpret_cast<void*>(load);
    void* fn=reinterpret_cast<void*>(factory);
    textureFactory={&fn,fn,"texture"};
    callbacks::filter=[](const char* path,void* info)->long{
        assert(info&&strstr(path,"speed.png"));
        ++filters;
        return EXCEPTION_EXECUTE_HANDLER;
    };
    auto& p=places[VUE_VEHICLES];
    TsmSidebarAction a{sizeof(a),"vehicle",L"Vehicle",0,good,nullptr};
    assert(p.add(VUE_VEHICLES,&a));
    a.id="disabled";a.order=1;a.onClick=fail;
    assert(p.add(VUE_VEHICLES,&a));
    buildingActions::count=1;
    strcpy_s(buildingActions::buttons[0].key,"building");
    strcpy_s(topbar::row.buttons[0].icon,"editor/speed.png");
    canvas::textureCount=2;
    strcpy_s(canvas::textures[0].path,"fault.png");
    strcpy_s(canvas::textures[1].path,"next.png");
    for(generation=0;generation<3;++generation){
        void* current=generation?&newTexture:&oldTexture;
        void* expected=generation==1?nullptr:current;
        assert(loadPlaceIcons(game,"native")==current&&nativeCalls==generation+1);
        assert(p.textures[0]==expected&&topbar::row.buttons[0].texture==expected);
        assert(buildingActions::buttons[0].texture==expected&&canvas::textures[0].object==expected);
        assert(canvas::textures[1].object==current);
        if(!generation){
            assert(p.textures[1]==current);
            activatePlace(VUE_VEHICLES,p.entries.actions[1]);
            assert(!p.entries.actions[1].enabled());
        }else assert(!p.textures[1]);
    }
    assert(filters==1);
    textureFactory={};
    callbacks::filter=nullptr;
    puts("PASS texture factory, C++ and Windows load faults, later icons, native forwarding and retry");
}
void testWorkshopFaults(){
    static char prefix[128]="Q:/test_game_folder/media_soviet/";
    static int faults;
    icons::getPrefix=[]()->const char*{return prefix;};
    icons::setPrefix=[](const char* text){strcpy_s(prefix,text);};
    icons::previous=[](void*,const char* file,int,int,unsigned,int){
        assert(strstr(file,"fault.png"));
        assert((file[1]==':')==(!prefix[0]));
        ++faults;
        RaiseException(0xe0012345,0,0,nullptr);
        return 1;
    };
    const char* name="editor/fault.png";
    auto& e=icons::entries[name];
    wcscpy_s(e.wide,L"D:/test_mod_folder/media_soviet/editor/fault.png");
    strcpy_s(e.file,"D:/test_mod_folder/media_soviet/editor/fault.png");
    textureMethods[2]=reinterpret_cast<void*>(icons::load);
    for(char drive:{'D','Q'}){
        e.wide[0]=drive;
        e.file[0]=drive;
        auto before=allocations;
        for(int i=0;i<32;++i){
            assert(!loadTexture(game,factory,name));
            assert(!strcmp(prefix,"Q:/test_game_folder/media_soviet/"));
        }
        assert(allocations==before);
    }
    assert(faults==64);
    puts("PASS Workshop paths release temporary allocations before Windows faults on both drives");
}
}
int main(){
    TsmHost stub{};
    stub.exeBase=game;stub.exeSize=sizeof game;
    stub.log=[](const char*,...){};
    stub.apiVersion=4;stub.structSize=sizeof stub;
    stub.exeModule=stub.engineModule=game;
    stub.allocNear=[](unsigned char*,size_t){return game+0xaa0000;};
    stub.readablePtr=[](const void*,size_t){return 1;};
    stub.findIatSlot=[](void*,const char*,const char*)->void**{return nullptr;};
    stub.patchIat=[](void*,const char*,const char*,void*,void**,const char*){return 0;};
    stub.provide=[](const char*,unsigned,const void*){return 1;};
    TsmPluginInfo info{};
    assert(!TsmPluginInit(&stub,&info)&&!strcmp(info.version,VUE_VERSION));
    assert(registry.replacementIcon==icons::replacementReady);
    auto dll=LoadLibraryW(L".\\VanillaUIExtender.dll");
    assert(dll);
    auto version=(TsmPluginApiVersionFn)GetProcAddress(dll,TSM_EXPORT_APIVERSION);
    auto init=(TsmPluginInitFn)GetProcAddress(dll,TSM_EXPORT_INIT);
    TsmPluginInfo exported{};
    assert(version&&version()==4&&init&&!init(&stub,&exported));
    assert(!strcmp(exported.name,"Vanilla UI Extender")&&!strcmp(exported.version,VUE_VERSION));
    assert(GetProcAddress(dll,TSM_EXPORT_START));
    FreeLibrary(dll);
    puts("PASS built extender DLL reports the expected name, loader API and release version");
    testReplacement(false,false);
    testReplacement(true,false);
    testReplacement(false,true);
    puts("PASS native tools survive disabled direct and grouped replacements, icon-only faults keep the replacement");
    testChoiceAllocation();
    testChoices();
    testConstructionDraw();
    testWarning();
    testReload();
    testWorkshopFaults();
    testMixedCategory();
    testLargeButtonSets();
}
