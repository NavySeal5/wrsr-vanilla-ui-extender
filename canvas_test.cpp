#include <cassert>
#include <cstdarg>
#include <cstddef>
#include <limits>
#include <string>
#include "plugin.cpp"

namespace {
using canvas::Byte;
// The frames of the released header, before the canvas pointer.
struct OldPlaceFrame {
    unsigned structSize;
    int place;
    float x,y,width,height,scale;
    void *manager,*font;
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
};
struct OldBuildingFrame {
    unsigned structSize;
    const char* asset;
    unsigned buildingType;
    float mapX,mapZ,x,y,scale;
    void *context,*window;
    const void* building;
    void *manager,*font;
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    unsigned long long expansionId;
    int (*inClickArea)(const TsmBuildingFrame*,float,float,float,float);
};
#define SAME(Old,New,field) static_assert(offsetof(Old,field)==offsetof(New,field))
SAME(OldPlaceFrame,TsmPlaceFrame,place);SAME(OldPlaceFrame,TsmPlaceFrame,x);SAME(OldPlaceFrame,TsmPlaceFrame,scale);
SAME(OldPlaceFrame,TsmPlaceFrame,manager);SAME(OldPlaceFrame,TsmPlaceFrame,print);
SAME(OldBuildingFrame,TsmBuildingFrame,asset);SAME(OldBuildingFrame,TsmBuildingFrame,x);
SAME(OldBuildingFrame,TsmBuildingFrame,context);SAME(OldBuildingFrame,TsmBuildingFrame,print);
SAME(OldBuildingFrame,TsmBuildingFrame,expansionId);SAME(OldBuildingFrame,TsmBuildingFrame,inClickArea);
static_assert(sizeof(OldPlaceFrame)==offsetof(TsmPlaceFrame,canvas));
static_assert(sizeof(OldBuildingFrame)==offsetof(TsmBuildingFrame,canvas));
// Registration structures of 1.15 must not grow.
static_assert(sizeof(TsmBuildingSection)==56&&sizeof(TsmBuildingAction)==56&&sizeof(TsmPlaceTab)==48);

unsigned char image[0xae9000],window[0x6c5],site[0x608],def[0x36c];
Byte* screenPanel=image+0xa08070;
struct Object {void** table;int loads;};
void* slots[15];
Object white{slots,0},buttonArt{slots,0};
void* bound{};
struct Record {
    PanelState geometry;
    float rotation,tint[4],centre[3],white,uv[4],clipTop,clipBottom;
    void* texture;
};
Record records[64];
int draws{},takes{},begins{},ends{},faultDraw{};
bool failRestore;
bool down{};
Point3 pointerAt{};
void draw(void* p,float u0,float v0,float u1,float v1,float angle,bool enabled){
    assert(p==screenPanel&&angle==0&&enabled);
    if(faultDraw){faultDraw=0;RaiseException(0xe0000001,0,0,nullptr);}
    assert(draws<64);
    auto& r=records[draws++];
    memcpy(&r.geometry,screenPanel+0x288,sizeof r.geometry);
    memcpy(r.centre,screenPanel+0x29c,12);
    memcpy(&r.rotation,screenPanel+0x2a8,4);
    memcpy(r.tint,screenPanel+0x2ac,16);
    memcpy(&r.white,screenPanel+0x2bc,4);
    memcpy(&r.clipTop,screenPanel+0x6740,4);
    memcpy(&r.clipBottom,screenPanel+0x6744,4);
    r.uv[0]=u0;r.uv[1]=v0;r.uv[2]=u1;r.uv[3]=v1;
    r.texture=bound;
}
std::wstring label;
float labelX,labelY;
unsigned labelColor;
int centred,lefts;
void record(float x,float y,unsigned color,va_list args){
    labelX=x;labelY=y;labelColor=color;
    label=va_arg(args,const wchar_t*);
    bound=nullptr; // Text binds the font texture.
}
void centre(void*,void*,float x,float y,unsigned color,const wchar_t* format,...){
    va_list args;va_start(args,format);record(x,y,color,args);va_end(args);++centred;
}
void left(void*,void*,float x,float y,unsigned color,const wchar_t* format,...){
    va_list args;va_start(args,format);record(x,y,color,args);va_end(args);++lefts;
}
void logLine(const char*,...){}
LONG faultFilter(const char*,void*){return EXCEPTION_EXECUTE_HANDLER;}
template<class Fn> void set(Chain& chain,Fn fn){
    chain.last=reinterpret_cast<void*>(fn);
    chain.slot=&chain.last;
}
void setFloat(size_t offset,float v){memcpy(screenPanel+offset,&v,4);}
void clip(float top,float bottom,float offset){
    setFloat(0x6740,top);setFloat(0x6744,bottom);setFloat(0x674c,offset);setFloat(0x673c,1);
}
void connect(){
    slots[2]=reinterpret_cast<void*>(+[](void* texture,const char*,int,int,unsigned,int){++static_cast<Object*>(texture)->loads;return 0;});
    slots[14]=reinterpret_cast<void*>(+[](void* texture,int stage,void* device){
        if(failRestore&&texture==&white&&bound==&buttonArt)RaiseException(0xe0000002,0,0,nullptr);
        assert(!stage&&device==site);bound=texture;
    });
    canvas::drawing=1;
    set(canvas::drawImport,draw);
    set(canvas::beginImport,+[](void* p,const char* name,bool batch){assert(p==screenPanel&&!name&&!batch);++begins;});
    set(canvas::endImport,+[](void* p){assert(p==screenPanel);++ends;});
    set(canvas::rotationImport,+[](float* out,const float* in){
        float x=in[0],z=in[2];out[0]=0;out[1]=std::atan2(x,z);out[2]=0;
    });
    set(canvas::takeImport,+[](void* input){
        assert(input==image+0xa9ec50);++takes;
        bool result=down;down=false;return result;
    });
    auto point=+[](void*,Point3* p){*p=pointerAt;return p;};
    set(canvas::mouseImport,point);
    set(building::pointer,point);
    set(canvas::centreImport,centre);
    *reinterpret_cast<int*>(image+0x9e0374)=1920;
    *reinterpret_cast<void**>(image+0xa2abe8)=&white;
    *reinterpret_cast<void**>(image+0xa34dc8)=site;
    *reinterpret_cast<void**>(image+worldRva+0xb058)=&buttonArt;
    *reinterpret_cast<void**>(image+0x9df338)=site;
    *reinterpret_cast<decltype(&left)*>(image+0x8b1920)=left;
    *reinterpret_cast<float*>(image+0x9dc08c)=1;
}
Byte pattern[0x38];
void reset(){
    for(int i=0;i<0x38;++i)pattern[i]=Byte(i+1);
    memcpy(screenPanel+0x288,pattern,sizeof pattern);
    draws=takes=centred=lefts=0;
    clip(0,1000,0);
}
bool restored(){return !memcmp(screenPanel+0x288,pattern,sizeof pattern);}
bool close(float a,float b){return std::fabs(a-b)<.001f;}

const TsmCanvas* section(canvas::Canvas& tools){
    window[0x20]=1;
    return canvas::make(tools,canvas::Section,1,window);
}
void testDrawing(){
    canvas::Canvas tools{};
    auto c=section(tools);
    assert(c&&c->structSize==sizeof(TsmCanvas)&&c->scale==1);
    reset();
    c->fillRect(c,10,20,30,40,0x80ff4020);
    assert(draws==1&&restored());
    auto& r=records[0];
    assert(r.geometry.w==30&&r.geometry.h==40&&r.geometry.position.x==25&&r.geometry.position.y==40);
    assert(close(r.tint[0],1)&&close(r.tint[1],0x40/255.f)&&close(r.tint[2],0x20/255.f)&&close(r.tint[3],0x80/255.f));
    assert(!r.centre[0]&&!r.centre[1]&&!r.centre[2]&&!r.white&&!r.rotation);
    assert(r.texture==&white&&r.uv[0]==.5f&&r.uv[3]==.5f&&bound==&white);
    c->line(c,0,0,10,0,2,0xffffffff);
    assert(draws==2&&restored()&&records[1].geometry.w==2&&records[1].geometry.h==12);
    assert(records[1].geometry.position.x==5&&close(records[1].rotation,std::atan2(1.f,0.f)));
    puts("PASS fill and line geometry, colour order and state restore");

    reset();faultDraw=1;
    c->fillRect(c,0,0,5,5,~0u);
    assert(!draws&&restored());
    faultDraw=1;c->line(c,0,0,5,5,1,~0u);assert(!draws&&restored());
    faultDraw=1;down=true;pointerAt={5,5,0};
    assert(!c->button(c,0,0,10,10,L"A")&&restored()&&!takes);
    c->fillRect(c,0,0,5,5,~0u);assert(draws==1);
    down=false;
    puts("PASS state restore after a fault");

    reset();
    constexpr float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
    pointerAt={5,5,0};down=true;
    for(float bad:{nan,inf,-inf}){
        c->fillRect(c,bad,0,5,5,~0u);c->fillRect(c,0,0,bad,5,~0u);
        c->line(c,0,0,bad,5,1,~0u);c->line(c,0,0,5,5,bad,~0u);
        assert(!c->hover(c,0,0,10,bad)&&!c->press(c,bad,0,10,10)&&!c->button(c,0,bad,10,10,L"A"));
    }
    for(float size:{0.f,-1.f}){
        c->fillRect(c,0,0,size,5,~0u);c->line(c,0,0,5,5,size,~0u);
        assert(!c->press(c,0,0,size,10)&&!c->button(c,0,0,10,size,L"A"));
    }
    c->line(c,3,3,3,3,1,~0u);
    assert(!c->button(c,0,0,10,10,nullptr));
    for(int handle:{-1,0,1,INT_MAX,INT_MIN})c->image(c,handle,0,0,5,5,~0u);
    c->tooltip(c,nullptr);
    TsmCanvas copy=*c;
    copy.fillRect(&copy,0,0,5,5,~0u);
    assert(!copy.press(&copy,0,0,10,10));
    c->fillRect(nullptr,0,0,5,5,~0u);
    assert(!draws&&!takes&&restored()&&down);
    canvas::Canvas other{};
    assert(!canvas::make(other,canvas::Section,0,window)&&!canvas::make(other,canvas::Section,nan,window));
    down=false;
    puts("PASS invalid input draws nothing and keeps the press");
}
void testInput(){
    canvas::Canvas tools{};
    auto c=section(tools);
    reset();
    pointerAt={5,5,0};down=true;
    assert(!c->press(c,20,20,10,10)&&!takes&&down); // Not hovered: keep the press.
    assert(c->press(c,0,0,10,10)==1&&takes==1);
    assert(!c->press(c,0,0,10,10));
    down=true;
    assert(c->button(c,0,0,10,10,L"One")==1&&!c->button(c,0,0,10,10,L"Two")&&!c->press(c,0,0,10,10));
    puts("PASS one press operates one control");

    clip(0,1000,-100); // Drawn 100 pixels above the layout position.
    pointerAt={5,105,0};
    assert(!c->hover(c,0,100,10,10));
    assert(c->hover(c,0,200,10,10));
    clip(110,120,-100);
    assert(!c->hover(c,0,200,10,10));
    down=true;
    assert(!c->press(c,0,200,10,10)&&down);
    clip(0,1000,0);
    window[0x20]=0;
    pointerAt={5,5,0};
    assert(!c->hover(c,0,0,10,10)&&!c->press(c,0,0,10,10)&&down);
    window[0x20]=1;
    puts("PASS scrolled, clipped and inactive sections");

    canvas::Canvas tabTools{};
    auto t=canvas::make(tabTools,canvas::Tab,1,nullptr);
    clip(500,600,-100); // Tabs use the raw pointer.
    assert(t->hover(t,0,0,10,10)&&!t->hover(t,5.1f,0,10,10)&&!t->hover(t,0,0,5,10));
    image[worldRva+0xff3]=1;
    assert(!t->hover(t,0,0,10,10)&&!t->press(t,0,0,10,10)&&down);
    image[worldRva+0xff3]=0;
    assert(t->press(t,0,0,10,10)&&!down);
    clip(0,1000,0);
    puts("PASS tab pointer and blocked tab");
}
void testButton(){
    canvas::Canvas tools{};
    auto c=section(tools);
    reset();
    pointerAt={500,500,0};
    assert(!c->button(c,10,20,100,32,L"Build"));
    assert(draws==1&&records[0].texture==&buttonArt&&records[0].uv[0]==0&&records[0].uv[2]==1);
    assert(records[0].tint[0]==1&&records[0].tint[1]==1&&records[0].tint[2]==1&&close(records[0].tint[3],0xd1/255.f));
    assert(label==L"Build"&&labelX==60-960&&labelY==25&&labelColor==0xff990000&&centred==1&&!lefts);
    assert(bound==&white&&restored()&&!takes);
    pointerAt={20,30,0};
    assert(!c->button(c,10,20,100,32,L"Build")&&records[1].tint[3]==1&&takes==1);
    canvas::centreImport.slot=nullptr;
    c->button(c,10,20,100,32,L"Left");
    assert(lefts==1&&labelX==18);
    set(canvas::centreImport,centre);
    *reinterpret_cast<void**>(image+worldRva+0xb058)=nullptr;
    down=true;reset();
    assert(!c->button(c,10,20,100,32,L"No art")&&!draws&&!takes&&restored());
    *reinterpret_cast<void**>(image+worldRva+0xb058)=&buttonArt;
    down=false;
    puts("PASS button art, tint, label and missing art");

    auto buffer=reinterpret_cast<wchar_t*>(image+worldRva+0xd640);
    buffer[0x800]=L'#';
    c->tooltip(c,L"Short");
    assert(!wcscmp(buffer,L"Short"));
    static std::wstring longText(3000,L'x');
    c->tooltip(c,longText.c_str());
    assert(wcslen(buffer)==0x7ff&&buffer[0x800]==L'#');
    puts("PASS tooltip copy and truncation");
}
void testMissing(){
    canvas::Canvas tools{};
    auto c=section(tools);
    reset();pointerAt={5,5,0};down=true;
    canvas::takeImport.slot=nullptr;
    assert(!c->press(c,0,0,10,10));
    canvas::mouseImport.slot=nullptr;
    canvas::Canvas tabTools{};
    auto t=canvas::make(tabTools,canvas::Tab,1,nullptr);
    assert(!t->hover(t,0,0,10,10));
    canvas::rotationImport.slot=nullptr;
    c->line(c,0,0,5,5,1,~0u);
    canvas::drawImport.slot=nullptr;
    c->fillRect(c,0,0,5,5,~0u);
    assert(!draws&&restored());
    connect();
    *reinterpret_cast<void**>(image+0xa2abe8)=nullptr;
    c->fillRect(c,0,0,5,5,~0u);
    assert(!draws&&!canvas::pass(100,[](void*){assert(false);},nullptr));
    connect();
    // An unknown game keeps the drawing tools off and the frames empty.
    canvas::drawing=0;
    canvas::Canvas none{};
    assert(!canvas::bindDrawing()&&!canvas::make(none,canvas::Section,1,window)&&!canvas::makeMap(none,1));
    c->fillRect(c,0,0,5,5,~0u);
    assert(!draws);
    connect();
    down=false;
    puts("PASS missing bindings and textures");
}
void testPass(){
    reset();
    setFloat(0x6730,100);setFloat(0x6734,100);setFloat(0x673c,2);
    Byte before[16];memcpy(before,screenPanel+0x6740,16);
    begins=ends=0;
    static canvas::Canvas tools{};
    assert(canvas::makeMap(tools,1.5f)&&tools.scale==1.5f);
    tools.fillRect(&tools,0,0,5,5,~0u);
    canvas::rawLine(0,0,5,5,1,~0u);
    assert(!draws); // Map drawing needs a pass.
    int token{};
    assert(canvas::pass(800,[](void* data){
        auto c=&tools;
        assert(bound==&white&&!canvas::pass(800,[](void*){assert(false);},data));
        canvas::rawLine(200,100,200,300,4,0xff00ff00);
        canvas::rawLine(0,0,0,0,4,~0u);
        canvas::rawLine(0,0,10,10,0,~0u);
        c->fillRect(c,100,100,20,20,~0u);
        canvas::rawLine(0,0,10,0,2,~0u);
        pointerAt={5,5,0};down=true;
        assert(!c->hover(c,0,0,10,10)&&!c->press(c,0,0,10,10)&&!c->button(c,0,0,10,10,L"Map")&&down);
        auto buffer=reinterpret_cast<wchar_t*>(image+worldRva+0xd640);
        buffer[0]=0;
        c->tooltip(c,L"Map");
        assert(!buffer[0]&&bound==&white);
        ++*static_cast<int*>(data);
    },&token));
    assert(token==1&&begins==1&&ends==1&&draws==4&&restored()&&!memcmp(before,screenPanel+0x6740,16));
    auto& r=records[0];
    assert(r.geometry.position.x==150&&r.geometry.position.y==150&&r.geometry.w==2&&r.geometry.h==102);
    assert(r.clipTop==-800&&r.clipBottom==1600&&!r.white&&r.texture==&white);
    begins=ends=0;reset();setFloat(0x673c,2);memcpy(before,screenPanel+0x6740,16);
    assert(!canvas::pass(800,[](void*){
        canvas::rawLine(0,0,5,5,1,~0u);
        RaiseException(0xe0000001,0,0,nullptr);
    },nullptr));
    assert(begins==1&&ends==1&&restored()&&!memcmp(before,screenPanel+0x6740,16)&&!canvas::active.on);
    assert(!canvas::pass(0,[](void*){},nullptr)&&!canvas::pass(800,nullptr,nullptr));
    assert(!canvas::pass(std::numeric_limits<float>::quiet_NaN(),[](void*){},nullptr));
    down=false;
    puts("PASS own pass, zoom, open clip, fault and restore");
}
std::wstring beside(const wchar_t* name){
    wchar_t file[MAX_PATH]{};
    GetModuleFileNameW(nullptr,file,MAX_PATH);
    *wcsrchr(file,L'\\')=0;
    return std::wstring(file)+L'\\'+name;
}
void testLayerRecovery(){
    canvas::textureCount=1;
    canvas::textures[0].object=&buttonArt;
    mapLayer::view.scale=1;
    mapLayer::view.width=1280;
    mapLayer::view.height=720;
    for(int i:{0,5,10,15})mapLayer::view.projection[i]=mapLayer::view.view[i]=1;
    mapLayer::viewValid=true;
    mapLayer::count=2;
    for(int i=0;i<2;++i)mapLayer::layers[i].phase=VUE_MAP_BELOW_UI;
    static bool button;
    mapLayer::layers[0].draw=[](const TsmMapFrame* f,void*){
        auto c=f->canvas;
        if(button)c->button(c,0,0,20,20,L"Map");
        else c->image(c,1,1,1,20,20,~0u);
    };
    mapLayer::layers[1].draw=[](const TsmMapFrame* f,void*){
        const TsmMapLine line{0,0,0,.7f,0,0,2,~0u};
        f->lines(f,&line,1);
    };
    for(bool useButton:{false,true}){
        button=useButton;
        for(int fault:{1,0}){
            reset();faultDraw=fault;
            Byte clipState[16];memcpy(clipState,screenPanel+0x6740,16);
            mapLayer::phase(VUE_MAP_BELOW_UI);
            assert(draws==2-fault&&records[draws-1].texture==&white);
            assert(!mapLayer::passFailed&&restored()&&!memcmp(clipState,screenPanel+0x6740,16));
        }
    }
    reset();faultDraw=1;failRestore=true;
    int ended=ends;
    mapLayer::phase(VUE_MAP_BELOW_UI);
    assert(mapLayer::passFailed&&!draws&&restored()&&ends==ended+1&&!canvas::active.on);
    mapLayer::phase(VUE_MAP_BELOW_UI);
    assert(ends==ended+1);
    failRestore=false;
    mapLayer::passFailed=false;mapLayer::count=0;mapLayer::viewValid=false;
    canvas::textureCount=0;canvas::textures[0]={};
    puts("PASS failed image and button draws restore white for the next layer or stop a failed pass");
}
void testTextures(){
    CreateDirectoryW(beside(L"media_soviet").c_str(),nullptr);
    CreateDirectoryW(beside(L"media_soviet\\canvas_test").c_str(),nullptr);
    auto write=[](const std::wstring& path){
        auto file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);
        assert(file!=INVALID_HANDLE_VALUE);
        CloseHandle(file);
    };
    // The public API specifies 256 textures for all plugins together.
    constexpr int expectedLimit=256;
    static char names[expectedLimit+1][32];
    std::wstring files[expectedLimit+1];
    for(int i=0;i<=expectedLimit;++i){
        sprintf_s(names[i],"canvas_test/%d.png",i);
        files[i]=beside(L"media_soviet\\canvas_test\\")+std::to_wstring(i)+L".png";
        write(files[i]);
    }
    using canvas::registerTexture;
    canvas::loaderReady=+[](){return false;};
    assert(!registerTexture(names[0])&&!canvas::textureCount);
    static int hooks{};
    canvas::loaderReady=+[](){++hooks;return true;};
    assert(!registerTexture("canvas_test\\0.png")&&!registerTexture("canvas_test/missing.png"));
    assert(!hooks&&!canvas::textureCount);
    char copy[32];strcpy_s(copy,names[0]);
    assert(registerTexture(copy)==1);
    copy[0]='x';
    assert(registerTexture(names[0])==1&&registerTexture(names[1])==2&&hooks==2);
    canvas::Canvas tools{};
    auto c=section(tools);
    reset();
    c->image(c,1,0,0,5,5,~0u);
    assert(!draws); // Not loaded yet.
    static Object made[expectedLimit];
    static int created{},missing{-1};
    auto create=+[](void* manager,const char* path)->void*{
        assert(manager==image&&!strncmp(path,"canvas_test/",12));
        int n=created++;
        assert(n<expectedLimit);
        if(n==missing)return nullptr;
        made[n]={slots,0};
        return &made[n];
    };
    canvas::loadTextures(image,create);
    assert(created==2&&made[0].loads==1&&!registerTexture(names[2])&&registerTexture(names[1])==2);
    c->image(c,2,10,10,20,30,0xffffffff);
    assert(draws==1&&records[0].texture==&made[1]&&records[0].uv[0]==0&&records[0].uv[3]==1);
    assert(records[0].geometry.position.x==20&&records[0].geometry.position.y==25&&bound==&white&&restored());
    canvas::loadTextures(image,create);
    reset();
    c->image(c,2,0,0,5,5,~0u);
    assert(draws==1&&records[0].texture==&made[3]);
    missing=created+1; // The second image fails on the next reload.
    canvas::loadTextures(image,create);
    reset();
    c->image(c,2,0,0,5,5,~0u);
    assert(!draws);

    // Start a new registration period with the two existing handles.
    canvas::texturesSealed=false;
    for(int i=2;i<expectedLimit;++i)assert(registerTexture(names[i])==i+1);
    assert(!registerTexture(names[expectedLimit])&&registerTexture(names[5])==6);
    created=0;missing=-1;
    canvas::loadTextures(image,create);
    assert(created==expectedLimit&&made[expectedLimit-1].loads==1);
    reset();
    c->image(c,expectedLimit,0,0,5,5,~0u);
    assert(draws==1&&records[0].texture==&made[expectedLimit-1]);
    c->image(c,expectedLimit+1,0,0,5,5,~0u);
    assert(draws==1);
    for(auto& file:files)DeleteFileW(file.c_str());
    RemoveDirectoryW(beside(L"media_soviet\\canvas_test").c_str());
    RemoveDirectoryW(beside(L"media_soviet").c_str());
    puts("PASS texture paths, handle 256, rejection of texture 257, late registration and reload");
}
int seen;
void testFrames(){
    using namespace building;
    reset();
    window[0x20]=1;window[0x6c4]=0;
    *reinterpret_cast<Byte**>(window+0x240)=site;
    *reinterpret_cast<Byte**>(site+0x318)=def;
    *reinterpret_cast<float*>(site+0x604)=1;
    strcpy_s(reinterpret_cast<char*>(def),64,"plant");
    auto world=image+worldRva;
    auto check=+[](const TsmBuildingFrame* f){
        auto c=f->canvas;
        assert(c&&c->structSize==sizeof(TsmCanvas)&&c->scale==f->scale&&f->mapY==12);
        int before=draws;
        c->fillRect(c,f->x,f->y,10,10,~0u);
        assert(draws==before+1);
        ++seen;
    };
    static auto frameCheck=check;
    previous=reinterpret_cast<void*>(+[](void*,Byte*,const float*,float*){});
    toggle=+[](void*,void*,float,float,bool,float){return false;};
    boundary=+[](void*,float*){};
    TsmBuildingSection s{sizeof s,"tools",L"Tools",0,
        [](const TsmBuildingFrame* f,void*){frameCheck(f);return 1;},
        [](const TsmBuildingFrame* f,void*){frameCheck(f);return 20.f;},nullptr};
    assert(add(&s));
    *reinterpret_cast<float*>(site+0x354)=12;
    float x=100,y=0;
    layout(world,window,&x,&y);
    assert(seen==2&&y==50);
    puts("PASS canvas in section visible and draw callbacks");

    seen=0;
    TsmBuildingAction a{sizeof a,"tool",L"Tool",0,
        [](const TsmBuildingFrame* f,void*){frameCheck(f);return 1;},
        [](const TsmBuildingFrame* f,void*){frameCheck(f);},nullptr};
    assert(buildingActions::add(&a));
    buildingActions::buttons[0].texture=&buttonArt;
    set(mousePosition,+[](void*,Point3* p){return p;});
    set(placeCollision,+[](void*,Point3*,float,float){return true;});
    set(placeConsume,+[](void*){return true;});
    set(panelDraw,draw);
    float row[3]{100,50,32};
    buildingActions::render(world,window,0,row);
    assert(seen==2&&!wcscmp(reinterpret_cast<wchar_t*>(world+0xd640),L"Tool"));
    puts("PASS canvas in building action visible and click callbacks");

    TsmPlaceFrame f{};
    f.structSize=sizeof f;f.scale=.8f;
    seen=0;
    canvas::drawTab(f,[](const TsmPlaceFrame* p,void* data){
        auto c=p->canvas;
        assert(c&&c->scale==.8f&&data==&seen);
        int before=draws;
        c->fillRect(c,0,0,10,10,~0u);
        assert(draws==before+1);
        ++seen;
    },&seen);
    assert(seen==1&&!f.canvas);
    canvas::drawing=-1;
    canvas::drawTab(f,[](const TsmPlaceFrame* p,void*){assert(!p->canvas);++seen;},nullptr);
    float column=100,line=200;
    canvas::Canvas tools{};
    TsmBuildingFrame unbound{};
    assert(seen==2&&makeFrame(unbound,world,window,&column,&line,&tools)&&!unbound.canvas);
    canvas::drawing=1;
    puts("PASS canvas in tabs and empty canvas without drawing");
}
}
int main(){
    TsmHost stub{};
    stub.exeBase=image;
    stub.log=logLine;
    stub.faultFilter=faultFilter;
    stub.readablePtr=[](const void*,size_t){return 1;};
    host=&stub;
    connect();
    testDrawing();
    testInput();
    testButton();
    testMissing();
    testPass();
    testLayerRecovery();
    testTextures();
    testFrames();
}
