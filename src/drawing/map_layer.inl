// Map layers around the draw call of the game interface.
namespace mapLayer {
constexpr size_t callRva=0x4A8FC7,gameRva=0x3367F0,readyRva=0x9DEC98,cameraRva=0xA34DD0;
constexpr size_t widthRva=0x9E0374,heightRva=0x9E0370,scaleRva=0x9DC08C,projectionOffset=0xC8;
constexpr size_t managerRva=0x9E0FC0,fontRva=0x9DF338,printRva=0x8B1920,flushRva=0x8B1910;
constexpr double nearW=.1;
using DrawCall=long long(*)(void*);
using Flush=void(*)(void*,const char*);
struct Layer {
    char id[64]{};
    int phase{},order{};
    decltype(TsmMapLayer::visible) visible{};
    decltype(TsmMapLayer::draw) draw{};
    void* data{};
    bool disabled{};
};
Layer layers[32];
int count{},patched{}; // patched: 0 not tried, 1 live, -1 unavailable.
bool sealed{},passFailed{};
DrawCall previous{};
void** flushSlot{};
// Replaceable for tests. The simulated image has no engine.
struct Services {
    bool (*verify)();
    bool (*bind)();
    bool (*pass)(float,void(*)(void*),void*);
    void (*line)(float,float,float,float,float,unsigned);
    bool (*make)(canvas::Canvas&,float);
};
Services services{
    []{return host->exeBase==reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))&&verifiedModules();},
    canvas::bindDrawing,canvas::pass,canvas::rawLine,canvas::makeMap};
struct View {
    float view[16],projection[16];
    float width,height,scale;
    void* font;
    decltype(TsmMapFrame::print) print;
};
View view;
bool viewValid{};
DWORD drawing{}; // Thread that is in a layer pass.
struct Clip {double x,y,w;};
Clip transform(float px,float py,float pz){
    const float *v=view.view,*m=view.projection;
    double eye[3];
    for(int i=0;i<3;++i)eye[i]=double(px)*v[i]+double(py)*v[4+i]+double(pz)*v[8+i]+v[12+i];
    auto row=[&](int i){return eye[0]*m[i]+eye[1]*m[4+i]+eye[2]*m[8+i]+m[12+i];};
    return {row(0),row(1),row(3)};
}
bool finite(const Clip& c){return std::isfinite(c.x)&&std::isfinite(c.y)&&std::isfinite(c.w);}
void screen(const Clip& c,float& x,float& y){
    x=float((1+c.x/c.w)*view.width/2);
    y=float((1-c.y/c.w)*view.height/2);
}
int toScreen(const TsmMapFrame* f,float x,float y,float z,float* screenX,float* screenY){
    if(!f||!screenX||!screenY||!viewValid||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))return 0;
    auto c=transform(x,y,z);
    if(!finite(c)||c.w<nearW)return 0;
    float sx,sy;
    screen(c,sx,sy);
    if(!std::isfinite(sx)||!std::isfinite(sy))return 0;
    *screenX=sx;*screenY=sy;
    return 1;
}
// Clip before the perspective divide. A line with one end behind the camera keeps its visible part.
bool project(const TsmMapLine& l,float (&out)[4]){
    for(float v:{l.x1,l.y1,l.z1,l.x2,l.y2,l.z2})if(!std::isfinite(v))return false;
    auto a=transform(l.x1,l.y1,l.z1),b=transform(l.x2,l.y2,l.z2);
    if(!finite(a)||!finite(b))return false;
    const double d0[]{a.w-nearW,a.w+a.x,a.w-a.x,a.w+a.y,a.w-a.y};
    const double d1[]{b.w-nearW,b.w+b.x,b.w-b.x,b.w+b.y,b.w-b.y};
    double first=0,last=1;
    for(int i=0;i<5;++i){
        if(d0[i]<0&&d1[i]<0)return false;
        if(d0[i]<0)first=std::max(first,d0[i]/(d0[i]-d1[i]));
        else if(d1[i]<0)last=std::min(last,d0[i]/(d0[i]-d1[i]));
    }
    if(first>last)return false;
    auto at=[&](double t,float& x,float& y){
        screen({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,std::max(nearW,a.w+(b.w-a.w)*t)},x,y);
    };
    at(first,out[0],out[1]);
    at(last,out[2],out[3]);
    for(float v:out)if(!std::isfinite(v))return false;
    return true;
}
void lines(const TsmMapFrame* f,const TsmMapLine* list,unsigned n){
    // rawLine is only valid in the pass, on its thread.
    if(!f||!list||drawing!=GetCurrentThreadId())return;
    for(unsigned i=0;i<n;++i){
        const auto& l=list[i];
        float p[4];
        if(std::isfinite(l.thickness)&&l.thickness>0&&project(l,p))
            services.line(p[0],p[1],p[2],p[3],l.thickness,l.color);
    }
}
bool ready(){
    __try{return host->exeBase[readyRva]==1;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool readView(){
    __try{
        auto b=host->exeBase;
        if(b[readyRva]!=1)return false;
        auto camera=*reinterpret_cast<const unsigned char* const*>(b+cameraRva);
        if(!camera)return false;
        std::memcpy(view.view,camera,sizeof view.view);
        std::memcpy(view.projection,camera+projectionOffset,sizeof view.projection);
        view.width=float(*reinterpret_cast<const int*>(b+widthRva));
        view.height=float(*reinterpret_cast<const int*>(b+heightRva));
        view.scale=*reinterpret_cast<const float*>(b+scaleRva);
        view.font=*reinterpret_cast<void**>(b+fontRva);
        view.print=*reinterpret_cast<decltype(view.print)*>(b+printRva);
        return view.width>=1&&view.height>=1&&view.scale>=.25f&&view.scale<=4&&view.font&&view.print;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
void disable(Layer& l){
    l.disabled=true;
    host->log("Vanilla UI Extender disabled map layer %s after a callback failure",l.id);
}
// A null frame asks for visibility.
bool checked(Layer& l,const TsmMapFrame* f){
    try{
        if(f){l.draw(f,l.data);return true;}
        return !l.visible||l.visible(l.data)!=0;
    }catch(...){disable(l);return false;}
}
bool guarded(Layer& l,const TsmMapFrame* f){
    __try{return checked(l,f);}
    __except(host->faultFilter(l.id,GetExceptionInformation())){disable(l);return false;}
}
struct Job {
    TsmMapFrame frame;
    Layer* shown[32];
    int count;
};
void paint(void* data){
    auto& job=*static_cast<Job*>(data);
    drawing=GetCurrentThreadId();
    for(int i=0;i<job.count&&!canvas::active.failed;++i)guarded(*job.shown[i],&job.frame);
    drawing=0;
}
void flushText(){
    if(!flushSlot)return;
    __try{reinterpret_cast<Flush>(*flushSlot)(host->exeBase+managerRva,"Basic");}
    __except(host->faultFilter("map text",GetExceptionInformation())){flushSlot=nullptr;}
}
void phase(int which){
    // A fault of the panel pass can repeat in each frame. Stop all map drawing.
    if(passFailed)return;
    Job job{};
    for(int i=0;i<count;++i){
        auto& l=layers[i];
        if(l.phase==which&&!l.disabled&&guarded(l,nullptr))job.shown[job.count++]=&l;
    }
    if(!job.count)return;
    canvas::Canvas tools{};
    bool ok=services.make(tools,view.scale);
    if(ok){
        job.frame={sizeof(TsmMapFrame),which,view.width,view.height,view.scale,host->exeBase+managerRva,
                   view.font,view.print,&tools,toScreen,lines};
        ok=services.pass(view.height,paint,&job);
        drawing=0;
        // The game has already drawn its queued text. Text of the layers below stays queued.
        if(which==VUE_MAP_ABOVE_UI)flushText();
    }
    if(!ok){
        passFailed=true;
        host->log("Vanilla UI Extender map drawing failed");
    }
}
thread_local bool busy;
long long draw(void* world){
    if(busy)return previous(world);
    sealed=true;
    struct Guard {
        Guard(){busy=true;}
        ~Guard(){busy=false;viewValid=false;}
    } guard;
    // One camera read for both phases. It is the camera of the rendered map.
    // The interface draw can change the camera before the above phase.
    viewValid=world==host->exeBase+worldRva&&readView();
    if(viewValid)phase(VUE_MAP_BELOW_UI);
    auto result=previous(world);
    // The interface can leave the republic. Check again.
    if(viewValid&&ready())phase(VUE_MAP_ABOVE_UI);
    return result;
}
bool inGame(const unsigned char* p){
    auto at=reinterpret_cast<uintptr_t>(p),base=reinterpret_cast<uintptr_t>(host->exeBase);
    return at>=base&&at-base<host->exeSize;
}
bool executable(const unsigned char* p,size_t size){
    MEMORY_BASIC_INFORMATION m{};
    constexpr DWORD allowed=PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY;
    return VirtualQuery(p,&m,sizeof m)&&m.State==MEM_COMMIT&&(m.Protect&allowed)&&!(m.Protect&PAGE_GUARD)&&
           p+size<=static_cast<unsigned char*>(m.BaseAddress)+m.RegionSize;
}
// The game function, a module or a relay to one of these.
bool acceptTarget(unsigned char* target){
    auto game=host->exeBase+gameRva;
    if(target==game){
        host->log("Vanilla UI Extender map draw call chains to the game at %p",target);return true;
    }
    if(inGame(target))return false;
    HMODULE mod=nullptr;
    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          reinterpret_cast<LPCWSTR>(target),&mod))return known(target,"map draw call");
    if(!executable(target,14)||!host->readablePtr(target,14)||memcmp(target,"\xff\x25\x00\x00\x00\x00",6))return false;
    unsigned char* destination;
    memcpy(&destination,target+6,sizeof destination);
    if(destination==game){
        host->log("Vanilla UI Extender map draw call chains through a relay to the game at %p",destination);return true;
    }
    return !inGame(destination)&&known(destination,"map draw call relay");
}
const char* install(){
    if(!host->allocNear||!host->faultFilter||host->exeSize!=0xae9000||!services.verify())return "Game build or loader differs";
    if(!services.bind())return "Drawing bindings differ";
    auto b=host->exeBase,site=b+callRva;
    if(!known(*reinterpret_cast<void**>(b+printRva),"map text"))return "Text binding differs";
    if(site[0]!=0xe8)return "Draw call has unknown bytes";
    LONG old;
    memcpy(&old,site+1,sizeof old);
    auto target=site+5+old;
    if(!acceptTarget(target))return "Draw call has an unknown target";
    // Optional. Without it, text of the layers above can be missing.
    auto slot=host->findIatSlot(host->exeModule,"C3DDLL64.dll","?PrintAllTexts@C3D_FONTMANAGER@@QEAAXPEAD@Z");
    flushSlot=slot==reinterpret_cast<void**>(b+flushRva)&&known(*slot,"map text flush")?slot:nullptr;
    if(!flushSlot)host->log("Vanilla UI Extender map text flush unavailable");
    previous=reinterpret_cast<DrawCall>(target);
    if(!installRelay(site,reinterpret_cast<Finish>(draw),old))return "Cannot patch the draw call";
    return nullptr;
}
int registerLayer(const TsmMapLayer* p){
    bool valid=!sealed&&count<32&&p&&p->structSize>=sizeof(*p)&&p->draw&&p->id&&*p->id&&strnlen(p->id,64)<64&&
               (p->phase==VUE_MAP_BELOW_UI||p->phase==VUE_MAP_ABOVE_UI);
    int pos=0;
    for(int i=0;valid&&i<count;++i){
        const auto& l=layers[i];
        int cmp=strcmp(l.id,p->id);
        if(!cmp)valid=false;
        if(l.phase<p->phase||(l.phase==p->phase&&(l.order<p->order||(l.order==p->order&&cmp<0))))++pos;
    }
    if(!valid){
        host->log("Vanilla UI Extender rejected invalid, duplicate or late map layer");return 0;
    }
    std::move_backward(layers+pos,layers+count,layers+count+1);
    auto& l=layers[pos];
    l={};
    strcpy_s(l.id,p->id);
    l.phase=p->phase;l.order=p->order;l.visible=p->visible;l.draw=p->draw;l.data=p->userData;
    ++count;
    if(!patched){
        auto reason=install();
        patched=reason?-1:1;
        if(reason)host->log("Vanilla UI Extender map layers unavailable. %s.",reason);
        if(reason)selfProblem(L"Map layers are off. The game version or another mod does not match.");
    }
    if(patched<0){
        std::move(layers+pos+1,layers+count,layers+pos);
        --count;
        host->log("Vanilla UI Extender skipped map layer %s",p->id);
        return 0;
    }
    if(verboseLogging)host->log("Vanilla UI Extender accepted map layer %s",p->id);
    return 1;
}
}
