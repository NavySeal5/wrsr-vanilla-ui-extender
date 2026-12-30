#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#include "construction/menu.h"

namespace {
using namespace menu;
Registry registry;
constexpr size_t worldRva=0;
alignas(8) unsigned char testWorld[0xd500];
struct TestHost {
    unsigned char* exeBase=testWorld;
    bool readablePtr(const void* ptr,size_t){return ptr!=nullptr;}
    void log(const char*,...){}
} stub;
auto host=&stub;
bool hooks{};
bool menuReady(){return hooks;}
bool mainReady(){return hooks;}
bool readField(uintptr_t at,void* out,size_t size){
    if(at<4096)return false;
    memcpy(out,reinterpret_cast<void*>(at),size);
    return true;
}
template<class T,size_t N> List spanOf(T (&array)[N]){
    auto at=reinterpret_cast<uintptr_t>(array);
    return {at,at+sizeof array,at+sizeof array};
}
NativeCategory testCategories[2]{};
bool categoryList(void* address,List& list){
    list=spanOf(testCategories);
    return address==testWorld;
}
#include "construction/tools.inl"

void testCallbacks(){
    using namespace nativeTools;
    static int calls,failed;
    auto good=[](void* data){++*static_cast<int*>(data);};
    assert(!registerConstructionDraw("hooks",good,nullptr,&calls));
    hooks=true;
    assert(!registerConstructionDraw("",good,nullptr,&calls));
    assert(!registerConstructionDraw("missing",nullptr,nullptr,&calls));
    assert(registerConstructionDraw("fault",[](void*){++failed;throw 1;},good,&calls));
    assert(!registerConstructionDraw("fault",good,good,&calls));
    assert(registerConstructionDraw("both",good,good,&calls));
    notify(true);
    notify(false);
    notify(true);
    assert(calls==3&&failed==1);
    assert(registerConstructionDraw("reload",nullptr,[](void*){registry.beginMenu();},nullptr));
    assert(registerConstructionDraw("last",nullptr,good,&calls));
    notify(false);
    assert(calls==4);
    assert(!enableNativeTools()&&!registerConstructionDraw("late",good,good,&calls));
    puts("PASS draw listener guards, failed hooks, fault isolation and rebuild cancellation");
}
void testIndex(){
    using namespace nativeTools;
    Tool road{"road"},choice{"gravel"},other{"gravel"},foreign{"road"},invalid{};
    memset(invalid.name,'a',sizeof invalid.name);
    registry.buttons.resize(1);
    auto plugin=&registry.buttons[0].tool;
    strcpy_s(plugin->name,"plugin");
    Tool* choices[]={&road,&choice,plugin,&invalid};
    Item items[]={{&road,spanOf(choices)},{plugin}};
    Item extra[]={{&road}};
    testCategories[0].items=spanOf(items);
    testCategories[1].items=spanOf(extra);
    auto& selected=*reinterpret_cast<Tool**>(testWorld+0xd4c8);
    selected=&choice;
    rebuild(testWorld);
    assert(hasNativeTool("road")&&hasNativeTool("gravel")&&!hasNativeTool("plugin"));
    assert(!hasNativeTool(nullptr)&&!hasNativeTool("Road")&&!hasNativeTool(""));
    assert(isNativeToolActive("gravel")&&!isNativeToolActive("road"));
    char name[64];
    assert(!getActiveNativeToolId(name,6)&&!*name);
    assert(getActiveNativeToolId(name,7)&&!strcmp(name,"gravel"));
    selected=&foreign;
    assert(!getActiveNativeToolId(name,sizeof name)&&!*name&&!isNativeToolActive("road"));
    selected=&choice;
    extra[0].tool=&other;
    rebuild(testWorld);
    assert(!hasNativeTool("gravel")&&!getActiveNativeToolId(name,sizeof name)&&hasNativeTool("road"));
    ++items[0].choices.end;
    rebuild(testWorld);
    assert(!hasNativeTool("road"));
    items[0].choices=spanOf(choices);
    extra[0].tool=reinterpret_cast<Tool*>(uintptr_t{8});
    rebuild(testWorld);
    assert(!hasNativeTool("road"));
    extra[0].tool=&road;
    rebuild(testWorld);
    assert(hasNativeTool("road"));
    strcpy_s(road.name,"renamed");
    assert(!hasNativeTool("road"));
    inAction=true;
    reset();
    assert(!inAction&&!hasNativeTool("gravel")&&!getActiveNativeToolId(name,sizeof name));
    puts("PASS native IDs, aliases, ambiguity, synthetic and foreign records, invalid lists and resets");
}
}
int main(){
    testCallbacks();
    testIndex();
}
