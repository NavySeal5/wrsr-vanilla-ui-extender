#include <cassert>
#include <cstdio>
#include "construction/menu.h"

namespace {
using namespace menu;
Registry registry;
struct Host {
    bool readablePtr(const void* ptr,size_t){return ptr!=nullptr;}
} stub;
auto host=&stub;
bool readField(uintptr_t at,void* out,size_t size){
    if(!at)return false;
    memcpy(out,reinterpret_cast<void*>(at),size);
    return true;
}
template<class T,size_t N> List list(T (&data)[N],size_t n){
    assert(n<=N);
    auto at=reinterpret_cast<uintptr_t>(data);
    return {at,at+n*sizeof(T),at+sizeof data};
}
NativeCategory testCategories[128]{};
size_t testCount;
bool categoryList(void*,List& result){
    result=list(testCategories,testCount);
    return testCount!=0;
}
#include "construction/results.inl"
using namespace menuResults;
Tool original{"original"},other{"other"};
Item items[128]{};
Tool* options[3]{};
int titles[3]{waterTitle},ends[3]{};
void setup(size_t n=1){
    reset();
    registry.beginMenu();
    testCount=1;
    auto& c=testCategories[0];
    c={};
    strcpy_s(c.key,"water");
    for(auto& item:items)item={&original};
    c.items=list(items,n);
    c.titles=list(titles,1);
    ends[0]=int(n);
    c.ends=list(ends,1);
}
template<class T> void push(List* records,T* value){
    assert(records->end+sizeof(T)<=records->limit);
    memcpy(reinterpret_cast<void*>(records->end),value,sizeof(T));
    records->end+=sizeof(T);
}
int place(){
    auto& c=testCategories[0];
    auto bind=[](Item* item,Tool* tool,int,int){
        options[0]=tool;
        item->tool=tool;
        item->choices=list(options,1);
    };
    return registry.apply(*lookup("water"),c.items,c.titles,c.ends,push<Item>,bind,push<const int>);
}
int hide(){
    auto& c=testCategories[0];
    return registry.hide(*lookup("water"),c.items,c.titles,c.ends,[](Item*){});
}
void buttons(){
    auto click=[](void*){};
    TsmVanillaUIExtenderItem item{sizeof item,"group","water",nullptr,nullptr,"gui/a.png",0,1,click,nullptr};
    TsmVanillaUIExtenderChoice children[]={{"left","gui/b.png",click,nullptr},{"right","gui/c.png",click,nullptr}};
    assert(registry.add(&item,waterTitle,0)&&registry.attach(item.id,children,2,push<Tool* const>));
    assert(getItemStatus("group")==VUE_MENU_PENDING&&getItemStatus("right")==VUE_MENU_PENDING);
    assert(getItemStatus(nullptr)==VUE_MENU_UNKNOWN&&getItemStatus("foreign")==VUE_MENU_UNKNOWN);
    item.id="noSection";assert(registry.add(&item,sewageTitle,0));
    item.id="badGap";assert(registry.add(&item,waterTitle,2));
    item.id="absent";item.category="roads";assert(registry.add(&item,0x105d3,0));
    assert(registry.addHidden("water","original"));
    setup();
    assert(place()==1&&hide()==-2);
    assert(getItemStatus("group")==VUE_MENU_PENDING);
    complete(nullptr);
    for(auto id:{"group","left","right"})assert(getItemStatus(id)==VUE_MENU_PRESENT);
    assert(getItemStatus("noSection")==VUE_MENU_SECTION_MISSING);
    assert(getItemStatus("badGap")==VUE_MENU_POSITION_INVALID);
    assert(getItemStatus("absent")==VUE_MENU_CATEGORY_MISSING);
    assert(getHiddenStatus("water","original")==VUE_MENU_KEPT);
    reset();
    assert(getItemStatus("group")==VUE_MENU_PENDING);
    setup(126);
    assert(place()==-1);
    complete(nullptr);
    for(auto id:{"group","left","right","noSection","badGap"})assert(getItemStatus(id)==VUE_MENU_CATEGORY_FULL);
    setup();
    assert(place()==1&&place()==0);
    options[0]=&other; // The chained builder replaced only the first child.
    complete(nullptr);
    assert(getItemStatus("left")==VUE_MENU_BUILD_FAILED&&getItemStatus("right")==VUE_MENU_PRESENT);
    setup();
    ends[0]=2;
    assert(place()==-1);
    complete(nullptr);
    assert(getItemStatus("group")==VUE_MENU_BUILD_FAILED);
    setup();
    testCount=0;
    complete(nullptr);
    assert(getItemStatus("absent")==VUE_MENU_BUILD_FAILED);
    puts("PASS final button and child identity, section, gap, missing and full categories, invalid lists and resets");
}
void custom(){
    registry={};
    reset();
    TsmVanillaUIExtenderItem item{sizeof item,"button","custom","demo",L"Demo","gui/a.png",0,1,[](void*){},nullptr};
    assert(registry.addCategoryItem(&item,L"Custom"));
    setup();
    strcpy_s(testCategories[0].key,"custom");
    complete(nullptr);
    assert(getItemStatus("button")==VUE_MENU_CONFLICT);
    setup();
    testCount=128;
    complete(nullptr);
    assert(getItemStatus("button")==VUE_MENU_CATEGORY_FULL);
    setup();
    strcpy_s(testCategories[0].key,"custom");
    testCategories[0].title=categoryBase;
    items[0].tool=&registry.buttons[0].tool;
    complete(nullptr);
    assert(getItemStatus("button")==VUE_MENU_PRESENT);
    puts("PASS custom category collision, category list capacity and live custom button");
}
void removals(){
    registry={};
    reset();
    assert(registry.addHidden("water","original")&&registry.addHidden("water","missing"));
    assert(registry.addExclusion("water","123/house")&&registry.addExclusion("water","456/house"));
    assert(getHiddenStatus("water","original")==VUE_MENU_PENDING);
    assert(getBuildingChoiceStatus("water","123/house")==VUE_MENU_PENDING);
    assert(getHiddenStatus("electric","original")==VUE_MENU_UNKNOWN);
    assert(getBuildingChoiceStatus("water",nullptr)==VUE_MENU_UNKNOWN);
    setup(2);
    items[1].tool=&other;
    assert(hide()==1);
    auto filter=[](){
        options[0]=&other;options[1]=&original;
        items[0].choices=list(options,2);
        auto valid=[](uintptr_t,size_t){return true;};
        return registry.filterChoices(*lookup("water"),items[0],valid,valid,
            [](Tool*,char (&id)[128]){strcpy_s(id,"123/house");return true;});
    };
    assert(filter()==1);
    complete(nullptr);
    assert(getHiddenStatus("water","original")==VUE_MENU_HIDDEN);
    assert(getHiddenStatus("water","missing")==VUE_MENU_TARGET_MISSING);
    assert(getBuildingChoiceStatus("water","123/house")==VUE_MENU_HIDDEN);
    assert(getBuildingChoiceStatus("water","456/house")==VUE_MENU_TARGET_MISSING);
    setup();
    assert(hide()==0);
    complete(nullptr);
    assert(getHiddenStatus("water","original")==VUE_MENU_KEPT);
    setup(2);
    assert(hide()==1); // The other copy still exists.
    complete(nullptr);
    assert(getHiddenStatus("water","original")==VUE_MENU_KEPT);
    setup();
    items[0].tool=&other;
    assert(filter()==1);
    auto accessible=[](uintptr_t,size_t){return true;};
    auto malformed=[&](){
        return registry.filterChoices(*lookup("water"),items[0],accessible,accessible,
            [](Tool*,char (&)[128]){assert(false);return false;});
    };
    options[0]=&original; // The one remaining entry does not match the face.
    assert(malformed()==-1);
    items[0].tool=nullptr;
    assert(malformed()==-1);
    items[0].tool=&original;
    options[1]=nullptr;
    items[0].choices=list(options,2);
    assert(malformed()==-1);
    registry.filterFailed(*lookup("water"));
    complete(nullptr);
    assert(getBuildingChoiceStatus("water","123/house")==VUE_MENU_BUILD_FAILED);
    registry.resetMenu();
    assert(getBuildingChoiceStatus("water","123/house")==VUE_MENU_PENDING);
    puts("PASS absent, protected and duplicate native targets, asset identity, partial filter failure and exit");
}
}
int main(){
    buttons();
    custom();
    removals();
}
