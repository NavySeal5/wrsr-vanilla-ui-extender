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
    struct Case {unsigned buttons;float width,pitch;};
    constexpr Case cases[]={{0,1920,45},{1,1989,36},{1,1990,45},{2,2079,36},{2,2080,45}};
    for(auto [n,w,pitch]:cases){
        bound=speed::layout(n,w);
        assert(bound.pitch==pitch);
        float shift=n*pitch;
        assert(2*operand(0x33b1ca)-480==shift&&operand(0x33b204,9)-280==shift);
        float drawn=operand(0x339f8c),hover=operand(0x3452ba);
        for(int i=0;i<4;++i){
            float span=operand(0x345363)+(i?0:operand(0x345373));
            assert(hover==drawn&&span==operand(0x33a01c,9)+(i?0:operand(0x33a02c)));
            hover+=span;
            drawn+=operand(0x33a01c,9)+(i?0:operand(0x33a02c));
        }
    }
    puts("PASS unchanged currency and popup instructions, one and two button width limits");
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
void testTextureReload(){
    static void* methods[3]{};
    static void** texture=methods;
    static int result;
    methods[2]=reinterpret_cast<void*>(+[](void*,const char*,int w,int h,unsigned levels,int format){
        assert(!w&&!h&&levels==1&&!format);
        return result;
    });
    void* create=reinterpret_cast<void*>(+[](void*,const char*)->void*{return result<0?nullptr:&texture;});
    textureFactory={&create,create,"test"};
    auto& place=places[VUE_VEHICLES];
    place.entries.count=buildingActions::count=canvas::textureCount=1;
    strcpy_s(place.entries.actions[0].key,"vehicle");
    place.entries.actions[0].click=[](void*){};
    strcpy_s(buildingActions::buttons[0].key,"building");
    strcpy_s(canvas::textures[0].path,"editor/image.png");
    auto& speedButton=topbar::row.buttons[0];
    strcpy_s(speedButton.icon,"editor/speed.png");
    for(int code:{0,1,3,-1,0,2}){
        result=code;
        void* expected=code==0||code==3?&texture:nullptr;
        assert(loadPlaceIcons(game,"native")== (code<0?nullptr:&texture));
        assert(speedButton.texture==expected&&place.textures[0]==expected);
        assert(buildingActions::buttons[0].texture==expected&&canvas::textures[0].object==expected);
    }
    textureFactory={};
    puts("PASS new, failed, reused and missing textures for speed, places, building actions and canvas");
}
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
int main(){
    using namespace speedtest;
    static_assert(offsetof(TsmVanillaUIExtenderApi,registerBuildingAction)==104);
    static_assert(offsetof(TsmVanillaUIExtenderApi,registerSatietyPanel)==96);
    assert(api.registerSatietyPanel&&api.registerSpeedButtons==topbar::registerButtons&&
           api.registerBuildingAction==buildingActions::registerAction);
    unsigned first=1,second=2;
    TsmSpeedButton items[]={{sizeof(TsmSpeedButton),"a",5,clickMock,nullptr,&first},
        {sizeof(TsmSpeedButton),"b",10,clickMock,[](void*){return 1;},&second}};
    speed::Row r;
    items[1].id="a";
    assert(!r.add(items,2)&&!r.count);
    items[1].id="b";items[1].multiplier=100;
    assert(!r.add(items,2)&&!r.count);
    items[1].multiplier=10;
    assert(r.add(items,1)&&!r.add(items,1));
    auto sealed=r;
    sealed.sealed=true;
    assert(!sealed.add(items+1,1)&&sealed.count==1);
    assert(r.add(items+1,1));
    auto third=items[0];
    third.id="c";
    assert(!r.add(&third,1)&&r.count==2);
    TsmHost h{};h.exeBase=game;h.log=logger;host=&h;
    using LegacyRegister=int(*)(const wchar_t* (*)(double,void*),void*);
    LegacyRegister legacy{};
    memcpy(&legacy,reinterpret_cast<const char*>(&api)+96,sizeof legacy);
    bool called=false;
    assert(legacy==api.registerSatietyPanel&&legacy([](double,void* data){
        *static_cast<bool*>(data)=true;return L"value";
    },&called)==0&&!called);
    puts("PASS legacy satiety registration returns unavailable without changing later slots");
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
    testTextureReload(); // The final load failed. The frame must print the 5x label.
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
    scale=.8f;
    memcpy(game+0x9dc08c,&scale,4);
    frame();
    assert(barWidth==1592&&previousEdge==1792);
    scale=1;
    memcpy(game+0x9dc08c,&scale,4);
    frame();
    puts("PASS divider clearance, fixed left edge, logo and cap, continuous texture and full hover bounds");
    puts("PASS speed registration, layout, drawing, active color, click isolation and alternate HUD");
    // The failed slot must be gone when the next frame computes the strip width.
    printed=0;labels.clear();
    topbar::row.buttons[0].click=[](void*){throw 1;};
    x=1230;pending=true;clicked=0;
    frame();
    assert(!pending&&!topbar::row.buttons[0].click&&!clicked);
    printed=0;labels.clear();pending=true;
    frame();
    assert(topbar::row.count==1&&labels==L"10x"&&clicked==2&&!pending);
    assert(layout.weather==316&&layout.population==466);
    topbar::row.buttons[0].click=[](void*){throw 1;};
    printed=0;pending=true;frame();
    printed=0;frame();
    assert(!topbar::row.count&&!printed&&layout.weather==280&&!layout.extension);
    puts("PASS speed action failure removes one slot and restores the native layout after the last failure");
}
