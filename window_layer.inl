// Window order and input for windows that mods draw with Direct3D 11.
#pragma comment(lib,"user32.lib")
namespace windowLayer {
using Refresh=void(*)(void*,HWND,void*);
using Display=void(*)(void*);
constexpr size_t refreshRva=0x7B5F0,refreshImportRva=0x8B1DF8,inputObjectRva=0xA9EC50,inputCallRva=0x11D965,
    scaleRva=0x9DC08C,displayRva=0x153D0,swapChainRva=0x1D8730,displaySlot=7;
// Fields of the input object. The wheel is a float in DirectInput units.
constexpr size_t buttonFields=0x300,wheelField=0x330,inputBytes=wheelField+sizeof(float);
constexpr float notch=120;
constexpr const char* refreshSymbol="?RefreshData@C3D_INPUT@@QEAAXPEAUHWND__@@PEAVC3D_TIMER@@@Z";
constexpr const char* displaySymbol="?Display@C3DAPI_D3D11_DEVICE@@UEAAXXZ";
constexpr const char* tableSymbol="??_7C3DAPI_D3D11_DEVICE@@6B@";

struct Desktop { bool focused,known; float x,y; };
struct Environment { // The test replaces these.
    bool(*modules)();
    void*(*exported)(const char*);
    Desktop(*desktop)(HWND,float,float); // Pointer in back buffer pixels.
};
Desktop desktop(HWND window,float width,float height){
    Desktop out{};
    POINT point{};RECT client{};
    out.focused=window&&GetForegroundWindow()==window;
    if(out.focused&&GetCursorPos(&point)&&ScreenToClient(window,&point)&&GetClientRect(window,&client)&&
       client.right>0&&client.bottom>0){
        out.known=true;
        out.x=float(point.x)*(width>0?width/client.right:1);
        out.y=float(point.y)*(height>0?height/client.bottom:1);
    }
    return out;
}
Environment env{
    []{return host->exeBase==reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))&&verifiedModules();},
    [](const char* name){return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(host->engineModule),name));},
    desktop};

struct Entry {
    char id[64]{};
    decltype(TsmWindow::draw) draw{};
    decltype(TsmWindow::input) input{};
    decltype(TsmWindow::close) close{};
    void* data{};
};
// The lock guards all data below. It is never held during a callback or a previous target.
SRWLOCK lock=SRWLOCK_INIT;
struct Locked {
    Locked(){AcquireSRWLockExclusive(&lock);}
    ~Locked(){ReleaseSRWLockExclusive(&lock);}
    Locked(const Locked&)=delete;
};
windowCore::Core core;
Entry entries[windowCore::maxWindows];
std::vector<windowCore::Event> batch; // Display call only.
HWND nativeWindow{};
float bufferWidth{},bufferHeight{};
// After a failure of the layer no hook changes the input. No lock: a fault can leave it held.
volatile bool broken{};
int setting=-1,installed=-1,attached=-1;
Refresh previousRefresh{};
Display previousDisplay{};
IDXGISwapChain** swapChain{};
WNDPROC previousProcedure{};
HWND subclassed{};

void fail(const char* reason){
    broken=true;
    host->log("Vanilla UI Extender disabled the window layer: %s. All input goes to the game.",reason);
}
int find(const char* id){
    if(id)for(int i=0;i<core.count;++i)if(!strcmp(entries[i].id,id))return i;
    return windowCore::none;
}

using Call=void(*)(const Entry&,const void*);
bool checked(Call call,const Entry& entry,const void* value){
    try{call(entry,value);return true;}catch(...){return false;}
}
bool guarded(Call call,const Entry& entry,const void* value){
    __try{return checked(call,entry,value);}
    __except(host->faultFilter(entry.id,GetExceptionInformation())){return false;}
}
void run(int w,Call call,const void* value){
    if(guarded(call,entries[w],value))return;
    {Locked locked;core.disable(w);}
    host->log("Vanilla UI Extender disabled window %s after a fault",entries[w].id);
}
bool disabled(int w){Locked locked;return core.windows[w].disabled;}
void dispatch(){
    {Locked locked;batch.clear();batch.swap(core.events);}
    for(const auto& e:batch){
        if(disabled(e.window))continue;
        if(e.in.type!=windowCore::closeEvent)
            run(e.window,[](const Entry& w,const void* in){w.input(static_cast<const TsmWindowInput*>(in),w.data);},&e.in);
        else if(entries[e.window].close)
            run(e.window,[](const Entry& w,const void*){w.close(w.data);},nullptr);
    }
}

// Only the output state. A window restores all other state that it changes.
struct Output {
    ID3D11RenderTargetView* targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
    ID3D11DepthStencilView* depth{};
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
    D3D11_RECT scissors[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
    UINT viewportCount=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    UINT scissorCount=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ID3D11DeviceContext* context;
    explicit Output(ID3D11DeviceContext* c):context(c){
        context->OMGetRenderTargets(UINT(std::size(targets)),targets,&depth);
        context->RSGetViewports(&viewportCount,viewports);
        context->RSGetScissorRects(&scissorCount,scissors);
    }
    ~Output(){
        context->OMSetRenderTargets(UINT(std::size(targets)),targets,depth);
        context->RSSetViewports(viewportCount,viewportCount?viewports:nullptr);
        context->RSSetScissorRects(scissorCount,scissorCount?scissors:nullptr);
        for(auto* view:targets)if(view)view->Release();
        if(depth)depth->Release();
    }
    Output(const Output&)=delete;
};

// Replaced by tests.
bool(*cursorArea)(float&,float&,float&)=canvas::cursorArea;
bool(*toolActive)()=canvas::toolActive;
bool(*drawCursor)(float,canvas::Cursor)=canvas::drawCursor;
// True if a window covers the cursor. With an active tool the game shows other art.
// Then the arrow is necessary only if the pointer itself is above a window.
bool covered(const canvas::Cursor& c,bool tool){
    Locked locked;
    if(core.hit(c.x,c.y)>=0)return true;
    if(tool)return false;
    for(int k=0;k<core.openCount;++k){
        const auto& w=core.windows[core.order[k]];
        for(int i=0;i<w.areaCount;++i){
            const auto& r=w.areas[i];
            if(c.x<r.right&&c.x+c.size>r.left&&c.y<r.bottom&&c.y+c.size>r.top)return true;
        }
    }
    return false;
}
float gameScale(){
    float value=1;
    if(host->readablePtr(host->exeBase+scaleRva,sizeof value))memcpy(&value,host->exeBase+scaleRva,sizeof value);
    return value>=.25f&&value<=4?value:1;
}
void draw(){
    int order[windowCore::maxWindows],count=0;
    {
        Locked locked;
        for(int k=core.openCount;k>0;--k)order[count++]=core.order[k-1]; // Back to front.
    }
    IDXGISwapChain* chain=*swapChain;
    if(!count||!chain)return;
    // The view lives for this frame only, so that it cannot block ResizeBuffers.
    using Microsoft::WRL::ComPtr;
    DXGI_SWAP_CHAIN_DESC description{};
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<ID3D11Texture2D> buffer;
    ComPtr<ID3D11RenderTargetView> target;
    if(FAILED(chain->GetDesc(&description))||FAILED(chain->GetDevice(IID_PPV_ARGS(&device)))||
       FAILED(chain->GetBuffer(0,IID_PPV_ARGS(&buffer)))||
       FAILED(device->CreateRenderTargetView(buffer.Get(),nullptr,&target)))return;
    device->GetImmediateContext(&context);
    D3D11_TEXTURE2D_DESC size{};
    buffer->GetDesc(&size);
    {
        Locked locked;
        nativeWindow=description.OutputWindow;
        bufferWidth=float(size.Width);bufferHeight=float(size.Height);
    }
    TsmWindowFrame frame{sizeof frame,device.Get(),context.Get(),target.Get(),description.OutputWindow,
        float(size.Width),float(size.Height),gameScale(),0};
    const D3D11_VIEWPORT viewport{0,0,frame.width,frame.height,0,1};
    const D3D11_RECT scissor{0,0,LONG(size.Width),LONG(size.Height)};
    for(int k=0;k<count;++k){
        const int w=order[k];
        {
            Locked locked;
            if(!core.windows[w].open)continue; // A callback closed it.
            frame.front=core.front()==w;
        }
        const Output saved(context.Get());
        ID3D11RenderTargetView* view=target.Get();
        context->OMSetRenderTargets(1,&view,nullptr);
        context->RSSetViewports(1,&viewport);
        context->RSSetScissorRects(1,&scissor);
        run(w,[](const Entry& e,const void* f){e.draw(static_cast<const TsmWindowFrame*>(f),e.data);},&frame);
    }
    canvas::Cursor cursor{};
    if(!cursorArea(cursor.x,cursor.y,cursor.size)||!covered(cursor,toolActive()))return;
    const Output saved(context.Get());
    ID3D11RenderTargetView* view=target.Get();
    context->OMSetRenderTargets(1,&view,nullptr);
    context->RSSetViewports(1,&viewport);
    context->RSSetScissorRects(1,&scissor);
    drawCursor(frame.height,cursor);
}
void present(){
    try{dispatch();draw();}
    catch(...){fail("the display step failed");}
}
void display(void* device){
    if(!broken){
        __try{present();}
        __except(host->faultFilter("window layer display",GetExceptionInformation())){fail("fault in the display step");}
    }
    previousDisplay(device);
}

bool readable(const void* at,size_t size){return host->readablePtr(at,size)!=0;}
bool bytes(const unsigned char* at,const void* expected,size_t size){
    return readable(at,size)&&!memcmp(at,expected,size);
}
// Attach at the first open, so that the windows show above content of earlier plugins.
bool attachDisplay(){
    auto** table=static_cast<void**>(env.exported(tableSymbol));
    void** const slot=table+displaySlot;
    void* const current=*slot;
    DWORD protection{},ignored{};
    if(!known(current,"window display")||!VirtualProtect(slot,sizeof *slot,PAGE_READWRITE,&protection))return false;
    previousDisplay=reinterpret_cast<Display>(current);
    const bool done=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(display),current)==current;
    VirtualProtect(slot,sizeof *slot,protection,&ignored);
    return done;
}

bool message(UINT type,WPARAM key,LPARAM value){
    Locked locked;
    switch(type){
    case WM_KEYDOWN:return core.keyDown(unsigned(key),(value&(1L<<30))!=0);
    case WM_KEYUP:return core.keyUp(unsigned(key));
    case WM_CHAR:return core.character(unsigned(key));
    case WM_KILLFOCUS:case WM_CANCELMODE:core.blur();return false;
    }
    return false; // System keys such as Alt+F4 and Alt+Tab stay with Windows and the game.
}
bool filterMessage(UINT type,WPARAM key,LPARAM value){
    __try{return message(type,key,value);}
    __except(host->faultFilter("window layer keyboard",GetExceptionInformation())){fail("fault in the keyboard step");return false;}
}
// Stays installed, because another subclass can be on top.
LRESULT CALLBACK procedure(HWND window,UINT type,WPARAM key,LPARAM value){
    if(!broken&&window==subclassed&&filterMessage(type,key,value))return 0;
    return CallWindowProcW(previousProcedure,window,type,key,value);
}
void attachKeyboard(HWND window){
    previousProcedure=reinterpret_cast<WNDPROC>(GetWindowLongPtrW(window,GWLP_WNDPROC));
    subclassed=window;
    if(previousProcedure&&
       SetWindowLongPtrW(window,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(procedure)))return;
    subclassed=nullptr;
    {Locked locked;core.noKeyboard=true;core.retarget();}
    host->log("Vanilla UI Extender cannot read window messages. Mod windows get no keyboard input.");
}

void filter(unsigned char* input,HWND game){
    bool open,keyboard=false;
    HWND window;float width,height;
    {
        Locked locked;
        if(!core.active())return;
        open=core.openCount!=0;
        keyboard=open&&core.windows[core.front()].keyboard;
        window=nativeWindow?nativeWindow:game;
        width=bufferWidth;height=bufferHeight;
    }
    if(open&&attached<0){
        attached=attachDisplay();
        if(!attached){fail("cannot chain the display call");return;}
    }
    if(keyboard&&!subclassed&&window&&!core.noKeyboard)attachKeyboard(window);
    const Desktop pointer=env.desktop(window,width,height);
    windowCore::Sample sample{};
    sample.focused=pointer.focused;sample.known=pointer.known;sample.x=pointer.x;sample.y=pointer.y;
    for(int i=0;i<windowCore::buttonCount;++i){
        sample.held[i]=input[buttonFields+2*i]!=0;
        sample.pressed[i]=input[buttonFields+2*i+1]!=0;
    }
    float wheel;
    memcpy(&wheel,input+wheelField,sizeof wheel);
    sample.wheel=std::isfinite(wheel)?wheel/notch:0;
    constexpr size_t escape=1,keys=windowCore::keyCount; // Scan code of Escape.
    sample.escapeHeld=input[escape]!=0;
    sample.escapePressed=input[keys+escape]!=0;

    Locked locked;
    const auto hide=core.update(sample);
    for(int i=0;i<windowCore::buttonCount;++i)
        if(hide.button[i])input[buttonFields+2*i]=input[buttonFields+2*i+1]=0;
    if(hide.wheel)memset(input+wheelField,0,sizeof wheel);
    if(hide.escape)input[escape]=input[keys+escape]=input[2*keys+escape]=0;
    if(sample.focused)core.filterKeys(input);
}
void checkedFilter(unsigned char* input,HWND game){
    try{filter(input,game);}catch(...){fail("the input step failed");}
}
void refresh(void* input,HWND game,void* timer){
    previousRefresh(input,game,timer);
    if(broken||input!=host->exeBase+inputObjectRva)return;
    __try{checkedFilter(static_cast<unsigned char*>(input),game);}
    __except(host->faultFilter("window layer input",GetExceptionInformation())){fail("fault in the input step");}
}

// The engine getters that read the fields which this file changes.
bool inputLayout(){
    const unsigned char down[]{0x48,0x63,0xc2,0x0f,0xb6,0x04,0x08,0xc3};
    const unsigned char press[]{0x48,0x63,0xc2,0x0f,0xb6,0x84,0x08,0x00,0x01,0x00,0x00,0xc3};
    const unsigned char up[]{0x48,0x63,0xc2,0x0f,0xb6,0x84,0x08,0x00,0x02,0x00,0x00,0xc3};
    const unsigned char wheel[]{0x8b,0x81,0x30,0x03,0x00,0x00,0x89,0x42,0x08};
    if(!bytes(engine+0x4d1f0,down,sizeof down)||!bytes(engine+0x4d200,press,sizeof press)||
       !bytes(engine+0x4d210,up,sizeof up)||!bytes(engine+0x4d511,wheel,sizeof wheel))return false;
    for(unsigned char i=0;i<2*windowCore::buttonCount;++i){
        const unsigned char getter[]{0x0f,0xb6,0x81,i,0x03,0x00,0x00,0xc3};
        if(!bytes(engine+0x4d400+i*0x10,getter,sizeof getter))return false;
    }
    return true;
}
bool install(){
    // The game loads the input object and calls the refresh.
    const unsigned char call[]{0x48,0x8d,0x0d,0xe4,0x12,0x98,0x00,0xff,0x15,0x86,0x44,0x79,0x00};
    const unsigned char load[]{0x48,0x8b,0x0d,0x3a,0x33,0x1c,0x00};
    if(!host->faultFilter||!host->readablePtr||!host->findIatSlot||!host->patchIat||
       host->exeSize<inputObjectRva+inputBytes||!env.modules())return false;
    if(!bytes(host->exeBase+inputCallRva,call,sizeof call)||!inputLayout()||
       env.exported(refreshSymbol)!=engine+refreshRva)return false;
    // Check the display binding now. attachDisplay changes it later.
    auto** table=static_cast<void**>(env.exported(tableSymbol));
    swapChain=reinterpret_cast<IDXGISwapChain**>(engine+swapChainRva);
    if(!table||!readable(table+displaySlot,sizeof(void*))||env.exported(displaySymbol)!=engine+displayRva||
       !bytes(engine+displayRva+0x1f,load,sizeof load)||!readable(swapChain,sizeof *swapChain))return false;
    MEMORY_BASIC_INFORMATION page{};
    auto* fields=host->exeBase+inputObjectRva;
    if(!VirtualQuery(fields,&page,sizeof page)||page.State!=MEM_COMMIT||
       !(page.Protect&(PAGE_READWRITE|PAGE_WRITECOPY))||
       fields+inputBytes>static_cast<unsigned char*>(page.BaseAddress)+page.RegionSize)return false;
    void** const slot=host->findIatSlot(host->exeModule,"C3DDLL64.dll",refreshSymbol);
    if(slot!=reinterpret_cast<void**>(host->exeBase+refreshImportRva)||!readable(slot,sizeof *slot)||
       !known(*slot,"window input"))return false;
    previousRefresh=reinterpret_cast<Refresh>(*slot);
    void* previous{};
    if(!host->patchIat(host->exeModule,"C3DDLL64.dll",refreshSymbol,reinterpret_cast<void*>(refresh),
                       &previous,"Vanilla UI Extender window input"))return false;
    if(previous)previousRefresh=reinterpret_cast<Refresh>(previous);
    batch.reserve(2*windowCore::queueLimit);
    core.events.reserve(2*windowCore::queueLimit);
    return true;
}
bool enabled(){
    if(setting<0)
        setting=host->structSize<offsetof(TsmHost,configInt)+sizeof(host->configInt)||!host->configInt||
            host->configInt("plugins\\VanillaUIExtender.ini","WindowLayer","Enabled",1)!=0;
    return setting!=0;
}
int registerWindow(const TsmWindow* window){
    if(!window||window->structSize<sizeof(*window)||!window->draw||!window->input||!window->id||
       !*window->id||strnlen(window->id,64)==64){
        host->log("Vanilla UI Extender rejected an invalid window");return 0;
    }
    if(!enabled()){
        host->log("Vanilla UI Extender window layer is off in VanillaUIExtender.ini. Skipped window %s",window->id);
        return 0;
    }
    if(installed<0){
        installed=install();
        if(!installed)host->log("Vanilla UI Extender window layer unavailable. Check game bindings and other hooks.");
    }
    if(!installed||broken)return 0;
    bool accepted=false;
    {
        Locked locked;
        if(find(window->id)<0){
            const int w=core.add();
            if(w>=0){
                strcpy_s(entries[w].id,window->id);
                entries[w].draw=window->draw;entries[w].input=window->input;
                entries[w].close=window->close;entries[w].data=window->userData;
                accepted=true;
            }
        }
    }
    host->log(accepted?"Vanilla UI Extender accepted window %s"
                      :"Vanilla UI Extender rejected duplicate window %s or the limit is full",window->id);
    return accepted;
}
void setOpen(const char* id,int open){
    if(broken)return;
    Locked locked;
    if(open)core.open(find(id));else core.close(find(id));
}
void setAreas(const char* id,const TsmRect* areas,unsigned count){
    if(broken)return;
    Locked locked;
    core.setAreas(find(id),areas,count);
}
void setKeyboard(const char* id,int wanted){
    if(broken)return;
    Locked locked;
    core.setKeyboard(find(id),wanted!=0);
}
int isOpen(const char* id){
    if(broken)return 0;
    Locked locked;
    const int w=find(id);
    return w>=0&&core.windows[w].open;
}
}
