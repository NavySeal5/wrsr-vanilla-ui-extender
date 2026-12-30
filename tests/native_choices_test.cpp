#include "construction/menu.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace menu;
Registry registry;
unsigned char image[0xa0000]{};
NativeCategory testCategories[2]{};
bool verboseLogging{},writable=true,hooks=true;
struct Host {
    unsigned char* exeBase=image;
    bool readablePtr(const void* p,size_t){return p!=nullptr;}
    void log(const char*,...){}
} fake;
auto host=&fake;
bool menuReady(){return hooks;}
bool mainReady(){return hooks;}
bool writableChoices(uintptr_t,size_t){return writable;}
namespace icons {
bool validPath(const char* path){return path&&*path&&strlen(path)<128;}
bool replacementReady(const char* path){return strcmp(path,"missing.png")!=0;}
}
template<class T> List listOf(T* p,size_t n,size_t capacity){
    auto at=reinterpret_cast<uintptr_t>(p);
    return {at,at+sizeof(T)*n,at+sizeof(T)*capacity};
}
bool categoryList(void* world,List& list){
    list=listOf(testCategories,2,2);
    return world!=nullptr;
}
#include "construction/native_choices.inl"
using namespace nativeChoices;
Tool* relocated[128]{};
void push(List* list,Tool* const* tool){
    if(list->end==list->limit){
        auto n=(list->end-list->begin)/sizeof(Tool*);
        std::copy_n(reinterpret_cast<Tool**>(list->begin),n,relocated);
        *list=listOf(relocated,n,128);
    }
    assert(list->end<list->limit);
    *reinterpret_cast<Tool**>(list->end)=*tool;
    list->end+=sizeof(Tool*);
}
void checkChoices(){
    int clicks=0;
    TsmVanillaUIExtenderChoice add{"z","choice.png",[](void* data){++*static_cast<int*>(data);},&clicks};
    assert(!addNativeChoice("roads","road",&add,1)&&registry.edits.empty());
    memcpy(image+0x20c00,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x41\x08\x48\x8b\xfa\x48\x8b\xd9",20);
    memcpy(image+0x55464,"\xe8\x97\xb7\xfc\xff",5);
    memcpy(image+0x9bf50,"\xe8\x4b\x56\x30\x00",5);
    memcpy(image+0x9bfdd,"\xe8\xbe\x55\x30\x00",5);
    hooks=false;
    assert(!addNativeChoice("roads","road",&add,1)&&!hideNativeChoice("roads","road","old"));
    hooks=true;
    assert(!hideNativeChoice("roads","road","road"));
    assert(!addNativeChoice("roads","road",&add,-2));
    add.icon="missing.png";
    assert(!addNativeChoice("roads","road",&add,0)&&registry.edits.empty());
    add.icon="choice.png";
    int z=addNativeChoice("roads","road",&add,1);
    assert(z&&!addNativeChoice("roads","road",&add,1)&&registry.hasChoice("z"));
    add.id="a";
    int a=addNativeChoice("roads","road",&add,1);
    add.id="last";add.onClick=[](void*){throw 1;};
    int last=addNativeChoice("roads","road",&add,-1);
    int remove=hideNativeChoice("roads","road","old");
    assert(remove&&hideNativeChoice("roads","road","old")==remove);
    int absent=hideNativeChoice("roads","road","missing");
    int other=hideNativeChoice("roads","absent","old");
    int duplicate=hideNativeChoice("roads","road","other");
    add.id="bad";
    int bad=addNativeChoice("roads","road",&add,6);
    add.id="road";
    int clash=addNativeChoice("roads","road",&add,-1);
    assert(a&&last&&remove&&absent&&other&&duplicate&&bad&&clash);
    assert(getNativeChoiceStatus(0)==VUE_CHOICE_UNKNOWN&&getNativeChoiceStatus(a)==VUE_CHOICE_PENDING);
    registry.pushChoice=push;
    registry.beginMenu();
    assert(!addNativeChoice("roads","road",&add,0)&&!hideNativeChoice("roads","road","late"));
    Tool face{"road"},old{"old"},other1{"other"},other2{"other"};
    Tool* choices[]={&face,&old,&other1,&other2};
    Item items[]={{&face,listOf(choices,4,4)},{&face,{}}};
    strcpy_s(testCategories[0].key,"roads");
    testCategories[0].items=listOf(items,2,2);
    rebuild(image);
    assert(getNativeChoiceStatus(z)==VUE_CHOICE_CONFLICT);
    testCategories[0].items=listOf(items,1,2);
    writable=false;
    rebuild(image);
    assert(getNativeChoiceStatus(z)==VUE_CHOICE_INVALID&&choices[1]==&old);
    writable=true;
    --items[0].choices.end;
    rebuild(image);
    assert(getNativeChoiceStatus(remove)==VUE_CHOICE_INVALID);
    ++items[0].choices.end;
    rebuild(image);
    assert(getNativeChoiceStatus(remove)==VUE_CHOICE_APPLIED&&getNativeChoiceStatus(z)==VUE_CHOICE_APPLIED);
    assert(getNativeChoiceStatus(duplicate)==VUE_CHOICE_CONFLICT&&getNativeChoiceStatus(clash)==VUE_CHOICE_CONFLICT);
    assert(getNativeChoiceStatus(bad)==VUE_CHOICE_INVALID&&getNativeChoiceStatus(absent)==VUE_CHOICE_MISSING);
    assert(getNativeChoiceStatus(other)==VUE_CHOICE_MISSING&&items[0].tool==&face);
    assert(items[0].choices.begin==reinterpret_cast<uintptr_t>(relocated)&&relocated[0]==&face);
    assert(!strcmp(relocated[1]->name,"a")&&!strcmp(relocated[2]->name,"z"));
    assert(relocated[3]==&other1&&relocated[4]==&other2&&!strcmp(relocated[5]->name,"last"));
    rebuild(image);
    assert(items[0].choices.end-items[0].choices.begin==6*sizeof(Tool*));
    auto selected=&face;
    assert(registry.dispatch(&face,selected,true,true)&&selected==&face);
    selected=relocated[1];
    assert(registry.owns(selected)&&!registry.dispatch(selected,selected,true,true,&face));
    assert(!clicks&&!selected);
    registry.finishClick(selected);
    assert(clicks==1);
    selected=relocated[5];
    registry.dispatch(selected,selected,true,true,&face);
    registry.finishClick(selected);
    assert(selected==&face&&!registry.nativeChoice(relocated[5])->click);
    selected=relocated[2];
    registry.dispatch(selected,selected,true,true,&face);
    registry.beginMenu();
    registry.finishClick(selected);
    assert(clicks==1&&getNativeChoiceStatus(z)==VUE_CHOICE_PENDING);
    std::fill_n(relocated+1,127,&other1);
    items[0].choices=listOf(relocated,128,128);
    rebuild(image);
    assert(getNativeChoiceStatus(z)==VUE_CHOICE_FULL&&relocated[1]==&other1);
    items[0].choices=listOf(choices,1,1);
    rebuild(image);
    assert(getNativeChoiceStatus(last)==VUE_CHOICE_INVALID&&getNativeChoiceStatus(a)==VUE_CHOICE_APPLIED);
    assert(items[0].choices.end-items[0].choices.begin==3*sizeof(Tool*)&&relocated[0]==&face);
    reset();
    assert(getNativeChoiceStatus(z)==VUE_CHOICE_PENDING);
}
}
int main(){
    checkChoices();
    puts("PASS native choice bindings, conflicts, positions, reallocation, capacity, click recovery and reset");
}
