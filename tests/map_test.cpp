#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>
#include "plugin.cpp"

namespace {
alignas(4096) unsigned char image[0xae9000];
unsigned char camera[0x108],foreign[16];
void* const mainWorld=image+0xA1EF20;
unsigned char* const site=image+mapLayer::callRva;
std::string trace;
int previousCalls{},passes{},flushes{},logs{};
bool verified=true,bound=true,passOk=true,quiet=false;
struct Drawn {float x1,y1,x2,y2,thickness;unsigned color;};
std::vector<Drawn> drawn;
void (*inPrevious)(void*)=nullptr;

void logLine(const char*,...){++logs;}
long filter(const char*,void*){return EXCEPTION_EXECUTE_HANDLER;}
int readable(const void*,size_t){return 1;}
void** iatSlot(void*,const char*,const char* symbol){
    assert(!strcmp(symbol,"?PrintAllTexts@C3D_FONTMANAGER@@QEAAXPEAD@Z"));
    return reinterpret_cast<void**>(image+mapLayer::flushRva);
}
unsigned char* page(unsigned char* anchor,DWORD protection){
    auto from=reinterpret_cast<uintptr_t>(anchor)&~uintptr_t(0xffff);
    for(uintptr_t step=0x10000;step<0x70000000;step+=0x10000)
        for(auto at:{from+step,from-step})
            if(auto p=VirtualAlloc(reinterpret_cast<void*>(at),4096,MEM_COMMIT|MEM_RESERVE,protection))
                return static_cast<unsigned char*>(p);
    return nullptr;
}
unsigned char* allocNear(unsigned char* anchor,size_t){return page(anchor,PAGE_READWRITE);}
void print(void*,void*,float,float,unsigned,const wchar_t*,...){}
void flush(void* manager,const char* name){
    assert(manager==image+mapLayer::managerRva&&!strcmp(name,"Basic"));
    ++flushes;trace+='f';
}
long long original(void* world){
    ++previousCalls;trace+='|';
    if(inPrevious)inPrevious(world);
    return 0x123456789abcdefLL;
}
bool pass(float height,void(*body)(void*),void* data){
    assert(height==600);
    ++passes;body(data);return passOk;
}
void line(float x1,float y1,float x2,float y2,float thickness,unsigned color){
    if(!quiet)drawn.push_back({x1,y1,x2,y2,thickness,color});
}
bool make(canvas::Canvas& c,float scale){c.structSize=sizeof(TsmCanvas);c.scale=scale;return true;}
void jump(unsigned char* at,const void* to){
    memcpy(at,"\xff\x25\x00\x00\x00\x00",6);
    memcpy(at+6,&to,sizeof to);
}
void call(const void* target){
    DWORD old;
    assert(VirtualProtect(site,5,PAGE_READWRITE,&old));
    auto offset=LONG(static_cast<const unsigned char*>(target)-(site+5));
    site[0]=0xe8;memcpy(site+1,&offset,sizeof offset);
}
const unsigned char* target(){
    LONG offset;
    memcpy(&offset,site+1,sizeof offset);
    return site+5+offset;
}
void reset(const void* to){
    using namespace mapLayer;
    count=0;sealed=false;patched=0;passFailed=false;mapLayer::previous=nullptr;flushSlot=nullptr;
    call(to);
}
long long frame(void* world=mainWorld){
    trace.clear();
    auto hooked=reinterpret_cast<mapLayer::DrawCall>(const_cast<unsigned char*>(target()));
    return hooked(world);
}
TsmMapLayer layer(const char* id,int phase,int order,void(*draw)(const TsmMapFrame*,void*),char tag){
    return {sizeof(TsmMapLayer),id,phase,order,nullptr,draw,reinterpret_cast<void*>(uintptr_t(tag))};
}
void mark(const TsmMapFrame*,void* data){trace+=char(reinterpret_cast<uintptr_t>(data));}
int add(const TsmMapLayer& l){return mapLayer::registerLayer(&l);}

void registration(){
    reset(original);
    auto before=std::vector<unsigned char>(site,site+5);
    auto good=layer("b",VUE_MAP_ABOVE_UI,0,mark,'b');
    assert(!mapLayer::registerLayer(nullptr));
    auto bad=good;bad.structSize=sizeof(TsmMapLayer)-1;assert(!add(bad));
    bad=good;bad.id=nullptr;assert(!add(bad));
    bad=good;bad.id="";assert(!add(bad));
    std::string longId(64,'x');
    bad=good;bad.id=longId.c_str();assert(!add(bad));
    bad=good;bad.phase=2;assert(!add(bad));
    bad=good;bad.phase=-1;assert(!add(bad));
    bad=good;bad.draw=nullptr;assert(!add(bad));
    // Rejected layers must not change the game.
    assert(!mapLayer::patched&&!memcmp(site,before.data(),5));
    char id[64]="b";
    good.id=id;
    assert(add(good)&&mapLayer::patched==1&&memcmp(site,before.data(),5));
    strcpy_s(id,"changed");
    assert(!strcmp(mapLayer::layers[0].id,"b"));
    const int beforeDuplicate=logs;
    assert(!add(layer("b",VUE_MAP_BELOW_UI,5,mark,'x')));
    assert(logs==beforeDuplicate+1);
    longId.pop_back();
    assert(add(layer(longId.c_str(),VUE_MAP_ABOVE_UI,9,mark,'z')));
    assert(logs==beforeDuplicate+1);
    verboseLogging=true;
    assert(add(layer("a",VUE_MAP_ABOVE_UI,0,mark,'a')));
    verboseLogging=false;
    assert(logs==beforeDuplicate+2);
    puts("PASS map registration logs rejections by default and successes only on request");
    assert(add(layer("late_order",VUE_MAP_BELOW_UI,7,mark,'2')));
    assert(add(layer("early_order",VUE_MAP_BELOW_UI,-7,mark,'1')));
    assert(frame()==0x123456789abcdefLL&&trace=="12|abzf"&&previousCalls==1&&passes==2&&flushes==1);
    assert(!add(layer("after_draw",VUE_MAP_BELOW_UI,0,mark,'x')));
    reset(original);
    char names[33][8];
    for(int i=0;i<33;++i){
        sprintf_s(names[i],"l%d",i);
        assert(add(layer(names[i],VUE_MAP_BELOW_UI,0,mark,'x'))==(i<32));
    }
    puts("PASS registration rules, limit, copied id, order and both phases");
}
void targets(){
    auto accept=[](const void* to){
        reset(to);previousCalls=0;
        assert(add(layer("t",VUE_MAP_BELOW_UI,0,mark,'t')));
        assert(mapLayer::patched==1&&frame()==0x123456789abcdefLL&&trace=="t|"&&previousCalls==1);
    };
    auto reject=[](const void* to,unsigned char opcode=0xe8){
        reset(to);site[0]=opcode;
        unsigned char before[5];memcpy(before,site,5);
        assert(!add(layer("t",VUE_MAP_BELOW_UI,0,mark,'t')));
        assert(!add(layer("u",VUE_MAP_BELOW_UI,0,mark,'u')));
        assert(!mapLayer::count&&mapLayer::patched==-1&&!memcmp(site,before,5));
    };
    DWORD old;
    auto game=image+mapLayer::gameRva;
    assert(VirtualProtect(game,14,PAGE_EXECUTE_READWRITE,&old));
    jump(game,original);
    accept(game);
    accept(original); // Loaded module.
    auto relay=page(image,PAGE_EXECUTE_READWRITE);
    jump(relay,original);
    accept(relay);
    assert(mapLayer::previous==reinterpret_cast<mapLayer::DrawCall>(relay));
    auto toGame=page(image,PAGE_EXECUTE_READWRITE);
    jump(toGame,game);
    accept(toGame);
    reject(image+0x1000); // Other game code.
    reject(original,0x90); // Unknown bytes.
    auto unknown=page(image,PAGE_EXECUTE_READWRITE);
    unknown[0]=0xc3;
    reject(unknown);
    auto intoGame=page(image,PAGE_EXECUTE_READWRITE);
    jump(intoGame,image+0x1000);
    reject(intoGame);
    auto intoUnknown=page(image,PAGE_EXECUTE_READWRITE);
    jump(intoUnknown,unknown);
    reject(intoUnknown);
    auto data=page(image,PAGE_READWRITE);
    jump(data,original);
    reject(data);
    verified=false;reject(original);verified=true;
    bound=false;reject(original);bound=true;
    puts("PASS accepted and rejected call targets, relay, failed verification");
}
void projection(){
    using namespace mapLayer;
    float out[4];
    auto about=[](float a,float b){return std::fabs(a-b)<.01f;};
    static float x,y,x2,y2;
    static int seen;
    seen=0;
    reset(original);
    auto probe=layer("p",VUE_MAP_ABOVE_UI,0,[](const TsmMapFrame* f,void*){
        assert(f->structSize==sizeof *f&&f->phase==VUE_MAP_ABOVE_UI&&f->width==800&&f->height==600);
        assert(f->scale==1&&f->canvas&&f->font&&f->print==print&&f->manager==image+managerRva);
        assert(f->toScreen(f,1,1,1,&x,&y)==1);
        assert(f->toScreen(f,100,0,1,&x2,&y2)==1&&x2>800); // Outside the screen.
        assert(!f->toScreen(f,0,0,-2,&x2,&y2)); // Behind the camera.
        assert(!f->toScreen(f,NAN,0,1,&x2,&y2));
        assert(!f->toScreen(f,0,0,1,nullptr,&y2));
        assert(!f->toScreen(nullptr,0,0,1,&x2,&y2));
        const float inf=std::numeric_limits<float>::infinity();
        const TsmMapLine list[]{
            {0,0,0,1,0,-3,2,1},    // Crosses the camera plane and the right edge.
            {0,0,0,3,0,0,3,2},     // Right edge.
            {0,0,-2,1,0,-3,2,3},   // Behind the camera.
            {-5,0,0,-3,0,0,2,4},   // Left of the screen.
            {NAN,0,0,1,0,0,2,5},
            {0,0,0,inf,0,0,2,6},
            {0,0,0,1,0,0,inf,7},
            {0,0,0,1,0,0,0,8},
            {0,-3,0,0,3,0,4,9},    // Top and bottom edges.
        };
        f->lines(f,list,unsigned(std::size(list)));
        f->lines(f,nullptr,3);
        f->lines(nullptr,list,1);
        ++seen;
    },'p');
    assert(add(probe));
    drawn.clear();
    frame();
    assert(seen==1&&about(x,600)&&about(y,150));
    assert(drawn.size()==3);
    assert(drawn[0].color==1&&about(drawn[0].x1,400)&&about(drawn[0].y1,300)&&about(drawn[0].x2,800)&&about(drawn[0].y2,300));
    assert(drawn[1].color==2&&about(drawn[1].x1,400)&&about(drawn[1].x2,800)&&drawn[1].thickness==3);
    assert(drawn[2].color==9&&about(drawn[2].x1,400)&&about(drawn[2].y1,600)&&about(drawn[2].x2,400)&&about(drawn[2].y2,0));
    // Outside the draw call there is no view.
    TsmMapFrame stale{};
    assert(!toScreen(&stale,1,1,1,&x,&y));
    TsmMapLine one{0,0,0,1,0,0,2,1};
    drawn.clear();lines(&stale,&one,1);
    assert(drawn.empty());
    viewValid=true;
    assert(!project({0,0,-1.5f,0,0,-4,1,1},out));
    assert(project({0,0,0,0,0,-4,1,1},out)&&about(out[0],400)&&about(out[2],400)); // Cut at the near plane.
    viewValid=false;
    puts("PASS projection, near plane, screen edges and nonfinite input");
}
void faults(){
    reset(original);
    static int calls;
    calls=0;
    assert(add(layer("1",VUE_MAP_BELOW_UI,0,mark,'1')));
    assert(add(layer("2",VUE_MAP_BELOW_UI,1,[](const TsmMapFrame*,void*){++calls;*static_cast<volatile int*>(nullptr)=1;},'2')));
    assert(add(layer("3",VUE_MAP_BELOW_UI,2,[](const TsmMapFrame*,void*){++calls;throw 1;},'3')));
    auto hidden=layer("4",VUE_MAP_BELOW_UI,3,mark,'4');
    static bool show;
    show=false;
    hidden.visible=[](void* data){assert(data);return int(show);};
    assert(add(hidden));
    auto broken=layer("5",VUE_MAP_ABOVE_UI,0,mark,'5');
    broken.visible=[](void*)->int{throw 1;};
    assert(add(broken));
    auto crash=layer("6",VUE_MAP_ABOVE_UI,1,mark,'6');
    crash.visible=[](void*)->int{return *static_cast<volatile int*>(nullptr);};
    assert(add(crash));
    previousCalls=passes=flushes=0;
    assert(frame()==0x123456789abcdefLL&&trace=="1|"&&calls==2&&previousCalls==1&&passes==1&&!flushes);
    assert(mapLayer::layers[1].disabled&&mapLayer::layers[2].disabled&&!mapLayer::layers[3].disabled);
    assert(mapLayer::layers[4].disabled&&mapLayer::layers[5].disabled);
    show=true;
    frame();
    assert(trace=="14|"&&calls==2&&previousCalls==2);
    passOk=false;
    assert(frame()==0x123456789abcdefLL&&previousCalls==3&&mapLayer::passFailed);
    passOk=true;
    passes=0;
    frame();
    assert(trace=="|"&&!passes&&previousCalls==4);
    puts("PASS fault isolation and visible filter");
}
void states(){
    reset(original);
    auto hidden=layer("h",VUE_MAP_BELOW_UI,0,mark,'h');
    hidden.visible=[](void*){return 0;};
    assert(add(hidden));
    previousCalls=passes=flushes=0;
    frame();
    assert(previousCalls==1&&!passes&&!flushes&&trace=="|");
    reset(original);
    assert(add(layer("b",VUE_MAP_BELOW_UI,0,mark,'b')));
    // A layer that calls the hooked function again.
    assert(add(layer("r",VUE_MAP_ABOVE_UI,0,[](const TsmMapFrame*,void*){
        trace+='r';
        reinterpret_cast<mapLayer::DrawCall>(const_cast<unsigned char*>(target()))(mainWorld);
    },'r')));
    previousCalls=0;
    frame();
    assert(trace=="b|r|f"&&previousCalls==2);
    // The previous target calls the hooked function again.
    static bool once;
    once=true;
    inPrevious=[](void* world){
        if(once){once=false;reinterpret_cast<mapLayer::DrawCall>(const_cast<unsigned char*>(target()))(world);}
    };
    previousCalls=0;
    frame();
    assert(trace=="b||r|f"&&previousCalls==3);
    inPrevious=nullptr;
    previousCalls=0;
    assert(frame(foreign)==0x123456789abcdefLL&&trace=="|"&&previousCalls==1);
    image[mapLayer::readyRva]=0;
    frame();
    assert(trace=="|"&&previousCalls==2);
    image[mapLayer::readyRva]=1;
    *reinterpret_cast<void**>(image+mapLayer::cameraRva)=nullptr;
    frame();
    assert(trace=="|"&&previousCalls==3);
    *reinterpret_cast<void**>(image+mapLayer::cameraRva)=reinterpret_cast<void*>(1);
    frame();
    assert(trace=="|"&&previousCalls==4);
    *reinterpret_cast<void**>(image+mapLayer::cameraRva)=camera;
    inPrevious=[](void*){image[mapLayer::readyRva]=0;};
    frame();
    assert(trace=="b|"&&previousCalls==5);
    inPrevious=nullptr;image[mapLayer::readyRva]=1;
    puts("PASS hidden layers, reentrancy, other world and invalid frame data");
}
void timing(){
    reset(original);
    static std::vector<TsmMapLine> list(10000);
    for(int i=0;i<10000;++i){
        float t=float(i%100)/100;
        list[i]={t-.5f,0,1,.5f-t,t,i%3?1.f:-3.f,2,0xffffffff};
    }
    assert(add(layer("many",VUE_MAP_ABOVE_UI,0,[](const TsmMapFrame* f,void*){
        LARGE_INTEGER a,b,rate;
        QueryPerformanceFrequency(&rate);
        QueryPerformanceCounter(&a);
        f->lines(f,list.data(),unsigned(list.size()));
        QueryPerformanceCounter(&b);
        printf("TIME 10000 lines: %.3f ms (projection and clip only, no draw)\n",
               double(b.QuadPart-a.QuadPart)*1000/double(rate.QuadPart));
    },'m')));
    quiet=true;frame();quiet=false;
}
}

int main(int argc,char** argv){
    if(argc>2||(argc==2&&std::strcmp(argv[1],"--timing"))){
        std::fputs("Usage: map_test.exe [--timing]\n",stderr);
        return 2;
    }
    static TsmHost stub{};
    stub.exeBase=image;stub.exeSize=sizeof image;
    stub.log=logLine;stub.faultFilter=filter;stub.readablePtr=readable;
    stub.allocNear=allocNear;stub.findIatSlot=iatSlot;
    host=&stub;
    mapLayer::services={[]{return verified;},[]{return bound;},pass,line,make};
    // The view moves the map one unit along z. Map z 1 gets w 2.
    float identity[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,1,1};
    float perspective[16]{1,0,0,0,0,1,0,0,0,0,1,1,0,0,0,0};
    memcpy(camera,identity,sizeof identity);
    memcpy(camera+mapLayer::projectionOffset,perspective,sizeof perspective);
    image[mapLayer::readyRva]=1;
    *reinterpret_cast<void**>(image+mapLayer::cameraRva)=camera;
    *reinterpret_cast<int*>(image+mapLayer::widthRva)=800;
    *reinterpret_cast<int*>(image+mapLayer::heightRva)=600;
    *reinterpret_cast<float*>(image+mapLayer::scaleRva)=1;
    *reinterpret_cast<void**>(image+mapLayer::fontRva)=foreign;
    *reinterpret_cast<decltype(&print)*>(image+mapLayer::printRva)=print;
    *reinterpret_cast<decltype(&flush)*>(image+mapLayer::flushRva)=flush;
    registration();
    targets();
    projection();
    faults();
    states();
    if(argc==2)timing();
}
