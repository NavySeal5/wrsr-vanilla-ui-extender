#include <cassert>
#include "plugin.cpp"

namespace rebuildTest {
using namespace menu;
alignas(8) unsigned char memory[0xae9000]{};
auto world=memory+worldRva;
NativeCategory category{};
Item items[128]{};
Tool stock{"stock"};
Tool* face{};
int section=0x105d3,endIndex;
int expected{},calls{},resets{},faults{},followers{},originals{};
bool nested{},exitNow{},replaceDuringFinish{};
template<class T> List list(T* ptr,size_t count){
    auto start=reinterpret_cast<uintptr_t>(ptr);
    return {start,start+count*sizeof(T),start+count*sizeof(T)};
}
void setMenu(bool full){
    strcpy_s(category.key,"roads");
    endIndex=full?128:1;
    category.items=list(items,endIndex);
    category.titles=list(&section,1);
    category.ends=list(&endIndex,1);
    auto categories=list(&category,1);
    memcpy(world+0xc968,&categories,sizeof categories);
    for(auto& item:items)item.tool=&stock;
    face=full?&stock:&registry.buttons[0].tool;
    items[0].tool=face;
    items[0].choices=list(&face,1);
    expected=full?VUE_MENU_CATEGORY_FULL:VUE_MENU_PRESENT;
}
void pending(void*){
    ++resets;
    assert(api.getItemStatus("survey")==VUE_MENU_PENDING);
    assert(!api.hasNativeTool("stock"));
}
void original(void* object){
    ++originals;
    if(object!=world)return;
    assert(api.getItemStatus("survey")==VUE_MENU_PENDING);
    // Another module can change the menu in the chained game function.
    if(replaceDuringFinish)setMenu(false);
}
void ready(void* data){
    assert(data==&calls);
    ++calls;
    assert(api.getItemStatus("survey")==expected);
    assert(api.hasNativeTool("stock")==int(expected==VUE_MENU_CATEGORY_FULL));
    if(nested){
        nested=false;
        setMenu(false);
        finishMenu(world);
    }
    if(exitNow)republic.change(false);
}
void testLimits(){
    MenuListeners listeners{};
    auto noOp=[](void*){};
    assert(!listeners.add(nullptr,noOp,nullptr)&&!listeners.add("",noOp,nullptr));
    assert(!listeners.add("bad",nullptr,nullptr));
    char key[65]{};
    memset(key,'x',64);
    assert(!listeners.add(key,noOp,nullptr));
    for(int i=0;i<api.getCapability(VUE_LIMIT_MENU_LISTENERS);++i){
        sprintf_s(key,"test_%d",i);
        assert(listeners.add(key,noOp,nullptr));
    }
    assert(!listeners.add("extra",noOp,nullptr));
}
}
int main(){
    using namespace rebuildTest;
    TsmHost stub{};
    stub.exeBase=memory;
    stub.log=[](const char*,...){};
    stub.readablePtr=[](const void*,size_t){return 1;};
    host=&stub;
    testLimits();
    TsmVanillaUIExtenderItem item{sizeof item,"survey","roads",nullptr,nullptr,"gui/a.png",0,1,[](void*){},nullptr};
    assert(registry.add(&item,section,0));
    assert(api.getItemStatus("survey")==VUE_MENU_PENDING);
    assert(api.getItemStatus("absent")==VUE_MENU_UNKNOWN);
    nativeTools::enabled=true;
    previousFinish=original;
    assert(republic.add("client",pending,nullptr));
    assert(menuListeners.add("fault",[](void*){++faults;throw 1;},nullptr));
    assert(menuListeners.add("client",ready,&calls));
    assert(!menuListeners.add("client",ready,&calls));
    assert(menuListeners.add("next",[](void*){++followers;},nullptr));
    setMenu(true);
    finishMenu(world);
    assert(calls==1&&followers==1&&faults==1&&resets==1);
    assert(!api.registerMenuRebuilt("late",ready,nullptr));
    finishMenu(memory);
    assert(calls==1&&originals==2&&api.getItemStatus("survey")==VUE_MENU_CATEGORY_FULL);
    replaceDuringFinish=true;
    finishMenu(world);
    replaceDuringFinish=false;
    assert(calls==2&&followers==2&&faults==1&&resets==2);
    assert(api.getItemStatus("survey")==VUE_MENU_PRESENT);
    puts("PASS listener capacity, resets, final game list, native tool index, foreign world and fault isolation");
    setMenu(true);
    nested=true;
    finishMenu(world);
    assert(calls==4&&followers==3&&resets==4);
    assert(api.getItemStatus("survey")==VUE_MENU_PRESENT);
    exitNow=true;
    finishMenu(world);
    assert(calls==5&&followers==3&&resets==6);
    assert(api.getItemStatus("survey")==VUE_MENU_PENDING);
    puts("PASS nested menu replacement, stale callback cancellation and exit without a rebuild notification");
}
