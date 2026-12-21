#include <cassert>
#include <cstdarg>
#include <string>
#include "plugin.cpp"

namespace {
unsigned char image[0xae9000],window[0x698],other[0x698],site[0x608],def[0x36c];
void logLine(const char*,...){}
int nativeCalls{},headers{},ends{},bodies{};
bool press{};
unsigned long long last{};
void original(void*,unsigned char*,const float*,float* y){++nativeCalls;*y=50;}
bool button(void*,void*,float x,float y,bool closed,float side){
    assert(x==84&&y>=62&&side==30);
    if(press){press=false;return !closed;}
    return closed;
}
std::wstring trace;
void title(void*,void*,float,float,unsigned,const wchar_t* format,...){
    ++headers;
    va_list args;
    va_start(args,format);
    trace+=*va_arg(args,const wchar_t*);
    va_end(args);
}
void utilities(void* context,unsigned char* w,const float* x,float* y){
    using namespace building;
    if(image[0x5d8]){
        power(context,w,x,y);
        water(context,w,site,x,y);
    }
}
void placementTests(){
    using namespace building;
    sealed=false;count=0;
    previous=reinterpret_cast<void*>(utilities);
    oldPower=reinterpret_cast<void*>(+[](void*,Byte*,const float*,float* y){trace+=L'E';*y+=10;});
    oldWater=reinterpret_cast<void*>(+[](void*,Byte*,void*,const float*,float* y){trace+=L'W';*y+=10;});
    oldStorage=reinterpret_cast<void*>(+[](void*,Byte*,Byte*,float*,float* y,int,bool,float,int,int,int,float,float,float,bool,bool){
        trace+=L'S';*y+=10;
    });
    auto addAt=[](const char* id,const wchar_t* label,int pos,const char* anchor,int order=0,int missing=VUE_SKIP){
        TsmBuildingSection s{sizeof s,id,label,order,nullptr,[](const TsmBuildingFrame*,void*){return 0.f;},nullptr};
        return add(&s,pos,anchor,missing);
    };
    assert(addAt("after",L"A",VUE_AFTER,"mod"));
    assert(addAt("mod",L"M",VUE_AFTER,"electricity"));
    assert(addAt("pre",L"P",VUE_BEFORE,"mod"));
    assert(addAt("top",L"T",VUE_TOP,nullptr));
    assert(addAt("bottom",L"B",VUE_BOTTOM,nullptr,100));
    assert(addAt("store",L"R",VUE_AFTER,"storage"));
    assert(addAt("start",L"L",VUE_BEFORE,"storage"));
    assert(addAt("drain",L"D",VUE_BEFORE,"sewage"));
    assert(addAt("water_end",L"H",VUE_AFTER,"water"));
    assert(addAt("fallback",L"F",VUE_AFTER,"unknown",1,VUE_FALLBACK_BOTTOM));
    assert(!addAt("unknown",L"X",VUE_BEFORE,"fallback"));
    assert(!addAt("bad",L"X",VUE_AFTER,nullptr));
    assert(!addAt("water",L"X",VUE_BOTTOM,nullptr));
    assert(!addAt("self",L"X",VUE_BEFORE,"self"));
    float x=100,y=50;
    trace.clear();press=false;
    image[0x5d8]=1;
    def[0]='p';
    for(int i=0;i<2;++i)storageBlock(true,image,window,site,&x,&y,0,true,0,0,0,i,0,0,0,true,true);
    layout(image,window,&x,&y);
    assert(trace==L"TLSRSEPMADWHFB"&&y==330);
    trace.clear();y=50;
    image[0x5d8]=0;
    layout(image,window,&x,&y);
    assert(trace==L"TFB"&&y==122);
    puts("PASS native and mod anchors, repeated storage, aliases, fallback, skip and cycles");
}
void finish(void*,float*){++ends;}
float body(const TsmBuildingFrame* f,void*){
    assert(f->expansionId&&f->building==site&&f->buildingType==7&&f->y==74);
    last=f->expansionId;
    ++bodies;
    return 40;
}
int visible(const TsmBuildingFrame* f,void*){return !strcmp(f->asset,"plant");}
}
int main(){
    using namespace building;
    TsmHost stub{};
    stub.exeBase=image;
    stub.readablePtr=[](const void*,size_t){return 1;};
    host=&stub;
    previous=reinterpret_cast<void*>(original);
    toggle=button;boundary=finish;
    *reinterpret_cast<float*>(image+0x9dc08c)=.8f;
    *reinterpret_cast<void**>(image+0x9df338)=site;
    *reinterpret_cast<decltype(&title)*>(image+0x8b1920)=title;
    for(auto w:{window,other})*reinterpret_cast<Byte**>(w+0x240)=site;
    *reinterpret_cast<Byte**>(site+0x318)=def;
    *reinterpret_cast<unsigned*>(def+0x368)=7;
    strcpy_s(reinterpret_cast<char*>(def),64,"plant");
    TsmBuildingSection item{sizeof item,"second",L"Storage",100,visible,
        [](const TsmBuildingFrame*,void*){return 8.f;},nullptr};
    assert(add(&item)&&!add(&item));
    item.id="first";item.draw=body;item.title=L"Modules";
    assert(add(&item)&&!strcmp(sections[0].id,"first"));
    item.id="broken";item.order=1;item.draw=[](const TsmBuildingFrame*,void*){return -1.f;};
    assert(add(&item));
    stub.log=logLine;
    auto frame=[](Byte* w,bool click,float expected,int n){
        float x=100,y=0;
        press=click;headers=ends=0;
        layout(image,w,&x,&y);
        assert(y==expected&&headers==n&&ends==n);
    };
    frame(window,false,50,0);
    *reinterpret_cast<float*>(site+0x604)=1;
    frame(window,true,122,3);
    assert(sections[0].disabled);
    frame(window,true,138,2);
    auto first=last;
    frame(other,false,98,2);
    frame(window,false,138,2);
    assert(last==first);
    frame(window,true,98,2);
    frame(window,true,138,2);
    assert(last!=first);
    sections[1].states[0].last-=4000;
    frame(window,false,98,2);
    def[0]='x';
    frame(window,false,50,0);
    item.id="late";
    assert(!add(&item)&&nativeCalls==9&&bodies==3);
    placementTests();
    puts("PASS native layout chain, filtering, independent windows, collapse, reopen, expiry and failed section isolation");
}
