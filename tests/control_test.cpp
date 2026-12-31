#include <cassert>
#include "plugin.cpp"

namespace {
alignas(8) unsigned char image[0xae9000]{};
auto testWorld=image+worldRva;
Tool asphalt{},other{};
int warnings{},readChecks{};
char message[1024]{};
void logLine(const char* fmt,...){
    va_list args;
    va_start(args,fmt);
    vsnprintf(message,sizeof message,fmt,args);
    va_end(args);
    ++warnings;
}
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
void reloadedIcon(){
    nativeControl::checkTextures=true;
    Tool edit{"editpaths"};
    strcpy_s(edit.icon,"editor/tool_edit_paths.png");
    uintptr_t stale=0xbf148a9300000000;
    edit.texture=&stale;
    registry.beginMenu();
    int start=draws;
    assert(render(edit)&&draws==start+1&&!observed&&!edit.texture);
    assert(strstr(message,"invalid tool texture")&&strstr(message,"editpaths"));
    void* methods[15]{};
    methods[14]=reinterpret_cast<void*>(recordDraw);
    auto table=methods;
    edit.texture=&table;
    assert(render(edit)&&observed==&table&&edit.texture==&table);
    edit.flags[0]=1;
    auto& panel=*reinterpret_cast<void**>(testWorld+0xb058);
    panel=&stale;
    registry.beginMenu();
    assert(!render(edit)&&draws==start+2&&edit.texture==&table&&panel==&stale);
    assert(strstr(message,"invalid panel texture"));
    panel=&table;
    assert(render(edit)&&observed==&table);
    edit.texture=&stale;
    edit.icon[0]=0;
    assert(!render(edit)&&draws==start+3&&edit.texture==&stale);
    assert(!nativeControl::canBind(nullptr));
    methods[14]=&stale;
    assert(!nativeControl::canBind(&table));
    panel=nullptr;
    puts("PASS stale tool texture reload, panel failure, valid method and missing path");
}
void texturePageChecks(){
    nativeTools::count=0;
    nativeControl::checkTextures=true;
    engine=image;
    static auto textures=static_cast<uintptr_t*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    assert(textures);
    auto table=reinterpret_cast<uintptr_t>(engine+0x188c58);
    textures[0]=textures[1]=table;
    auto& method=*reinterpret_cast<uintptr_t*>(table+0x70);
    method=reinterpret_cast<uintptr_t>(engine+0x18b70);
    static int pass;
    previousConstruction=[](void*){
        using nativeControl::canBind;
        const int before=readChecks;
        if(++pass==2){
            // A new draw must query the page before reading either texture.
            assert(!canBind(textures)&&readChecks==before+1);
            return;
        }
        assert(canBind(textures)&&canBind(textures+1)&&readChecks==before+1);
        auto saved=textures[1];
        textures[1]=0;
        assert(!canBind(textures+1));
        textures[1]=saved;
        auto& slot=*reinterpret_cast<uintptr_t*>(saved+0x70);
        slot=0;
        assert(!canBind(textures));
        slot=reinterpret_cast<uintptr_t>(engine+0x18b70);
        assert(canBind(textures)&&readChecks==before+1);
        registry.beginMenu();
        assert(canBind(textures)&&readChecks==before+2);
    };
    drawConstruction(testWorld);
    DWORD old{};
    assert(VirtualProtect(textures,4096,PAGE_READWRITE|PAGE_GUARD,&old));
    drawConstruction(testWorld);
    assert(VirtualProtect(textures,4096,PAGE_READWRITE,&old)&&(old&PAGE_GUARD));
    drawConstruction(testWorld);
    int before=readChecks;
    assert(nativeControl::canBind(textures)&&readChecks==before+1&&pass==3);
    assert(VirtualFree(textures,0,MEM_RELEASE));
    engine=nullptr;
    puts("PASS one page query per draw, live icon and method changes, menu reset and protected page");
}
void networkParts(){
    using preview::Part;
    static int transfers;
    static unsigned char flag;
    auto otherMod=+[](void* context,unsigned char clear){
        assert(context==testWorld);
        flag=clear;
        ++transfers;
    };
    auto site=image+0x3360bf;
    memcpy(site-2,"\x33\xd2\xe8\0\0\0\0\x33\xd2\x49\x8b\xce\xe8",13);
    auto target=int32_t(reinterpret_cast<intptr_t>(otherMod)-reinterpret_cast<intptr_t>(site+5));
    memcpy(site+1,&target,4);
    memcpy(image+0x5abebe,"\x48\x2b\x0d\x53\x51\x43\x00",7);
    memcpy(image+0x5ac384,"\x48\x2b\x0d\x1d\x4d\x43\x00",7);
    memcpy(image+0x5b3d4c,"\x48\x8b\x84\x38\xc0\x00\x00\x00\x48\x8b\x98\x90\x01\x00\x00",15);
    for(auto at:{0x3360bd,0x3360bf,0x3360c4,0x5abebe,0x5ac384,0x5b3d4c}){
        image[at]^=1;
        assert(!preview::route()&&!preview::previous&&!memcmp(site+1,&target,4));
        image[at]^=1;
    }
    assert(preview::route()&&preview::previous==otherMod);
    preview::Transfer wrapper{};
    memcpy(&wrapper,image+0xaa0006,sizeof wrapper);
    assert(wrapper==preview::transfer);
    auto& parts=*reinterpret_cast<List*>(image+preview::partsRva);
    auto& shadows=*reinterpret_cast<List*>(image+preview::shadowsRva);
    auto& selected=*reinterpret_cast<Tool**>(testWorld+0xd4c8);
    char asset[128]="DLC3_coal_processing";
    Tool tool{"coal_processing"};
    auto definition=asset;
    memcpy(reinterpret_cast<unsigned char*>(&tool)+0x48,&definition,sizeof definition);
    selected=&tool;
    unsigned char data[0x228]{};
    uintptr_t bounds[]{reinterpret_cast<uintptr_t>(data),reinterpret_cast<uintptr_t>(data+sizeof data)};
    struct Mesh {unsigned char padding[0x190]; uintptr_t material;};
    Mesh good{{},reinterpret_cast<uintptr_t>(bounds)},bad{{},0x3f800000b3000000};
    Part entries[13]{},shadowEntries[4]{};
    for(size_t i=0;i<std::size(entries);++i){
        entries[i].mesh=reinterpret_cast<uintptr_t>(i==10||i==11?&bad:&good);
        entries[i].colour=i<10?-1:0;
        entries[i].node[0]=static_cast<unsigned char>(i);
    }
    entries[12].tint[3]=0.5f;
    memcpy(shadowEntries,entries+9,sizeof shadowEntries);
    auto span=[](auto& values){
        auto p=reinterpret_cast<uintptr_t>(&values);
        return List{p,p+sizeof values,p+sizeof values};
    };
    parts=span(entries);
    shadows=span(shadowEntries);
    int start=warnings;
    republic.inRepublic=false;
    wrapper(testWorld,0);
    assert(transfers==1&&parts.end==parts.limit);
    republic.inRepublic=true;
    wrapper(testWorld,1);
    assert(transfers==2&&flag==1&&parts.end==parts.limit);
    wrapper(testWorld,0);
    assert(transfers==3&&!flag&&warnings==start+1);
    assert(strstr(message,"building=DLC3_coal_processing")&&strstr(message,"index=10"));
    assert(parts.end==parts.begin+11*sizeof(Part)&&parts.limit==span(entries).limit);
    assert(shadows.end==shadows.begin+2*sizeof(Part)&&shadows.limit==span(shadowEntries).limit);
    assert(entries[9].node[0]==9&&!memcmp(entries+10,entries+12,sizeof(Part)));
    assert(shadowEntries[0].node[0]==9&&!memcmp(shadowEntries+1,entries+12,sizeof(Part)));
    assert(bad.material==0x3f800000b3000000&&selected==&tool);
    // Reuse a mesh address in the next frame. Ignore a malformed list.
    parts=span(entries);
    --parts.end;
    preview::transfer(testWorld,0);
    assert(parts.end==parts.limit-1);
    parts=span(entries);
    bad.material=good.material;
    preview::transfer(testWorld,0);
    assert(parts.end==parts.limit);
    bad.material=0;
    entries[11].colour=-1;
    preview::transfer(testWorld,0);
    assert(parts.end==parts.limit&&warnings==start+1);
    entries[11].colour=0;
    registry.beginMenu();
    preview::transfer(testWorld,0);
    assert(parts.end==parts.limit-sizeof(Part)&&warnings==start+2&&transfers==7);
    for(auto& part:entries)part.colour=0;
    ++bounds[1];
    preview::transfer(testWorld,0);
    assert(parts.begin==parts.end&&shadows.begin==shadows.end&&transfers==8);
    // Two meshes alternate. Recheck both on the next transfer, even if the
    // addresses stay the same and only the material pointer changes.
    --bounds[1];
    bad.material=good.material;
    for(size_t i=0;i<std::size(entries);++i)
        entries[i].mesh=reinterpret_cast<uintptr_t>(i%2?&bad:&good);
    parts=span(entries);
    int before=readChecks;
    preview::transfer(testWorld,0);
    assert(parts.end==parts.limit&&readChecks==before+6);
    bad.material=0;
    before=readChecks;
    preview::transfer(testWorld,0);
    assert(parts.end==parts.begin+7*sizeof(Part)&&readChecks==before+4);
    for(int i=0;i<7;++i)assert(entries[i].mesh==reinterpret_cast<uintptr_t>(&good));
    // Eviction must only add checks. Include a null mesh in the first slot.
    Mesh distinct[10]{};
    entries[0].mesh=0;
    for(int i=0;i<10;++i){
        distinct[i].material=good.material;
        entries[i+1].mesh=reinterpret_cast<uintptr_t>(&distinct[i]);
    }
    entries[11].mesh=entries[1].mesh;
    entries[12].mesh=0;
    parts=span(entries);
    preview::transfer(testWorld,0);
    assert(parts.end==parts.begin+11*sizeof(Part)&&entries[0].mesh==entries[10].mesh);
    parts=shadows={};
    selected=nullptr;
    puts("PASS invalid network materials, matching shadows, frame reuse and transfer chain");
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
    stub.allocNear=[](unsigned char*,size_t){return image+0xaa0000;};
    stub.readablePtr=[](const void* at,size_t size){
        ++readChecks;
        MEMORY_BASIC_INFORMATION region{};
        return int(VirtualQuery(at,&region,sizeof region)&&region.State==MEM_COMMIT&&
                   !(region.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&size<=region.RegionSize);
    };
    host=&stub;
    strcpy_s(asphalt.name,"road_asphalt");
    assert(nativeTools::addRecord(&asphalt));
    selection();
    iconsTest();
    mixedMenu();
    puts("PASS native road selection, restrictions, conflicts and temporary icons");
    reloadedIcon();
    texturePageChecks();
    networkParts();
}
