// Drawing tools for building sections, tabs and map layers.
namespace building {
int inClickArea(const TsmBuildingFrame*,float,float,float,float);
}
namespace canvas {
using Byte=unsigned char;
enum Kind {Section,Tab,Map};
struct Canvas:TsmCanvas {
    const Canvas* self; // A copy of the public part only must not reach the fields below.
    void* window;
    int kind;
};
using Begin=void(*)(void*,const char*,bool);
using End=void(*)(void*);
using Rotation=void(*)(float*,const float*);
constexpr size_t panelRva=0xa08070,whiteRva=0xa2abe8,shaderRva=0xa34dc8,inputRva=0xa9ec50;
constexpr size_t stateOffset=0x288,stateSize=0x38,centreOffset=0x29c,rotationOffset=0x2a8,tintOffset=0x2ac,
                 whiteOffset=0x2bc,zoomCentreOffset=0x6730,zoomOffset=0x673c,clipOffset=0x6740;
Chain beginImport,drawImport,endImport,rotationImport,mouseImport,takeImport,centreImport;
int drawing{}; // 0 not tried, 1 ready, -1 unavailable
struct Active {
    bool on;
    float zoom,zoomX,zoomY;
    DrawPanel draw;
    Rotation rotation;
} active{};

bool resolveDrawing(){
    if(!host->findIatSlot||host->exeSize!=0xae9000||
       host->exeBase!=reinterpret_cast<Byte*>(GetModuleHandleW(nullptr))||!verifiedModules())return false;
    if(!beginImport.resolve("?BeginDraw@C3D_PANEL2D@@QEAAXPEBD_N@Z",0xbc920,0x8b19b8,"canvas pass")||
       !drawImport.resolve("?Draw@C3D_PANEL2D@@QEAAXMMMMM_N@Z",0xbb3c0,0x8b1900,"canvas draw")||
       !endImport.resolve("?EndDraw@C3D_PANEL2D@@QEAAXXZ",0xbca90,0x8b1998,"canvas pass end")||
       !rotationImport.resolve("?C3DVec3GetRotationXY@@YAXPEAVC3DVECTOR3@@PEBV1@@Z",0xa1510,0x8b2050,"canvas rotation"))
        return false;
    // Input and centred text are optional. Drawing works without them.
    if(!mouseImport.resolve("?GetMouseSolid@C3D_INPUT@@QEAA?AVC3DVECTOR3@@XZ",0x7cc80,0x8b1908,"canvas pointer"))
        mouseImport.slot=nullptr;
    if(!takeImport.resolve("?GetMouseLeftPressAOff@C3D_INPUT@@QEAA_NXZ",0x4d530,0x8b1950,"canvas press"))
        takeImport.slot=nullptr;
    if(!centreImport.resolve("?PrintCenterUnicode@C3D_FONTMANAGER@@QEAAXPEAVC3D_FONT@@MMKPEB_WZZ",
                             0x57b60,0x8b1928,"canvas centred text"))centreImport.slot=nullptr;
    return true;
}
bool bindDrawing(){
    if(!drawing){
        drawing=resolveDrawing()?1:-1;
        if(drawing<0)host->log("Vanilla UI Extender drawing tools unavailable. Check game version and draw imports.");
    }
    return drawing>0;
}
void* import(Chain& chain){return chain.slot?chain.get():nullptr;}

template<class... T> bool finite(T... values){return (std::isfinite(values)&&...);}
bool area(float x,float y,float width,float height){
    return finite(x,y,width,height,x+width,y+height)&&width>0&&height>0;
}
void bindTexture(void* texture){
    auto methods=*static_cast<void***>(texture);
    reinterpret_cast<SetTexture>(methods[14])(texture,0,*reinterpret_cast<void**>(host->exeBase+shaderRva));
}
void bindWhite(){bindTexture(*reinterpret_cast<void**>(host->exeBase+whiteRva));}
// The position of a panel quad is its centre.
void quad(DrawPanel draw,float x,float y,float width,float height,float angle,unsigned color,
          float u0,float v0,float u1,float v1){
    auto panel=host->exeBase+panelRva;
    // Screen coordinates must not follow the panel zoom.
    if(active.on&&active.zoom>1){
        x=active.zoomX+(x-active.zoomX)/active.zoom;
        y=active.zoomY+(y-active.zoomY)/active.zoom;
        width/=active.zoom;height/=active.zoom;
    }
    PanelState geometry{width,height,{x,y,0}};
    const float tint[4]{(color>>16&255)/255.f,(color>>8&255)/255.f,(color&255)/255.f,(color>>24)/255.f};
    memcpy(panel+stateOffset,&geometry,sizeof geometry);
    memcpy(panel+rotationOffset,&angle,sizeof angle);
    memcpy(panel+tintOffset,tint,sizeof tint);
    draw(panel,u0,v0,u1,v1,0,true);
}
void segment(DrawPanel draw,Rotation rotation,float x1,float y1,float x2,float y2,float thickness,unsigned color){
    float dx=x2-x1,dy=y2-y1,length=std::sqrt(dx*dx+dy*dy);
    if(!finite(x1,y1,x2,y2,thickness,length)||!(length>0&&thickness>0))return;
    float direction[3]{dx/length,0,-dy/length};
    rotation(direction,direction);
    // The extra length closes the joints. The middle of the white texture is opaque.
    quad(draw,(x1+x2)/2,(y1+y2)/2,thickness,length+thickness,direction[1],color,.5f,.5f,.5f,.5f);
}
void rawLine(float x1,float y1,float x2,float y2,float thickness,unsigned color){
    if(active.on)segment(active.draw,active.rotation,x1,y1,x2,y2,thickness,color);
}
void prepare(Byte* panel){
    memset(panel+centreOffset,0,12);
    memset(panel+whiteOffset,0,4);
}
bool pass(float screenHeight,void(*body)(void*),void* data){
    if(!body||active.on||!finite(screenHeight)||!(screenHeight>0)||!bindDrawing())return false;
    auto begin=reinterpret_cast<Begin>(import(beginImport));
    auto draw=reinterpret_cast<DrawPanel>(import(drawImport));
    auto end=reinterpret_cast<End>(import(endImport));
    auto rotation=reinterpret_cast<Rotation>(import(rotationImport));
    if(!begin||!draw||!end||!rotation)return false;
    auto panel=host->exeBase+panelRva;
    Byte state[stateSize],clip[16];
    bool saved=false,began=false,good=true;
    __try{
        if(!*reinterpret_cast<void**>(host->exeBase+whiteRva)||
           !*reinterpret_cast<void**>(host->exeBase+shaderRva))return false;
        memcpy(state,panel+stateOffset,sizeof state);
        memcpy(clip,panel+clipOffset,sizeof clip);
        saved=true;
        prepare(panel);
        const float open[]{-screenHeight,2*screenHeight,0,0};
        memcpy(panel+clipOffset,open,sizeof open);
        begin(panel,nullptr,false);
        began=true;
        bindWhite();
        active={true,1,0,0,draw,rotation};
        memcpy(&active.zoomX,panel+zoomCentreOffset,4);
        memcpy(&active.zoomY,panel+zoomCentreOffset+4,4);
        memcpy(&active.zoom,panel+zoomOffset,4);
        body(data);
    }__except(EXCEPTION_EXECUTE_HANDLER){good=false;}
    active={};
    if(began){
        __try{end(panel);}
        __except(EXCEPTION_EXECUTE_HANDLER){good=false;}
    }
    if(saved){
        __try{
            memcpy(panel+clipOffset,clip,sizeof clip);
            memcpy(panel+stateOffset,state,sizeof state);
        }__except(EXCEPTION_EXECUTE_HANDLER){good=false;}
    }
    if(!good)host->log("Vanilla UI Extender drawing pass failed");
    return good;
}

// The game shows this buffer as the tooltip of the current frame.
void setTooltip(Byte* world,const wchar_t* text){
    wcsncpy_s(reinterpret_cast<wchar_t*>(world+0xd640),0x800,text,_TRUNCATE);
}
const Canvas* own(const TsmCanvas* c){
    auto tools=static_cast<const Canvas*>(c);
    return tools&&tools->self==tools&&drawing>0?tools:nullptr;
}
// Run one operation and then restore the panel state of the game.
template<class Body> bool operate(const Canvas& tools,Body body){
    if(tools.kind==Map&&!active.on)return false;
    auto draw=reinterpret_cast<DrawPanel>(import(drawImport));
    if(!draw)return false;
    auto panel=host->exeBase+panelRva;
    Byte state[stateSize];
    bool saved=false,good=false;
    __try{
        if(*reinterpret_cast<void**>(host->exeBase+whiteRva)&&*reinterpret_cast<void**>(host->exeBase+shaderRva)){
            memcpy(state,panel+stateOffset,sizeof state);
            saved=true;
            prepare(panel);
            good=body(draw);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){
        good=false;
        // A lasting fault repeats in each frame. Do not fill the log.
        static int faults{};
        if(faults<8){++faults;host->log("Vanilla UI Extender drawing operation failed");}
    }
    if(saved){
        __try{memcpy(panel+stateOffset,state,sizeof state);}
        __except(EXCEPTION_EXECUTE_HANDLER){good=false;}
    }
    return good;
}
void fillRect(const TsmCanvas* c,float x,float y,float width,float height,unsigned color){
    auto tools=own(c);
    if(!tools||!area(x,y,width,height))return;
    operate(*tools,[&](DrawPanel draw){
        bindWhite();
        quad(draw,x+width/2,y+height/2,width,height,0,color,.5f,.5f,.5f,.5f);
        return true;
    });
}
void line(const TsmCanvas* c,float x1,float y1,float x2,float y2,float thickness,unsigned color){
    auto tools=own(c);
    auto rotation=reinterpret_cast<Rotation>(tools?import(rotationImport):nullptr);
    if(!rotation||!finite(x1,y1,x2,y2,thickness)||!(thickness>0)||(x1==x2&&y1==y2))return;
    operate(*tools,[&](DrawPanel draw){
        bindWhite();
        segment(draw,rotation,x1,y1,x2,y2,thickness,color);
        return true;
    });
}
struct Texture {
    char path[512];
    void* object;
};
Texture textures[64]{};
int textureCount{};
bool texturesSealed{};
void image(const TsmCanvas* c,int handle,float x,float y,float width,float height,unsigned color){
    auto tools=own(c);
    if(!tools||handle<1||handle>textureCount||!textures[handle-1].object||!area(x,y,width,height))return;
    operate(*tools,[&](DrawPanel draw){
        bindTexture(textures[handle-1].object);
        quad(draw,x+width/2,y+height/2,width,height,0,color,0,0,1,1);
        bindWhite();
        return true;
    });
}
int hover(const TsmCanvas* c,float x,float y,float width,float height){
    auto tools=own(c);
    if(!tools||tools->kind==Map||!area(x,y,width,height))return 0;
    __try{
        if(tools->kind==Section){
            TsmBuildingFrame frame{};
            frame.window=tools->window;
            return building::inClickArea(&frame,x,y,width,height);
        }
        auto get=reinterpret_cast<MousePosition>(import(mouseImport));
        if(!get||host->exeBase[worldRva+0xff3])return 0;
        Point3 mouse{};
        get(host->exeBase+inputRva,&mouse);
        return mouse.x>=x&&mouse.x<x+width&&mouse.y>=y&&mouse.y<y+height;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
bool takePress(){
    auto take=reinterpret_cast<Press>(import(takeImport));
    if(!take)return false;
    __try{return take(host->exeBase+inputRva);}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
int press(const TsmCanvas* c,float x,float y,float width,float height){
    return hover(c,x,y,width,height)&&takePress();
}
int button(const TsmCanvas* c,float x,float y,float width,float height,const wchar_t* label){
    auto tools=own(c);
    if(!tools||!label||!area(x,y,width,height))return 0;
    const bool over=hover(c,x,y,width,height)!=0;
    const bool drawn=operate(*tools,[&](DrawPanel draw){
        auto base=host->exeBase;
        auto texture=*reinterpret_cast<void**>(base+worldRva+0xb058);
        if(!texture)return false;
        bindTexture(texture);
        quad(draw,x+width/2,y+height/2,width,height,0,over?0xffffffffU:0xd1ffffffU,0,0,1,1);
        auto font=*reinterpret_cast<void**>(base+0x9df338);
        auto centre=reinterpret_cast<decltype(TsmBuildingFrame::print)>(import(centreImport));
        auto print=centre?centre:*reinterpret_cast<decltype(TsmBuildingFrame::print)*>(base+0x8b1920);
        // The game measures the x of centred text from the middle of the screen.
        const float middle=*reinterpret_cast<int*>(base+0x9e0374)*.5f;
        if(font&&print)print(base+0x9e0fc0,font,centre?x+width/2-middle:x+8*tools->scale,
                             y+(height-22*tools->scale)/2,0xff990000U,L"%ls",label);
        // Text can bind the font texture.
        bindWhite();
        return true;
    });
    return drawn&&over&&takePress();
}
void tooltip(const TsmCanvas* c,const wchar_t* text){
    auto tools=own(c);
    if(!tools||tools->kind==Map||!text)return;
    __try{setTooltip(host->exeBase+worldRva,text);}
    __except(EXCEPTION_EXECUTE_HANDLER){}
}
const TsmCanvas* make(Canvas& tools,int kind,float scale,void* window){
    if(!finite(scale)||!(scale>0)||!bindDrawing())return nullptr;
    tools={};
    static_cast<TsmCanvas&>(tools)={sizeof(TsmCanvas),scale,fillRect,line,image,hover,press,button,tooltip};
    tools.self=&tools;
    tools.window=window;
    tools.kind=kind;
    return &tools;
}
bool makeMap(Canvas& tools,float scale){return make(tools,Map,scale,nullptr)!=nullptr;}
void drawTab(TsmPlaceFrame& f,void(*body)(const TsmPlaceFrame*,void*),void* data){
    Canvas tools{};
    f.canvas=make(tools,Tab,f.scale,nullptr);
    body(&f,data);
    f.canvas=nullptr;
}

// The game draws its cursor before the mod windows, so they cover it. Draw the same art again.
// The code at 0x345DB9 uses the texture at world+0xB808 with size 40 and offset 20.
// World+0xD4C8 is the active tool.
bool toolActive(){return *reinterpret_cast<void**>(host->exeBase+worldRva+0xd4c8)!=nullptr;}
bool cursorArea(float& x,float& y,float& size){
    if(!bindDrawing())return false;
    auto get=reinterpret_cast<MousePosition>(import(mouseImport));
    if(!get)return false;
    __try{
        const float scale=*reinterpret_cast<float*>(host->exeBase+0x9dc08c);
        Point3 mouse{};
        get(host->exeBase+inputRva,&mouse);
        x=mouse.x;y=mouse.y;size=40*scale;
        return finite(x,y,size)&&size>0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
struct Cursor {float x,y,size;};
void cursorBody(void* data){
    auto& c=*static_cast<Cursor*>(data);
    auto texture=*reinterpret_cast<void**>(host->exeBase+worldRva+0xb808);
    if(!texture)return;
    bindTexture(texture);
    quad(active.draw,c.x+c.size/2,c.y+c.size/2,c.size,c.size,0,0xffffffffU,0,0,1,1);
    bindWhite();
}
bool drawCursor(float screenHeight,Cursor cursor){return pass(screenHeight,cursorBody,&cursor);}

// Replaced by tests.
bool(*loaderReady)()=ensureIcons;
bool texturePath(const char* path){
    if(!path)return false;
    const size_t length=strnlen(path,512);
    if(length<5||length>=512||path[0]=='/'||_stricmp(path+length-4,".png")||strstr(path,".."))return false;
    for(size_t i=0;i<length;++i)
        if(static_cast<unsigned char>(path[i])<32||strchr("\\:*?\"<>|",path[i]))return false;
    return true;
}
bool textureFile(const char* path){
    wchar_t file[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!n||n>=MAX_PATH)return false;
    auto leaf=wcsrchr(file,L'\\');
    if(!leaf)return false;
    ++leaf;
    if(_snwprintf_s(leaf,MAX_PATH-size_t(leaf-file),_TRUNCATE,L"media_soviet\\%hs",path)<0)return false;
    auto attributes=GetFileAttributesW(file);
    if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&FILE_ATTRIBUTE_DIRECTORY)){
        host->log("Vanilla UI Extender missing texture %ls",file);return false;
    }
    return true;
}
int registerTexture(const char* path){
    if(!texturePath(path)){host->log("Vanilla UI Extender rejected invalid texture path");return 0;}
    for(int i=0;i<textureCount;++i)if(!strcmp(textures[i].path,path))return i+1;
    if(texturesSealed||textureCount==64){
        host->log("Vanilla UI Extender rejected late or excess texture %s",path);return 0;
    }
    if(!textureFile(path))return 0;
    if(!loaderReady()){
        host->log("Vanilla UI Extender textures unavailable. Check game version and hooks.");return 0;
    }
    strcpy_s(textures[textureCount].path,path);
    textures[textureCount].object=nullptr;
    return ++textureCount;
}
// The game can load its interface textures again. Replace each pointer then.
void loadTextures(void* manager,CreateTexture create){
    texturesSealed=true;
    for(int i=0;i<textureCount;++i){
        auto& t=textures[i];
        t.object=create(manager,t.path);
        if(!t.object){host->log("Vanilla UI Extender cannot load %s",t.path);continue;}
        auto methods=*static_cast<void***>(t.object);
        reinterpret_cast<LoadTexture>(methods[2])(t.object,t.path,0,0,1,0);
    }
}
}
