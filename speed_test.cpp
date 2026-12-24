#include <cassert>
#include <cstdarg>
#include <string>
#include "plugin.cpp"

namespace speedtest {
unsigned char game[0xae9000];
speed::Layout bound;
float operand(size_t site,size_t length=8){
    auto next=game+site+length;
    return building::read<float>(next+building::read<int32_t>(next-4));
}
void checkBindings(){
    topbar::positions=&bound;
    memcpy(game+0x33a653,"\xf3\x0f\x59\x05\xdd\x7f\x61\x00",8);
    memcpy(game+0x3451e6,"\xf3\x0f\x59\x05\xd6\xd2\x60\x00",8);
    memcpy(game+0x33b1ca,"\xf3\x0f\x59\x0d\xc6\x71\x61\x00",8);
    memcpy(game+0x33b204,"\xf3\x44\x0f\x59\x2d\xe7\x71\x61\x00",9);
    memcpy(game+0x339f8c,"\xf3\x0f\x59\x05\x44\x85\x61\x00",8);
    memcpy(game+0x33a01c,"\xf3\x44\x0f\x59\x05\x63\x81\x61\x00",9);
    memcpy(game+0x33a02c,"\xf3\x0f\x59\x05\x74\x80\x61\x00",8);
    memcpy(game+0x3452ba,"\xf3\x0f\x59\x05\x16\xd2\x60\x00",8);
    memcpy(game+0x345363,"\xf3\x0f\x59\x15\x1d\xce\x60\x00",8);
    memcpy(game+0x345373,"\xf3\x0f\x59\x05\x2d\xcd\x60\x00",8);
    assert(topbar::bindLayout());
    assert(!memcmp(game+0x33a653,"\xf3\x0f\x59\x05\xdd\x7f\x61\x00",8));
    assert(!memcmp(game+0x3451e6,"\xf3\x0f\x59\x05\xd6\xd2\x60\x00",8));
    for(unsigned n=0;n<=2;++n)for(bool panel:{false,true})for(float w:{1900.f,1920.f,2100.f,2280.f,2400.f}){
        bound=speed::layout(n,w,panel);

        float shift=n*bound.pitch;
        assert(2*operand(0x33b1ca)-480==shift&&operand(0x33b204,9)-280==shift);
        float drawn=operand(0x339f8c),hover=operand(0x3452ba);
        for(int i=0;i<4;++i){
            float span=operand(0x345363)+(i?0:operand(0x345373));
            assert(hover==drawn&&span==operand(0x33a01c,9)+(i?0:operand(0x33a02c)));
            hover+=span;
            drawn+=operand(0x33a01c,9)+(i?0:operand(0x33a02c));
        }
    }
    puts("PASS unmodified currency and popup instructions across five widths");
    puts("PASS weather text displacement and all four native hover rectangles match rendering");
}
void logger(const char*,...){}
float x,y,barWidth;
unsigned calls,printed,clicked;
bool pending;
std::wstring labels;
unsigned char background[0x300]{};
topbar::Point origin;
unsigned strips;
float previousEdge,lastU;
void dimensionsMock(void*,float w,float h){
    barWidth=w;
    memcpy(background+0x288,&w,4);
    memcpy(background+0x28c,&h,4);
    assert(h==50);
}
void positionMock(void*,const topbar::Point* at){
    origin=*at;
    memcpy(background+0x290,at,sizeof(*at));
}
void panelMock(void* panel,float u,float v,float end,float bottom,float depth,bool render){
    if(!panel){++calls;return;}
    assert(panel==background&&origin.y==24&&origin.z==0&&render&&depth==0&&v==0&&bottom==1);
    assert(u==lastU&&fabsf(origin.x-barWidth*.5f-previousEdge)<.001f);
    float natural=1900*topbar::scale;
    float extra=topbar::positions->extension*topbar::scale;
    if(extra){
        constexpr float edges[]={0,.625f,.6875f,.75f,.9375f,1};
        assert(strips<5&&u==edges[strips]&&end==edges[strips+1]);
        assert(barWidth>0);
        if(strips%2==0)assert(fabsf(barWidth-(end-u)*natural)<.001f);
        if(strips==2){
            float border=(previousEdge+barWidth*(1459-1408)/128-960)/topbar::scale;
            auto& l=*topbar::positions;
            assert(border>l.weather+110&&border<l.population-l.icon*.5f-10);
        }
        if(!strips)assert(origin.x-barWidth*.5f+natural*.5f==960);
    }else assert(u==0&&end==1&&barWidth==natural);
    previousEdge=origin.x+barWidth*.5f;
    lastU=end;
    ++strips;
}
float* cursorMock(void*,float* out){out[0]=x;out[1]=y;return out;}
bool pressedMock(void*){return pending;}
bool takeMock(void*){bool result=pending;pending=false;return result;}
void printMock(void*,void*,float dx,float dy,unsigned color,const wchar_t* format,...){
    assert(dx==topbar::positions->center(printed%2)*topbar::scale&&dy==16*topbar::scale);
    if(printed%2)assert(color==0xffce2727u);
    va_list args;
    va_start(args,format);
    labels+=va_arg(args,const wchar_t*);
    va_end(args);
    ++printed;
}
void clickMock(void* data){clicked=*static_cast<unsigned*>(data);}
void frame(){
    float width=1900*building::read<float>(game+0x9dc08c);
    topbar::Point start{960,24,0};
    dimensionsMock(background,width,50);
    positionMock(background,&start);
    previousEdge=960-width*.5f;
    lastU=0;
    strips=0;
    topbar::drawBar(background,0,0,1,1,0,true);
    assert(strips==(topbar::positions->extension>0?5u:1u));
    assert(origin.x-barWidth*.5f==960-width*.5f);
    assert(origin.x+barWidth*.5f==previousEdge&&lastU==1);
    for(int i=0;i<3;++i)topbar::drawSpeed(nullptr,0,0,0,0,0,true);
}
}
int main(){    using namespace speedtest;
    unsigned first=1,second=2;
    TsmSpeedButton items[]={{sizeof(TsmSpeedButton),"a",5,clickMock,nullptr,&first},
        {sizeof(TsmSpeedButton),"b",10,clickMock,[](void*){return 1;},&second}};
    speed::Row r;
    items[1].id="a";
    assert(!r.add(items,2)&&!r.count);
    items[1].id="b";items[1].multiplier=100;
    assert(!r.add(items,2)&&!r.count);
    items[1].multiplier=10;
    assert(r.add(items,1)&&!r.add(items,1)&&r.add(items+1,1)&&!r.add(items,1));
    r.sealed=true;
    assert(!r.add(items,1));
    TsmHost h{};h.exeBase=game;h.log=logger;host=&h;
    checkBindings();
    void* slots[]={reinterpret_cast<void*>(dimensionsMock),reinterpret_cast<void*>(panelMock),
        reinterpret_cast<void*>(cursorMock),reinterpret_cast<void*>(pressedMock),
        reinterpret_cast<void*>(takeMock),reinterpret_cast<void*>(printMock),reinterpret_cast<void*>(positionMock)};
    Chain* chains[]={&topbar::dimensions,&topbar::drawPanel,&topbar::mouse,&topbar::press,
        &topbar::consume,&topbar::centerText,&topbar::position};
    for(int i=0;i<7;++i)*chains[i]={slots+i,nullptr,"speed test"};
    speed::Layout layout;
    topbar::positions=&layout;
    int width=1920;
    float scale=.8f;
    memcpy(game+0x9dc08c,&scale,4);
    memcpy(game+0x9e0374,&width,4);
    memset(game+worldRva+0xada4,255,4);
    game[0x9df328]=1;
    frame();
    assert(!printed&&barWidth==1520&&layout.weather==280);
    topbar::row=r;
    x=1180;y=25;pending=true;
    frame();
    assert(clicked==1&&!pending&&calls==6&&labels==L"5x10x"&&barWidth==1592);
    assert(layout.population==520&&layout.weather==370);
    scale=1;
    memcpy(game+0x9dc08c,&scale,4);
    x=1267;pending=true;game[worldRva+0xff3]=1;
    frame();
    assert(pending&&clicked==1&&layout.weather==352&&layout.population==502);
    assert(layout.population+4*layout.step+layout.extra-30<width/2);
    game[worldRva+0xff3]=0;
    frame();
    assert(!pending&&clicked==2);
    pending=true;x=1190;
    frame();
    assert(pending);
    game[worldRva+0x10c0]=1;
    frame();
    assert(printed==8&&pending&&layout.weather==280&&layout.population==430);
    assert(layout.extension==0);
    game[worldRva+0x10c0]=0;
    topbar::panelValue=[](double,void*)->const wchar_t*{return L"71%";};
    scale=.8f;
    memcpy(game+0x9dc08c,&scale,4);
    frame();
    assert(barWidth==1680&&previousEdge==1880);
    scale=1;
    memcpy(game+0x9dc08c,&scale,4);
    frame();
    puts("PASS divider clearance, fixed left edge, logo and cap, continuous texture and full hover bounds");
    for(unsigned n=0;n<=2;++n){
        for(float w:{1920.f,2400.f}){
            auto l=speed::layout(n,w,true);
            assert(l.panelEnd()<w/2&&l.population>l.weather+130);
            assert(l.step+l.extra-l.populationEnd>=l.icon/2);
            assert(l.step-l.textEnd>=l.icon/2);
        }
    }
    puts("PASS satiety panel spacing with zero, one and two extra speeds");
    puts("PASS speed registration, layout, drawing, active color, click isolation and alternate HUD");
}
