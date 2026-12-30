#include <cassert>
#include "plugin.cpp"

namespace {
alignas(8) unsigned char image[0xae9000]{};
auto testWorld=image+worldRva;
Tool asphalt{},other{};
void logLine(const char*,...){}
void* observed{};
int draws{};
bool recordDraw(void*,Tool* tool,Tool**,float,float,float,int,bool,bool){
    ++draws;
    observed=tool->texture;
    return true;
}
bool render(Tool& tool){
    return nativeControl::draw(recordDraw,testWorld,&tool,nullptr,0,0,1,0,true,false);
}
void selection(){
    using nativeControl::selectNativeTool;
    auto& selected=*reinterpret_cast<Tool**>(testWorld+0xd4c8);
    auto id=asphalt.name;
    assert(!selectNativeTool(id));
    nativeTools::inAction=true;
    assert(!selectNativeTool(nullptr)&&!selectNativeTool("absent"));
    strcpy_s(other.name,"area_copy");
    assert(nativeTools::addRecord(&other)&&!selectNativeTool(other.name));
    auto bytes=reinterpret_cast<unsigned char*>(&asphalt);
    for(auto offset:{0x48,0x98,0xa0}){
        bytes[offset]=1;
        assert(!selectNativeTool(id));
        bytes[offset]=0;
    }
    alignas(8) unsigned char entry[0x138]{};
    Tool* target=&asphalt;
    auto start=reinterpret_cast<uintptr_t>(entry);
    auto slot=reinterpret_cast<uintptr_t>(&target);
    List requirements{start,start+sizeof entry,start+sizeof entry};
    List targets{slot,slot+sizeof target,slot+sizeof target};
    memcpy(testWorld+0x11818,&requirements,sizeof requirements);
    memcpy(entry+0xc8,&targets,sizeof targets);
    testWorld[0x1450b]=1;
    assert(!selectNativeTool(id));
    testWorld[0x1450b]=0;
    testWorld[0x5c9]=1;
    entry[0x118]=2;
    testWorld[0x5bc]=1;
    assert(!selectNativeTool(id));
    testWorld[0x5bc]=2;
    assert(selectNativeTool(id)&&selected==&asphalt);
    selected=nullptr;
    testWorld[0x1450b]=1;
    float complete=1;
    memcpy(entry+0x120,&complete,sizeof complete);
    assert(selectNativeTool(id)&&selected==&asphalt);
    selected=&other;
    assert(!selectNativeTool(id)&&selected==&other);
    selected=nullptr;
    --targets.end;
    memcpy(entry+0xc8,&targets,sizeof targets);
    assert(!selectNativeTool(id));
    memset(testWorld+0x11818,0,sizeof requirements);
    testWorld[0x1450b]=testWorld[0x5c9]=0;
    nativeTools::inAction=false;
}
void queuedSelection(){
    auto action=[](void*){assert(api.selectNativeTool("road_asphalt"));};
    TsmVanillaUIExtenderItem button{sizeof button,"shortcut","roads",nullptr,nullptr,"gui/a.png",0,1,action,nullptr};
    assert(registry.add(&button,0x105d3,0));
    registry.beginMenu();
    previousConstruction=[](void* root){
        auto& current=*reinterpret_cast<Tool**>(static_cast<unsigned char*>(root)+0xd4c8);
        current=&registry.buttons[0].tool;
        assert(!api.selectNativeTool("road_asphalt"));
        registry.dispatch(current,current,true);
        assert(!current);
    };
    drawConstruction(testWorld);
    assert(*reinterpret_cast<Tool**>(testWorld+0xd4c8)==&asphalt);
    assert(!nativeTools::inAction);
}
void iconsTest(){
    using namespace nativeControl;
    int original{},normal{},alternate{},active{};
    asphalt.texture=&original;
    canvas::textures[0].object=&normal;
    canvas::textures[1].object=&alternate;
    auto& icon=overrides[asphalt.name];
    icon={1,2,[](void* data){return *static_cast<int*>(data);},&active};
    assert(!setNativeToolIcon(asphalt.name,"gui/test.png"));
    assert(!setNativeToolActiveIcon(asphalt.name,"gui/test.png",icon.test,nullptr));
    assert(!setNativeToolActiveIcon(asphalt.name,"gui/test.png",nullptr,nullptr));
    queuedSelection();
    assert(render(asphalt)&&observed==&normal&&asphalt.texture==&original);
    active=1;
    assert(render(asphalt)&&observed==&alternate&&asphalt.texture==&original);
    canvas::textures[1].object=nullptr;
    assert(render(asphalt)&&observed==&normal);
    icon.test=[](void*)->int{throw 1;};
    assert(render(asphalt)&&observed==&normal&&!icon.test);
    icon.test=[](void*){registry.beginMenu();return 1;};
    assert(!render(asphalt)&&draws==4);
    nativeTools::reset();
    assert(render(asphalt)&&observed==&original);
}
void mixedMenu(){
    nativeControl::overrides.clear();
    nativeTools::enabled=true;
    registry=Registry{};
    static int step;
    static Tool mud{"road_mud"},gravel{"road_gravel"};
    static Tool* list[]{&asphalt,&mud,&gravel};
    auto span=[](auto& object){
        auto start=reinterpret_cast<uintptr_t>(&object);
        return List{start,start+sizeof object,start+sizeof object};
    };
    Item item{&asphalt,span(list)};
    NativeCategory roads{};
    strcpy_s(roads.key,"roads");
    roads.items=span(item);
    auto categories=span(roads);
    memcpy(testWorld+0xc968,&categories,sizeof categories);
    auto action=[](void*){
        assert(step++==2&&api.selectNativeTool("road_gravel"));
    };
    TsmVanillaUIExtenderChoice shortcut{"quick","gui/test.png",action,nullptr};
    int add=nativeChoices::record("roads",asphalt.name,shortcut.id,&shortcut,-1);
    int hide=nativeChoices::record("roads",asphalt.name,mud.name,nullptr,0);
    assert(add&&hide);
    registry.pushChoice=[](List*,Tool* const*){assert(false);}; // One in, one out.
    previousFinish=[](void*){};
    finishMenu(testWorld);
    assert(api.getNativeChoiceStatus(add)==VUE_CHOICE_APPLIED);
    assert(api.getNativeChoiceStatus(hide)==VUE_CHOICE_APPLIED);
    assert(!api.hasNativeTool("road_mud")&&!api.hasNativeTool("quick"));
    assert(api.hasNativeTool("road_gravel")&&list[1]==&gravel&&registry.nativeChoice(list[2]));
    nativeTools::listeners[0]={"observer",
        [](void*){assert(step++==0&&!api.selectNativeTool("road_gravel"));},
        [](void*){assert(step++==3&&api.isNativeToolActive("road_gravel"));},nullptr};
    nativeTools::count=1;
    originalDraw=reinterpret_cast<void*>(+[](void* world,Tool* tool,Tool**,float,float,float,int,bool,bool){
        *reinterpret_cast<Tool**>(static_cast<unsigned char*>(world)+0xd4c8)=tool;
        return true;
    });
    previousConstruction=[](void* world){
        assert(step++==1);
        assert(!drawItem(world,list[2],nullptr,0,0,1,0,true,false));
    };
    drawConstruction(testWorld);
    assert(step==4&&!nativeTools::inAction);
    republic.change(false);
    assert(!api.hasNativeTool("road_gravel")&&api.getNativeChoiceStatus(add)==VUE_CHOICE_PENDING);
}
}
int main(){
    TsmHost stub{};
    stub.exeBase=image;
    stub.log=logLine;
    stub.readablePtr=[](const void*,size_t){return 1;};
    host=&stub;
    strcpy_s(asphalt.name,"road_asphalt");
    assert(nativeTools::addRecord(&asphalt));
    selection();
    iconsTest();
    mixedMenu();
    puts("PASS native road selection, restrictions, conflicts and temporary icons");
}
