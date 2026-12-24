#include <cassert>
#include <string>
#include "plugin.cpp"
#pragma comment(lib,"d3d11.lib")

namespace {
using windowCore::Core;
using windowCore::Sample;
using windowCore::Hide;

// ---- the core without a game ----
Sample at(float x,float y,bool left=false){
    Sample s{};
    s.focused=s.known=true;s.x=x;s.y=y;s.held[0]=left;
    return s;
}
std::string take(Core& c){
    static const char* names[]{"move","leave","down","up","wheel","kdown","kup","char","cancel"};
    std::string out;
    for(const auto& e:c.events){
        if(e.in.type==VUE_INPUT_MOVE||e.in.type==VUE_INPUT_LEAVE)continue;
        out+=std::to_string(e.window)+(e.in.type<0?"close":names[e.in.type])+" ";
    }
    c.events.clear();
    return out;
}
// Window 0: 0..100. Window 1: 50..150. Both are open, 1 is in front, one frame is read.
Core two(){
    Core c;
    const TsmRect a{0,0,100,100},b{50,50,150,150};
    c.add();c.add();
    c.setAreas(0,&a,1);c.setAreas(1,&b,1);
    c.open(0);c.open(1);
    c.update(at(500,500));
    c.events.clear();
    return c;
}
bool hidesAll(const Hide& h){return h.button[0]&&h.button[1]&&h.button[2];}
bool hidesNone(const Hide& h){return !h.button[0]&&!h.button[1]&&!h.button[2]&&!h.wheel&&!h.escape;}
void coreTests(){
    { // Overlap, order, raise.
        Core c=two();
        assert(c.front()==1);
        auto h=c.update(at(75,75,true));
        assert(hidesAll(h)&&h.wheel&&take(c)=="1down ");
        c.update(at(75,75));assert(take(c)=="1up ");
        c.update(at(10,10,true));assert(c.front()==0&&take(c)=="0down ");
        c.update(at(10,10));c.events.clear();
        c.update(at(75,75,true));assert(take(c)=="0down ");
        c.update(at(75,75));
    }
    { // A press beside the windows stays with the game, also when it moves over one.
        Core c=two();
        assert(hidesNone(c.update(at(500,500,true))));
        c.update(at(75,75,true));
        assert(take(c)=="");
        assert(!c.update(at(75,75,true)).button[0]);
        c.update(at(75,75));assert(take(c)=="");
    }
    { // Drag and release outside. The game sees no buttons or wheel.
        Core c=two();
        c.update(at(75,75,true));c.events.clear();
        auto s=at(900,900,true);s.wheel=1;s.held[1]=s.pressed[1]=true;
        auto h=c.update(s);
        assert(hidesAll(h)&&h.wheel);
        assert(take(c)==""); // The second press beside the windows goes to nobody.
        h=c.update(at(900,900));
        assert(hidesAll(h));
        assert(c.events.size()>=1);
        for(const auto& e:c.events)if(e.in.type==VUE_INPUT_UP)assert(e.window==1&&e.in.x==900&&e.in.y==900);
        assert(take(c)=="1up ");
        assert(hidesNone(c.update(at(900,900))));
    }
    { // A game drag hidden by a window press does not come back.
        Core c=two();
        auto s=at(500,500);s.held[1]=true;c.update(s);
        s=at(75,75,true);s.held[1]=true;
        assert(c.update(s).button[1]);
        s=at(75,75);s.held[1]=s.pressed[1]=true;
        assert(c.update(s).button[1]);
        assert(c.update(s).button[1]);
        s.held[1]=s.pressed[1]=false;c.update(s);
        assert(hidesNone(c.update(at(500,500))));
    }
    { // Down and up in one frame.
        Core c=two();
        auto s=at(75,75);s.pressed[0]=true;
        assert(c.update(s).button[0]);
        assert(take(c)=="1down 1up ");
    }
    { // The wheel goes to the window below the pointer.
        Core c=two();
        auto s=at(10,10);s.wheel=-2;
        auto h=c.update(s);
        assert(h.wheel&&!h.button[0]&&c.front()==1);
        assert(c.events.back().window==0&&c.events.back().in.wheel==-2);
        c.events.clear();
        s=at(500,500);s.wheel=1;
        assert(!c.update(s).wheel&&take(c)=="");
    }
    { // Escape closes one window at a time.
        Core c=two();
        auto s=at(500,500);s.escapeHeld=s.escapePressed=true;
        assert(c.update(s).escape);
        assert(c.openCount==1&&c.front()==0&&take(c)=="1close ");
        assert(c.update(s).escape&&c.openCount==1); // Held: the engine reports a press again.
        assert(c.update(at(500,500)).escape); // The release frame is still hidden.
        assert(!c.update(at(500,500)).escape);
        assert(c.update(s).escape&&!c.openCount&&take(c)=="0close "&&c.active());
        assert(c.keyDown(VK_ESCAPE,false)&&c.keyUp(VK_ESCAPE)); // The last window is just closed.
        assert(c.update(s).escape);
        c.update(at(500,500));
        assert(!c.active());
    }
    { // Close during a press.
        Core c=two();
        c.update(at(75,75,true));c.events.clear();
        c.close(1);
        assert(take(c)=="1cancel ");
        c.close(0);
        assert(c.active());
        assert(c.update(at(75,75,true)).button[0]);
        assert(c.update(at(75,75)).button[0]);
        assert(!c.active()&&take(c)=="");
    }
    { // Focus loss.
        Core c=two();
        c.update(at(75,75,true));c.events.clear();
        auto s=at(75,75,true);s.focused=false;
        assert(hidesNone(c.update(s)));
        c.update(s);
        assert(take(c)=="1cancel 0cancel "); // Front to back, one time.
        assert(!c.update(at(75,75,true)).button[0]&&take(c)=="");
    }
    { // A button that is down at the open stays with its owner.
        Core c;const TsmRect a{0,0,100,100};
        c.add();c.add();c.setAreas(0,&a,1);c.setAreas(1,&a,1);
        c.open(0);
        assert(!c.update(at(10,10,true)).button[0]&&take(c)=="");
        c.update(at(10,10));
        c.update(at(10,10,true));c.open(1);
        c.update(at(10,10,true));
        c.update(at(10,10));
        assert(take(c)=="0down 0up ");
        // Idle: the old state is forgotten.
        c.close(0);c.close(1);c.open(0);
        assert(!c.update(at(10,10,true)).button[0]);
    }
    { // Invalid areas and more than eight.
        Core c;c.add();
        TsmRect r[10]{};
        for(auto& v:r)v={0,0,1,1};
        r[0]={5,5,1,1};r[1]={NAN,0,1,1};
        c.setAreas(0,r,10);assert(c.windows[0].areaCount==8);
        c.setAreas(0,nullptr,3);assert(!c.windows[0].areaCount);
    }
    { // Keyboard capture.
        Core c=two();
        unsigned char input[0x300]{};
        input[30]=1;                        // A key that the game already saw.
        c.setKeyboard(0,true);assert(c.target<0); // Window 0 is not in front.
        c.setKeyboard(1,true);assert(c.target==1);
        c.filterKeys(input);
        assert(!input[30]&&input[0x200+30]==1);
        input[30]=1;input[0x100+30]=1;input[0x200+30]=0;
        c.filterKeys(input);
        assert(!input[30]&&!input[0x100+30]&&!input[0x200+30]);
        assert(!c.keyDown('Q',true)&&!c.keyUp('Q')); // Held before the capture.
        assert(c.keyDown('A',false)&&c.character('a')&&c.keyDown('A',true));
        assert(c.keyDown(VK_ESCAPE,false)&&c.character(27)&&c.keyUp(VK_ESCAPE));
        assert(take(c)=="1kdown 1char 1kdown ");
        c.setKeyboard(1,false);
        assert(take(c)=="1kup "&&c.target<0);
        input[30]=1;input[0x100+30]=1;
        c.filterKeys(input);assert(!input[30]&&!input[0x100+30]&&c.active());
        assert(c.keyDown('A',true)&&c.character('a')&&c.keyUp('A')); // Still not for the game.
        assert(!c.keyDown('B',false)&&!c.character('b')&&!c.keyUp('B')&&take(c)=="");
        c.close(0);c.close(1);
        assert(c.active());
        std::memset(input,0,sizeof input);
        c.filterKeys(input);
        assert(!c.active()&&!input[0x200+30]);
    }
    { // The front window changes during the capture.
        Core c=two();
        c.setKeyboard(1,true);c.keyDown('A',false);
        c.update(at(10,10,true));
        assert(c.target<0&&take(c)=="1kdown 1kup 0down ");
    }
    { // The queue is bounded and keeps the releases.
        Core c=two();
        c.setKeyboard(1,true);c.keyDown('A',false);
        c.update(at(75,75,true));
        for(int i=0;i<2000;++i){
            c.character('x');c.keyDown('A',true);
            auto s=at(75.f+i%2,75,true);s.wheel=1;c.update(s);
        }
        assert(c.events.size()==windowCore::queueLimit);
        c.update(at(75,75));c.keyUp('A');
        for(int i=0;i<2000;++i){c.update(at(75,75,true));c.update(at(75,75));c.keyDown('B',false);c.keyUp('B');}
        assert(c.events.size()==windowCore::queueLimit+2);
        const auto all=take(c);
        assert(all.find("1up ")!=std::string::npos&&all.find("1kup ")!=std::string::npos);
    }
    { // A disabled window loses its input and its events.
        Core c=two();
        c.update(at(75,75,true));
        c.disable(1);
        assert(c.openCount==1&&take(c)=="");
        c.open(1);assert(c.openCount==1);
        assert(c.update(at(75,75,true)).button[0]);
    }
    puts("PASS window core: order, press ownership, wheel, Escape, focus, keyboard, queue limit");
}

// ---- the hooks with simulated game memory ----
unsigned char image[0xae9000],fakeEngine[0x1e0000];
void* table[16];
struct Physical { bool keys[256],buttons[3]; int wheel; } physical;
int refreshes,displays,patches,configured=1;
windowLayer::Desktop pointer{true,true,0,0};
std::string trace;
HWND testWindow;
canvas::Cursor gameCursor{};
bool gameTool{};
int cursorDraws{};

// The same steps as the engine: it compares the device state with the last held values.
void fakeRefresh(void* input,HWND,void*){
    ++refreshes;
    auto* b=static_cast<unsigned char*>(input);
    for(int k=0;k<256;++k){
        const bool old=b[k]!=0,down=physical.keys[k];
        b[0x100+k]=!old&&down;b[0x200+k]=old&&!down;b[k]=down;
    }
    for(int i=0;i<3;++i){
        const bool old=b[0x300+2*i]!=0,down=physical.buttons[i];
        b[0x300+2*i+1]=!old&&down;b[0x300+2*i]=down;
    }
    const float wheel=float(physical.wheel);
    std::memcpy(b+0x330,&wheel,sizeof wheel);
}
void fakeDisplay(void*){++displays;}
unsigned char* input(){return image+windowLayer::inputObjectRva;}
void frame(){reinterpret_cast<windowLayer::Refresh>(*reinterpret_cast<void**>(image+0x8b1df8))(input(),testWindow,nullptr);}
void show(){reinterpret_cast<windowLayer::Display>(table[7])(nullptr);}

struct Mod {
    const char* name;
    int draws{},closes{},front{},fault{};
    UINT width{};
    ID3D11Device* device{};
};
Mod modA{"a"},modB{"b"};
void modDraw(const TsmWindowFrame* f,void* data){
    auto& m=*static_cast<Mod*>(data);
    ++m.draws;m.front=f->front;m.width=UINT(f->width);
    assert(f->structSize==sizeof(*f)&&f->device&&f->context&&f->target&&f->nativeWindow==testWindow);
    auto* context=static_cast<ID3D11DeviceContext*>(f->context);
    ID3D11RenderTargetView* bound{};
    context->OMGetRenderTargets(1,&bound,nullptr);
    assert(bound==f->target);bound->Release();
    D3D11_VIEWPORT v{};UINT n=1;
    context->RSGetViewports(&n,&v);
    assert(n==1&&v.Width==f->width&&v.Height==f->height);
    // Leave wrong state behind.
    const D3D11_VIEWPORT other{1,2,3,4,0,1};
    context->OMSetRenderTargets(0,nullptr,nullptr);
    context->RSSetViewports(1,&other);
    trace+=m.name;trace+="draw ";
    if(m.fault==1)*static_cast<volatile int*>(nullptr)=1;
}
void modInput(const TsmWindowInput* in,void* data){
    auto& m=*static_cast<Mod*>(data);
    if(in->type!=VUE_INPUT_MOVE){trace+=m.name;trace+=std::to_string(in->type)+" ";}
    if(m.fault==2)*static_cast<volatile int*>(nullptr)=1;
    if(m.fault==3)throw 1;
}
void modClose(void* data){auto& m=*static_cast<Mod*>(data);++m.closes;trace+=m.name;trace+="close ";}
TsmWindow window(Mod& m){return {sizeof(TsmWindow),m.name,modDraw,modInput,modClose,&m};}

int gameMessages;
LRESULT CALLBACK gameProcedure(HWND w,UINT m,WPARAM k,LPARAM v){
    if(m==WM_KEYDOWN||m==WM_KEYUP||m==WM_CHAR||m==WM_SYSKEYDOWN)++gameMessages;
    if(m==WM_SYSKEYDOWN)return 0;
    return DefWindowProcW(w,m,k,v);
}

void reset(){
    using namespace windowLayer;
    core=windowCore::Core{};
    for(auto& e:entries)e={};
    setting=installed=attached=-1;broken=false;
    nativeWindow=nullptr;bufferWidth=bufferHeight=0;subclassed=nullptr;previousProcedure=nullptr;
    table[7]=reinterpret_cast<void*>(fakeDisplay);
    *reinterpret_cast<void**>(image+0x8b1df8)=reinterpret_cast<void*>(fakeRefresh);
    std::memset(input(),0,0x334);
    physical={};trace.clear();modA={"a"};modB={"b"};
}
void gameMemory(){
    auto put=[](unsigned char* to,std::initializer_list<unsigned char> b){std::memcpy(to,b.begin(),b.size());};
    put(image+0x11d965,{0x48,0x8d,0x0d,0xe4,0x12,0x98,0x00,0xff,0x15,0x86,0x44,0x79,0x00});
    put(fakeEngine+0x4d1f0,{0x48,0x63,0xc2,0x0f,0xb6,0x04,0x08,0xc3});
    put(fakeEngine+0x4d200,{0x48,0x63,0xc2,0x0f,0xb6,0x84,0x08,0x00,0x01,0x00,0x00,0xc3});
    put(fakeEngine+0x4d210,{0x48,0x63,0xc2,0x0f,0xb6,0x84,0x08,0x00,0x02,0x00,0x00,0xc3});
    put(fakeEngine+0x4d511,{0x8b,0x81,0x30,0x03,0x00,0x00,0x89,0x42,0x08});
    for(unsigned char i=0;i<6;++i)put(fakeEngine+0x4d400+i*0x10,{0x0f,0xb6,0x81,i,0x03,0x00,0x00,0xc3});
    put(fakeEngine+0x153d0+0x1f,{0x48,0x8b,0x0d,0x3a,0x33,0x1c,0x00});
    engine=fakeEngine;
    windowLayer::env={
        []{return true;},
        [](const char* name)->void*{
            if(!strcmp(name,windowLayer::refreshSymbol))return fakeEngine+windowLayer::refreshRva;
            if(!strcmp(name,windowLayer::displaySymbol))return fakeEngine+windowLayer::displayRva;
            return table;
        },
        [](HWND,float,float){return pointer;}};
}
void mouse(float x,float y,bool left){pointer.x=x;pointer.y=y;physical.buttons[0]=left;frame();}

void registrationTests(TsmHost& stub){
    reset();
    auto w=window(modA);
    configured=0;
    assert(!windowLayer::registerWindow(&w)&&!patches);
    configured=1;reset();
    auto bad=w;bad.structSize=8;assert(!windowLayer::registerWindow(&bad));
    bad=w;bad.draw=nullptr;assert(!windowLayer::registerWindow(&bad));
    bad=w;bad.input=nullptr;assert(!windowLayer::registerWindow(&bad));
    const std::string longId(64,'x');
    bad=w;bad.id=longId.c_str();assert(!windowLayer::registerWindow(&bad));
    bad.id="";assert(!windowLayer::registerWindow(&bad)&&!patches);
    // A wrong byte in the game disables the layer.
    fakeEngine[0x4d200]=0;
    assert(!windowLayer::registerWindow(&w)&&!patches);
    fakeEngine[0x4d200]=0x48;reset();
    w.close=nullptr;
    assert(windowLayer::registerWindow(&w)&&patches==1&&!windowLayer::registerWindow(&w));
    for(int i=1;i<32;++i){const auto id="w"+std::to_string(i);w.id=id.c_str();assert(windowLayer::registerWindow(&w));}
    w.id="last";assert(!windowLayer::registerWindow(&w)&&patches==1);
    windowLayer::setOpen("unknown",1);windowLayer::setAreas("unknown",nullptr,0);windowLayer::setKeyboard(nullptr,1);
    assert(!windowLayer::core.openCount);
    reset();
    stub.structSize=offsetof(TsmHost,configInt); // An older host has no settings.
    configured=0;
    assert(windowLayer::registerWindow(&w));
    stub.structSize=sizeof(TsmHost);configured=1;
    puts("PASS registration: settings, validation, duplicates, limit, binding check");
}
void hookTests(){
    using namespace windowLayer;
    DXGI_SWAP_CHAIN_DESC d{};
    d.BufferCount=1;d.BufferDesc.Width=320;d.BufferDesc.Height=200;d.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.OutputWindow=testWindow;d.SampleDesc.Count=1;d.Windowed=TRUE;
    IDXGISwapChain* chain{};ID3D11Device* device{};ID3D11DeviceContext* context{};
    const HRESULT made=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
        D3D11_SDK_VERSION,&d,&chain,&device,nullptr,&context);
    if(FAILED(made)){puts("SKIP hook tests: no WARP device");return;}
    *reinterpret_cast<IDXGISwapChain**>(fakeEngine+swapChainRva)=chain;

    windowLayer::cursorArea=[](float& x,float& y,float& size){x=gameCursor.x;y=gameCursor.y;size=gameCursor.size;return size>0;};
    windowLayer::toolActive=[]{return gameTool;};
    windowLayer::drawCursor=[](float height,canvas::Cursor c){
        assert(height>0&&c.x==gameCursor.x);trace+="cursor ";++cursorDraws;return true;
    };
    reset();
    auto a=window(modA),b=window(modB);
    assert(registerWindow(&a)&&registerWindow(&b));
    // Nothing is open: no input byte changes and the display slot stays.
    physical.keys[1]=physical.keys[30]=physical.buttons[0]=true;physical.wheel=120;
    unsigned char expected[0x334];
    fakeRefresh(input(),nullptr,nullptr);
    std::memcpy(expected,input(),sizeof expected);
    std::memset(input(),0,sizeof expected);
    frame();
    assert(!std::memcmp(input(),expected,sizeof expected)&&table[7]==reinterpret_cast<void*>(fakeDisplay));
    physical={};frame();

    const TsmRect ra{0,0,100,100},rb{50,50,150,150};
    setAreas("a",&ra,1);setAreas("b",&rb,1);
    assert(!isOpen("a")&&!isOpen("unknown")&&!isOpen(nullptr));
    setOpen("a",1);setOpen("b",1);
    assert(isOpen("a")&&isOpen("b"));
    mouse(300,190,false);
    assert(table[7]!=reinterpret_cast<void*>(fakeDisplay));

    // A target and a viewport of the game stay after the windows.
    ID3D11Texture2D* texture{};ID3D11RenderTargetView* own{};
    D3D11_TEXTURE2D_DESC t{8,8,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET,0,0};
    assert(SUCCEEDED(device->CreateTexture2D(&t,nullptr,&texture))&&
           SUCCEEDED(device->CreateRenderTargetView(texture,nullptr,&own)));
    const D3D11_VIEWPORT viewport{1,1,7,7,0,1};
    const D3D11_RECT scissor{1,2,3,4};
    context->OMSetRenderTargets(1,&own,nullptr);
    context->RSSetViewports(1,&viewport);
    context->RSSetScissorRects(1,&scissor);
    displays=0;trace.clear();show();
    assert(displays==1&&trace=="adraw bdraw "&&modB.front&&!modA.front&&modA.width==320);
    auto restored=[&]{
        ID3D11RenderTargetView* bound{};D3D11_VIEWPORT v{};D3D11_RECT r{};UINT n=1,m=1;
        context->OMGetRenderTargets(1,&bound,nullptr);context->RSGetViewports(&n,&v);context->RSGetScissorRects(&m,&r);
        assert(bound==own&&n==1&&v.Width==7&&m==1&&r.bottom==4);bound->Release();
    };
    restored();
    // The cursor comes after all windows, and only if a window covers a part of it.
    auto cursorAt=[&](float x,float y,bool tool){
        gameCursor={x,y,40};gameTool=tool;trace.clear();cursorDraws=0;show();restored();
        if(cursorDraws)assert(trace=="adraw bdraw cursor ");
        return cursorDraws==1;
    };
    assert(cursorAt(60,60,false)&&cursorAt(60,60,true));
    assert(cursorAt(120,20,false)&&!cursorAt(120,20,true)); // Only the lower part is covered.
    assert(!cursorAt(200,20,false)&&!cursorAt(160,160,false));
    gameCursor={};gameTool=false;
    // No view of the back buffer is held.
    assert(SUCCEEDED(chain->ResizeBuffers(1,640,400,DXGI_FORMAT_UNKNOWN,0)));
    show();assert(modA.width==640);

    // Input runs in the display call, before draw.
    const int drawsBefore=modA.draws;
    mouse(10,10,true);
    assert(!input()[0x300]&&!input()[0x301]);
    mouse(10,10,false);
    assert(modA.draws==drawsBefore); // The input step draws nothing.
    trace.clear();show();
    assert(trace=="a2 a3 bdraw adraw "&&modA.front); // down, up

    // Escape closes the front window and runs its callback.
    physical.keys[1]=true;frame();
    assert(!input()[1]&&!input()[0x101]);
    frame();assert(!input()[1]);
    physical.keys[1]=false;frame();
    assert(!input()[0x201]);
    trace.clear();show();
    assert(modA.closes==1&&trace.find("aclose ")<trace.find("bdraw")&&trace.find("adraw")==std::string::npos);

    // Keyboard messages of a real window.
    setKeyboard("b",1);
    frame();
    assert(subclassed==testWindow);
    gameMessages=0;trace.clear();
    SendMessageW(testWindow,WM_KEYDOWN,'A',1);
    SendMessageW(testWindow,WM_CHAR,'a',1);
    SendMessageW(testWindow,WM_KEYUP,'A',0xc0000001);
    assert(!gameMessages);
    SendMessageW(testWindow,WM_SYSKEYDOWN,VK_F4,0x20000001);
    assert(gameMessages==1);
    physical.keys[30]=true;frame();assert(!input()[30]&&!input()[0x100+30]);
    show();assert(trace=="b5 b7 b6 bdraw "); // key down, character, key up
    trace.clear();
    SendMessageW(testWindow,WM_KILLFOCUS,0,0);
    show();assert(trace=="b8 bdraw ");
    setKeyboard("b",0);
    physical.keys[30]=false;frame();
    SendMessageW(testWindow,WM_KEYDOWN,'A',1);assert(gameMessages==2);

    // Faults: the window is disabled, the input is free and the others stay.
    for(int fault=1;fault<=3;++fault){
        reset();
        modA.fault=fault;
        assert(registerWindow(&a)&&registerWindow(&b));
        setAreas("a",&ra,1);setAreas("b",&rb,1);
        setOpen("b",1);setOpen("a",1);
        pointer={true,true,300,300};frame();
        mouse(10,10,true);
        assert(!input()[0x300]);
        context->OMSetRenderTargets(1,&own,nullptr);
        context->RSSetViewports(1,&viewport);
        context->RSSetScissorRects(1,&scissor);
        displays=0;show();
        restored();
        assert(displays==1&&core.windows[0].disabled&&core.openCount==1&&modB.draws==1&&!broken);
        frame();assert(!input()[0x300]); // Still hidden until the release.
        mouse(10,10,false);
        setOpen("a",1);assert(core.openCount==1&&!isOpen("a")&&isOpen("b"));
        mouse(300,300,true);assert(input()[0x300]==1);
        mouse(300,300,false);
    }
    // A setter from a callback.
    reset();
    auto c=a;
    c.draw=[](const TsmWindowFrame*,void*){windowLayer::setOpen("a",0);windowLayer::setOpen("b",0);};
    assert(registerWindow(&c)&&registerWindow(&b));
    setOpen("b",1);setOpen("a",1);
    frame();show();show();
    assert(!core.openCount&&modB.draws==1);
    frame();assert(!core.active());
    // A failure of the layer releases the input and keeps the chain.
    setOpen("b",1);
    core.order[0]=0;pointer={true,true,10,10};
    fail("test");
    mouse(10,10,true);
    assert(input()[0x300]==1);
    displays=0;show();
    assert(displays==1&&modB.draws==1&&!registerWindow(&b));
    own->Release();texture->Release();context->Release();device->Release();chain->Release();
    puts("PASS window hooks: unchanged idle input, D3D state, cursor on top, resize, Escape, keyboard, faults, failure");
}
}
int main(){
    coreTests();
    static TsmHost stub{};
    stub.structSize=sizeof stub;
    stub.exeBase=image;stub.exeSize=sizeof image;
    stub.log=[](const char*,...){};
    stub.readablePtr=[](const void*,size_t){return 1;};
    stub.faultFilter=[](const char*,void*)->long{return EXCEPTION_EXECUTE_HANDLER;};
    stub.findIatSlot=[](void*,const char*,const char*){return reinterpret_cast<void**>(image+0x8b1df8);};
    stub.patchIat=[](void*,const char*,const char*,void* detour,void** original,const char*){
        auto** slot=reinterpret_cast<void**>(image+0x8b1df8);
        *original=*slot;*slot=detour;++patches;
        return 1;
    };
    stub.configInt=[](const char* file,const char* section,const char* key,int){
        assert(!strcmp(file,"plugins\\VanillaUIExtender.ini")&&!strcmp(section,"WindowLayer")&&!strcmp(key,"Enabled"));
        return configured;
    };
    host=&stub;
    WNDCLASSW type{};
    type.lpfnWndProc=gameProcedure;type.lpszClassName=L"vueWindowTest";type.hInstance=GetModuleHandleW(nullptr);
    RegisterClassW(&type);
    testWindow=CreateWindowW(type.lpszClassName,L"",WS_OVERLAPPEDWINDOW,0,0,320,200,nullptr,nullptr,type.hInstance,nullptr);
    assert(testWindow);
    gameMemory();
    registrationTests(stub);
    hookTests();
    DestroyWindow(testWindow);
}
