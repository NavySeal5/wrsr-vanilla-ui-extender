#include <cassert>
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
void title(void*,void*,float,float,unsigned,const wchar_t*,...){++headers;}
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
    puts("PASS native layout chain, filtering, independent windows, collapse, reopen, expiry and failed section isolation");
}
