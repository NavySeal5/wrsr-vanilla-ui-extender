#include <cassert>
#include <cstdarg>
#include <string>
#include "plugin.cpp"
extern "C" float testHeading(unsigned,void(*)(),float);
extern "C" void testList(void*,unsigned char*,float*,void*,bool);
extern "C" void testStoreHeading(void*,unsigned char*,float*);

namespace {
unsigned char image[0xae9000],window[0x698],second[0x698],site[0x608],def[0x36c];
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
        float edge=*x-16;
        water(context,w,site,&edge,y);
    }
}
void topRoutes(TsmHost& stub){
    using namespace building;
    // Simulate the game's list calls. A Top registration has no named anchor.
    for(unsigned i=0;i<std::size(listSites);++i){
        const auto& s=listSites[i];
        assert(s.entry&&s.length>=14&&s.length<=sizeof s.bytes&&s.heading+sizeof s.bytes<sizeof image);
        memcpy(image+s.heading,s.bytes,s.length);
        if(!s.call)continue;
        unsigned target=i<mechanismStart?0x79c040:i<storeStart?0x7e2870:0x73cdb0;
        unsigned offset=target-s.call-5;
        image[s.call]=0xe8;
        memcpy(image+s.call+1,&offset,sizeof offset);
    }
    stub.installInlineHook=[](void* sitePtr,void*,void** resume,const Byte*,size_t,const char*){
        assert(!*resume);
        *resume=sitePtr;
        return 1;
    };
    auto call=listSites[35].call;
    image[call]=0;
    installRoutes(VUE_TOP,"");
    assert(!listResume[35]&&!listResume[61]);
    image[call]=0xe8;
    installRoutes(VUE_TOP,"");
    for(unsigned i=0;i<std::size(listSites);++i)
        assert(bool(listResume[i])==bool(listSites[i].call));
    installListSites(false,"workers");
    installListSites(false,"mechanisms");
    assert(listResume[workerExit]&&listResume[mechanismExit]);
    stub.installInlineHook=nullptr;
    puts("PASS Top installs all heading hooks once without a named anchor");
}
void placementTests(){
    using namespace building;
    sealed=false;count=0;
    previous=reinterpret_cast<void*>(utilities);
    oldPower=reinterpret_cast<void*>(+[](void*,Byte*,const float*,float* y){trace+=L'E';*y+=10;});
    oldWater=reinterpret_cast<void*>(+[](void*,Byte*,void*,const float* x,float* y){assert(*x==84);trace+=L'W';*y+=10;});
    oldStorage=reinterpret_cast<void*>(+[](void*,Byte*,Byte*,float*,float* y,int,bool,float,int,int,int index,float,float dy,float,bool,bool){
        assert(dy==0);
        if(index==0)assert(*y==74);
        trace+=L'S';
        if(image[0x5d8]) *y+=10;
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
    for(int i=0;i<2;++i){
        startList(61,image,window,&x,&y,nullptr);
        trace+=L'|'; // Native heading, before the storage renderer.
        storageBlock(0x7dbcf5,image,window,site,&x,&y,0,true,0,0,0,i,0,0,0,true,true);
    }
    layout(image,window,&x,&y);
    assert(trace==L"T|SR|SEPMADWHFB"&&y==306);
    trace.clear();y=50;
    image[0x5d8]=0;
    storageBlock(0x76c647,image,window,site,&x,&y,0,true,0,0,0,9,0,0,0,true,true);
    layout(image,window,&x,&y);
    assert(trace==L"TSRFB"&&y==146);
    // An unavailable heading hook must not put Top inside a storage block.
    trace=L"|";y=50;
    storageBlock(0x7dbcf5,image,window,site,&x,&y,0,true,0,0,0,1,0,0,0,true,true);
    layout(image,window,&x,&y);
    assert(trace==L"|SRTFB"&&y==146);
    trace.clear();y=50;
    layout(image,window,&x,&y);
    assert(trace==L"TFB"&&y==122);
    trace.clear();y=50;
    image[0x5d8]=1;
    storageBlock(0x7dce51,image,window,site,&x,&y,0,true,0,0,0,-1,0,0,0,true,true);
    layout(image,window,&x,&y);
    assert(trace==L"TLSREPMADWHFB"&&y==320);
    sealed=false;count=0;
    previous=reinterpret_cast<void*>(+[](void* context,Byte* w,const float* column,float* cursor){
        float left=*column;
        sharedBlock<0>(context,&left,cursor,w);
        sharedBlock<1>(context,&left,cursor,w);
        sharedBlock<2>(context,&left,cursor,w);
        sharedBlock<3>(context,&left,cursor,w);
    });
    const char* beforeIds[]{"pre0","pre1","pre2","pre3"};
    const char* afterIds[]{"post0","post1","post2","post3"};
    for(unsigned i=0;i<4;++i){
        assert(!addAt(sharedNames[i],L"X",VUE_BOTTOM,nullptr));
        assert(addAt(beforeIds[i],L"<",VUE_BEFORE,sharedNames[i]));
        assert(addAt(afterIds[i],L">",VUE_AFTER,sharedNames[i]));
        oldBlock[i]=reinterpret_cast<void*>(+[](void*,float*,float* cursor,Byte*){
            if(!image[0x5d8])return;
            void(*entries[])()={officesVisible,maintenanceVisible,garbageVisible,vehiclesVisible};
            unsigned index=activeBlock->index;
            float start=*cursor;
            float cached=testHeading(index,entries[index],start);
            assert(*cursor==start+24&&cached==(index>=2?*cursor:start));
            assert(visibleBlock(index)==0);
            trace+=L"DMGV"[index];
            *cursor+=10;
        });
    }
    assert(addAt("missing",L"F",VUE_AFTER,"maintenance",1,VUE_FALLBACK_BOTTOM));
    trace.clear();y=50;
    layout(image,window,&x,&y);
    assert(trace==L"<D><M>F<G><V>"&&y==306);
    image[0x5d8]=0;
    trace.clear();y=50;
    layout(image,window,&x,&y);
    assert(trace==L"F"&&y==74);
    puts("PASS shared headings, cached coordinates, hidden blocks and fallback");
    sealed=false;count=0;
    previous=reinterpret_cast<void*>(utilities);
    for(unsigned i=0;i<3;++i){
        assert(!addAt(assignmentNames[i],L"X",VUE_BOTTOM,nullptr));
        assert(addAt(beforeIds[i],L"<",VUE_BEFORE,assignmentNames[i]));
        assert(addAt(afterIds[i],L">",VUE_AFTER,assignmentNames[i]));
    }
    assert(addAt("top",L"T",VUE_TOP,nullptr));
    assert(addAt("tail",L"F",VUE_AFTER,"distribution_thresholds",1,VUE_FALLBACK_BOTTOM));
    oldResources=reinterpret_cast<void*>(+[](void* c,float* col,float* row,Byte* w,void* list,int mode,bool flag){
        assert(c==image&&w==window&&list==site&&mode==1&&flag&&*col==100&&*row==98);
        trace+=L'R';*row+=10;
    });
    oldAssignments=reinterpret_cast<void*>(+[](void* c,float* col,float* row,Byte* w,void* list,const void* label){
        assert(c==image&&w==window&&list==site&&label==def&&*col==100&&*row==156);
        trace+=L'A';*row+=10;
    });
    oldThresholds=reinterpret_cast<void*>(+[](void* c,float col,float row,Byte* w){
        assert(c==image&&w==window&&col==100&&row==98);
        trace+=L'D';return 10.f;
    });
    trace.clear();y=50;
    resources(image,&x,&y,window,site,1,true);
    assignments(image,&x,&y,window,site,def);
    layout(image,window,&x,&y);
    assert(trace==L"T<R><A>F"&&y==214);
    trace.clear();y=50;
    y+=thresholds(image,x,y,window);
    assert(!pass.cursor&&y==156);
    storageBlock(0x7dce51,image,window,site,&x,&y,0,true,0,0,0,-1,0,0,0,true,true);
    layout(image,window,&x,&y);
    assert(trace==L"T<D>FS"&&y==156);
    trace.clear();y=50;
    layout(image,window,&x,&y);
    assert(trace==L"TF"&&y==98);
    puts("PASS building and resource assignments, threshold height, storage handoff and missing blocks");
    sealed=false;count=0;
    const wchar_t* left[]{L"W",L"M",L"I",L"O"};
    const wchar_t* right[]{L"w",L"m",L"i",L"o"};
    for(unsigned i=0;i<4;++i){
        assert(!addAt(listNames[i],L"X",VUE_BOTTOM,nullptr));
        assert(addAt(beforeIds[i],left[i],VUE_BEFORE,listNames[i]));
        assert(addAt(afterIds[i],right[i],VUE_AFTER,listNames[i]));
    }
    float frame[44]{50,0,100};
    Byte* frameWindow=window;
    memcpy(frame+34,&frameWindow,sizeof frameWindow);
    trace.clear();
    testList(image,window,frame,image+0x7b99cf,false);
    testList(image,window,frame,image+0x7b9ba1,true);
    layout(image,window,&x,frame);
    assert(trace==L"WwMm"&&frame[0]==146);
    trace.clear();frame[0]=50;frame[1]=100;
    memcpy(frame+42,&frameWindow,sizeof frameWindow);
    site[0x84]=1;
    testStoreHeading(image,site,frame);
    storageBlock(0x7dbcf5,image,window,site,frame+1,frame,0,true,0,0,0,1,0,0,0,true,true);
    layout(image,window,&x,frame);
    assert(trace==L"ISi"&&frame[0]==98);
    for(unsigned i=0;i<storeStart;++i){
        trace.clear();y=50;
        startList(i,image,window,&x,&y,nullptr);
        unsigned exitIndex=i<mechanismStart?workerExit:mechanismExit;
        finishList(exitIndex,0x7da585); // Engineers
        finishList(exitIndex,0x778c11); // Other vehicles
        trace+=L'|';
        finishList(exitIndex,listSites[i].call+5);
        layout(image,window,&x,&y);
        assert(trace==(i<mechanismStart?L"W|w":L"M|m")&&y==98);
    }
    auto storeRow=[&](bool in,bool out,int index){
        site[0x84]=in;site[0x85]=out;
        if(index>=0)startList(storeStart,image,window,&x,&y,site);
        storageBlock(index<0?0x7dce51:0x75363c,image,window,site,&x,&y,0,true,0,0,0,index,0,0,0,true,true);
    };
    trace.clear();y=50;
    storeRow(false,true,1);
    storeRow(false,true,2);
    storeRow(true,true,3);
    storeRow(true,false,4);
    layout(image,window,&x,&y);
    assert(trace==L"OSoSISiS"&&y==146);
    trace.clear();y=50;
    site[0x88]=5;storeRow(true,false,1);
    site[0x88]=0;storeRow(false,false,2);
    layout(image,window,&x,&y);
    assert(trace==L"SS"&&y==50);
    trace.clear();y=50;image[0x5d8]=1;
    storeRow(true,false,-1);storeRow(false,true,-1);
    image[0x5d8]=0;
    layout(image,window,&x,&y);
    assert(trace==L"ISiOSo"&&y==166);
    sealed=false;count=0;
    TsmBuildingSection modules{sizeof modules,"modules",L"Modules",100,nullptr,
        [](const TsmBuildingFrame* f,void*){assert(f->y==74);return 40.f;},nullptr};
    assert(add(&modules,VUE_TOP,nullptr,VUE_SKIP));
    for(unsigned i=0;i<storeStart;++i){
        trace.clear();y=50;
        startList(i,image,window,&x,&y,nullptr);
        assert(trace==L"M"&&y==74);
        trace+=L'|';
        finishList(i<mechanismStart?workerExit:mechanismExit,listSites[i].call+5);
        startList(61,image,window,&x,&y,nullptr);
        storageBlock(0x7dbcf5,image,window,site,&x,&y,0,true,0,0,0,1,0,0,0,true,true);
        layout(image,window,&x,&y);
        assert(trace==L"M|S"&&y==74);
    }
    for(int direction=0;direction<3;++direction){
        trace.clear();frame[0]=50;
        site[0x84]=direction==0;site[0x85]=direction==1;
        press=direction!=1;
        testStoreHeading(image,direction==2?nullptr:site,frame);
        float expected=direction==2?74.f:114.f;
        assert(trace==L"M"&&frame[0]==expected);
        trace+=L'|';
        frame[0]+=24;
        storageBlock(0x7dbcf5,image,window,site,frame+1,frame,0,true,0,0,0,1,0,0,0,true,true);
        layout(image,window,&x,frame);
        assert(trace==L"M|S"&&frame[0]==expected+24);
    }
    puts("PASS Top alone precedes import, export and plain storage, expanded and collapsed");
    puts("PASS worker and mechanism bridges, list isolation, storage directions, repeated and collapsed stores");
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
Point3 clickMouse{};
void testClickArea(){
    using namespace building;
    auto panel=image+0xa08070;
    auto set=[&](size_t offset,float v){memcpy(panel+offset,&v,sizeof v);};
    auto clip=[&](float top,float bottom,float offset,float zoom,float centre){
        set(0x6740,top);set(0x6744,bottom);set(0x674c,offset);set(0x673c,zoom);set(0x6734,centre);
    };
    pointer.last=reinterpret_cast<void*>(+[](void* input,Point3* p){
        assert(input==image+0xa9ec50);
        *p=clickMouse;
        return p;
    });
    pointer.slot=&pointer.last;
    unsigned char win[0x698]{};
    win[0x20]=1;
    *reinterpret_cast<Byte**>(win+0x240)=site;
    TsmBuildingFrame f{};
    float column=100,row=200;
    assert(makeFrame(f,image,win,&column,&row)&&f.inClickArea);
    auto at=[&](float x,float y){
        clickMouse={x,y,0};
        return f.inClickArea(&f,100,200,50,20)!=0;
    };
    clip(0,1000,0,1,500); // Unscrolled.
    assert(at(100,200)&&at(149.9f,219.9f)&&!at(99.9f,210)&&!at(150,210)&&!at(120,199.9f)&&!at(120,220));
    clip(0,1000,-100,1,500); // The drawn position is 100 pixels above the layout position.
    assert(at(120,110)&&!at(120,210));
    assert(at(100,100)&&!at(100,99.9f)&&!at(100,120));
    clip(105,115,-100,1,500); // Partly hidden rectangle.
    assert(at(120,105)&&at(120,115)&&!at(120,104)&&!at(120,116));
    // Zoom 2 about 500: top 300, bottom 700 and offset -200 become 400, 600 and -100.
    clip(300,700,-200,2,500);
    auto zoomed=[&](float y){
        clickMouse={120,y,0};
        return f.inClickArea(&f,100,500,50,20)!=0;
    };
    assert(zoomed(400)&&zoomed(419)&&!zoomed(420)&&!zoomed(399)&&!zoomed(500));
    clip(0,1000,0,1,500);
    win[0x20]=0;
    assert(!at(120,210));
    win[0x20]=1;
    constexpr float nan=std::numeric_limits<float>::quiet_NaN();
    clickMouse={120,210,0};
    assert(f.inClickArea(&f,100,200,50,20));
    assert(!f.inClickArea(nullptr,100,200,50,20));
    auto noWindow=f;noWindow.window=nullptr;
    assert(!f.inClickArea(&noWindow,100,200,50,20));
    assert(!f.inClickArea(&f,nan,200,50,20)&&!f.inClickArea(&f,100,nan,50,20));
    assert(!f.inClickArea(&f,100,200,nan,20)&&!f.inClickArea(&f,100,200,50,nan));
    assert(!f.inClickArea(&f,100,200,0,20)&&!f.inClickArea(&f,100,200,50,-1));
    clip(0,1000,nan,1,500);
    assert(!at(120,210));
    clip(0,1000,0,1,500);
    assert(!at(nan,210));
    pointer.slot=nullptr;
    assert(!at(120,210));
    TsmBuildingFrame unbound{};
    assert(makeFrame(unbound,image,win,&column,&row)&&!unbound.inClickArea);
    puts("PASS click area with scroll, visible area, zoom, edges, inactive window and bad input");
}
extern "C" int testAction(void*,unsigned char*,int,int);
void testActions(){
    namespace ba=buildingActions;
    static int clicks{},draws{},checks{};
    unsigned char win[0x6c5]{};
    *reinterpret_cast<unsigned char**>(win+0x240)=site;
    TsmBuildingAction a{sizeof(a),"heat",L"Heat",0,
        [](const TsmBuildingFrame* f,void*){++checks;return int(f->buildingType==7);},
        [](const TsmBuildingFrame* f,void*){assert(f->building==site);++clicks;},nullptr};
    assert(ba::add(&a)&&!ba::add(&a));
    a.id="../bad";assert(!ba::add(&a));
    a.id="missing";assert(ba::add(&a));
    void* methods[15]{};
    methods[14]=reinterpret_cast<void*>(+[](void*,int,void*){});
    void** table=methods;
    ba::buttons[0].texture=&table;
    *reinterpret_cast<void**>(image+0xa34dc8)=site;
    auto set=[](Chain& chain,auto fn){
        chain.last=reinterpret_cast<void*>(fn);
        chain.slot=&chain.last;
    };
    set(mousePosition,+[](void*,Point3* p){return p;});
    static bool inside=true;
    static int presses{};
    set(placeCollision,+[](void*,Point3* point,float dx,float dy){
        assert(dx==4&&dy==0&&point->y==0);
        point->y=1;
        return inside;
    });
    set(placeConsume,+[](void*){++presses;return true;});
    set(panelDraw,+[](void*,float,float,float,float,float,bool){
        auto panel=reinterpret_cast<PanelState*>(image+0xa082f8);
        assert(panel->position.x==100&&panel->w==32);++draws;
    });
    win[0]=1;
    win[0x20]=1;
    image[0xff3]=1;
    assert(testAction(image,win,11,0)==1001&&draws==0);
    assert(testAction(image,win,12,1)==1002&&draws==0);
    assert(testAction(image,win,10,0)==0&&draws==1&&clicks==1);
    assert(!wcscmp(reinterpret_cast<wchar_t*>(image+0xd640),L"Heat"));
    win[0x6c4]=1;
    assert(testAction(image,win,11,0)==1000&&draws==2&&clicks==2);
    win[0x20]=0;
    assert(testAction(image,win,11,0)==1000&&draws==3&&clicks==2);
    win[0x20]=1;
    inside=false;
    assert(testAction(image,win,11,0)==1000&&draws==4&&clicks==2);
    assert(checks==6&&presses==2);
    image[0xff3]=0;
    ba::sealed=true;
    a.id="late";assert(!ba::add(&a));
    puts("PASS building action assembly, overflow, tooltip, click and inactive window");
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
    for(auto w:{window,second})*reinterpret_cast<Byte**>(w+0x240)=site;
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
    testActions();
    testClickArea();
    frame(window,true,122,3);
    assert(sections[0].disabled);
    frame(window,true,138,2);
    auto first=last;
    frame(second,false,98,2);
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
    topRoutes(stub);
    placementTests();
    puts("PASS native layout chain, filtering, independent windows, collapse, reopen, expiry and failed section isolation");
}
