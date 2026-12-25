#include <cassert>
#include <vector>
#include "plugin.cpp"

namespace {
unsigned char memory[0xab0000];
Point3 cursor;
bool down;
int calls,clicks;
float pointerOffset;
bool collision(void*,Point3* point,float,float){
    auto g=*reinterpret_cast<PanelState*>(memory+0xa082f8);
    return Cell{g.position.x,g.position.y,g.w}.contains(point->x-pointerOffset,point->y);
}
int bodies;
void tabPrint(void*,void*,float,float,unsigned,const wchar_t*,...){}
void tabBody(const TsmPlaceFrame* f,void* data){
    assert(f->structSize==sizeof(*f)&&f->place==selectedPlace);
    assert(f->x==224&&f->y>=146&&f->width==552&&f->height==360);
    assert(f->print==tabPrint&&f->font==memory&&data==&bodies);
    assert(!f->canvas); // This stand-in has no drawing bindings.
    ++bodies;
}
int nativeHits;
int tabHit=-1,rowsSeen;
unsigned char gate;
void finishRow(){
    if(gate==1)gate=2;
    ++rowsSeen;
}
void simulateRow(void* object){
    auto& row=*activeRow;
    assert(row.base&&row.extra);
    auto panel=memory+0xa08070;
    auto& g=*reinterpret_cast<PanelState*>(memory+0xa082f8);
    auto repl=static_cast<ReplacementPanel*>(object);
    auto child=row.children;
    for(int i=0;i<row.base+row.extra;++i){
        if(child){
            assert(child->end-child->begin==(row.base+row.extra)*sizeof(ChildIcon));
            if(i>=row.base)assert(reinterpret_cast<ChildIcon*>(child->begin)[i].texture==places[row.target].textures[i-row.base]);
        }
        if(row.target==VUE_OVERLAYS&&i>=row.base)
            assert(overlayTable[i]==places[row.target].textures[i-row.base]);
        if(row.target==VUE_REPLACEMENT){
            int slot=i+(i>=2?1:0); // Type 2 has no texture.
            assert(slot<=repl->count);
            if(i>=row.base)assert((slot==repl->count?repl->special:repl->types[slot].texture)==places[row.target].textures[i-row.base]);
        }
        float step=row.target==VUE_OVERLAYS?60.f:(row.target==VUE_REPLACEMENT?72.f:85.f);
        g={step,step,{140+i*step,80,0}};
        Point3 point{};
        if(tabHit<0?(i==row.base||i==0):i==tabHit)point={140+(i?i*step*row.ratio:0)+2,82,0};
        if(rowCollision(panel,&point,0,0))++nativeHits;
        assert(g.position.x+g.w<=800);
        if(row.target==VUE_REPLACEMENT)replacementDraw(panel,0,0,1,1,0,true);
    }
    assert(!row.children&&!row.replacement);
    finishRow();
}
void simulateOverlay(void* object,bool alternate){assert(!alternate);simulateRow(object);}
void render(void*,float,float,float,float,float,bool){
    ++calls;
}
bool takePress(void*){bool result=down;down=false;return result;}
Point3* getPoint(void*,Point3* out){*out=cursor;return out;}
void setIcon(void*,int,void*){}
void connect(Chain& chain,void*& slot){
    chain.slot=&slot;
    chain.last=slot;
}
}
// The game hit test uses the centre of the icon on the Settings page.
int settingsHits,nativeSettings;
bool settingsCollision(void* panel,Point3* point,float dx,float dy){
    assert(panel==memory+0xa08070&&!dx&&!dy);
    auto g=*reinterpret_cast<PanelState*>(memory+0xa082f8);
    const bool over=std::fabs(point->x-g.position.x)<g.w/2&&std::fabs(point->y-g.position.y)<g.h/2;
    settingsHits+=over;
    point->x=point->y=-1; // The game changes the point in place.
    return over;
}
void previousPanel(void* object){
    assert(object);
    ++nativeSettings;
}
std::vector<PanelState> drawn;
std::vector<float> alphas;
void recordIcon(void*,float,float,float,float,float,bool){
    drawn.push_back(*reinterpret_cast<PanelState*>(memory+0xa082f8));
    alphas.push_back(*reinterpret_cast<float*>(memory+0xa08328));
}
void testSettings(){
    static int pressed;
    static void** texture;
    static void* methods[15];
    methods[14]=reinterpret_cast<void*>(setIcon);
    texture=methods;
    auto& place=places[VUE_SETTINGS];
    place={};
    char id[]="s0";
    TsmSidebarAction a{sizeof(a),id,L"Other",0,[](void* context){
        // The callback runs after the restore of the shared state.
        assert(reinterpret_cast<PanelState*>(memory+0xa082f8)->w==7);
        assert(*reinterpret_cast<float*>(memory+0xa08328)==.5f);
        pressed=int(reinterpret_cast<intptr_t>(context));
    },nullptr};
    for(int i=0;i<8;++i){
        id[1]=char('0'+i);
        a.userData=reinterpret_cast<void*>(intptr_t(i+1));
        assert(place.add(VUE_SETTINGS,&a));
        place.textures[i]=&texture;
    }
    id[1]='8';
    assert(!place.add(VUE_SETTINGS,&a));
    place.seal();

    auto near_=[](float p,float q){return std::fabs(p-q)<.01f;};
    for(float s:{.8f,1.f,1.5f}){
        for(int native:{0,2,5})for(int i=0;i<8;++i){
            const auto c=settingsCell(i,native,100,900,s);
            const int slot=native+i;
            assert(near_(c.size,92*s)&&near_(c.x,(140+85*(slot%5))*s));
            assert(near_(c.y,slot<5?100+364*s:900+(66+92*(slot/5-1))*s));
        }
    }

    auto world=memory+worldRva;
    static Tab tab{};
    tab.title=0x44c;
    *reinterpret_cast<Tab**>(world+0xc6f0)=&tab;
    static Tab tabs[6]{};
    strcpy_s(tabs[0].key,"system");
    strcpy_s(tabs[1].key,"scripts");
    strcpy_s(tabs[2].key,"scripts_more");
    strcpy_s(tabs[3].key,"timelapse");
    auto& list=*reinterpret_cast<List*>(world+0xc6a8);
    auto begin=reinterpret_cast<uintptr_t>(tabs);
    auto& page=*reinterpret_cast<int*>(world+0xc6fc);
    auto& tool=*reinterpret_cast<int*>(world+0xada4);
    auto& content=*reinterpret_cast<float*>(world+0xae88);
    auto& height=*reinterpret_cast<int*>(memory+0x9e0370);
    auto& scale=*reinterpret_cast<float*>(memory+0x9dc08c);
    void* draw=reinterpret_cast<void*>(recordIcon);
    void* hit=reinterpret_cast<void*>(settingsCollision);
    connect(panelDraw,draw);
    connect(placeCollision,hit);
    previousSettings=previousPanel;
    auto& geometry=*reinterpret_cast<PanelState*>(memory+0xa082f8);
    auto tint=reinterpret_cast<float*>(memory+0xa0831c);

    auto reset=[&](){
        list={begin,begin+4*sizeof(Tab),begin+6*sizeof(Tab)};
        tab.title=0x44c;
        page=tool=-1;
        scale=1;
        height=1080;
        *reinterpret_cast<float*>(world+0xae80)=100;
        content=800+730; // The end of the content is at 800.
        world[0xff3]=world[0xfec]=0;
        wcscpy_s(reinterpret_cast<wchar_t*>(world+0xd640),0x800,L"");
        cursor={};
    };
    auto frame=[&](){
        geometry={7,7,{1,2,3}};
        for(int i=0;i<4;++i)tint[i]=.5f;
        drawn.clear();alphas.clear();
        const int before=nativeSettings;
        drawSettings(world);
        assert(nativeSettings==before+1);
        assert(geometry.w==7&&geometry.h==7&&geometry.position.x==1&&geometry.position.y==2);
        for(int i=0;i<4;++i)assert(tint[i]==.5f);
    };
    // Two native icons. Three icons fit the row, five go below the content.
    reset();frame();
    assert(drawn.size()==8);
    assert(drawn[0].position.x==310&&drawn[0].position.y==464&&drawn[0].w==92&&drawn[0].h==92);
    assert(drawn[2].position.x==480&&drawn[2].position.y==464);
    assert(drawn[3].position.x==140&&drawn[3].position.y==866);
    assert(drawn[7].position.x==480&&drawn[7].position.y==866);
    for(float alpha:alphas)assert(alpha==.82f);
    // No native icon, and five native icons.
    list.end=begin+sizeof(Tab);
    frame();
    assert(drawn[0].position.x==140&&drawn[5].position.x==140&&drawn[5].position.y==866);
    for(int i=1;i<6;++i)strcpy_s(tabs[i].key,"scripts"); // Six rows count as five.
    list.end=begin+6*sizeof(Tab);
    frame();
    assert(drawn[0].position.x==140&&drawn[0].position.y==866&&drawn[5].position.y==958);
    strcpy_s(tabs[2].key,"scripts_more");
    strcpy_s(tabs[4].key,"");strcpy_s(tabs[5].key,"");
    strcpy_s(tabs[3].key,"timelapse");
    // A missing texture leaves no gap.
    reset();
    place.textures[0]=nullptr;
    frame();
    assert(drawn.size()==7&&drawn[0].position.x==310);
    place.textures[0]=&texture;
    // Icons below the screen are not drawn.
    height=900;frame();
    assert(drawn.size()==3);

    // Click and tooltip. The hit area is around the centre.
    reset();
    cursor={310-45,464-45,0};
    down=true;pressed=0;
    frame();
    assert(!down&&pressed==1&&settingsHits==1&&alphas[0]==1&&alphas[1]==.82f);
    assert(world[0xfec]&&!wcscmp(reinterpret_cast<wchar_t*>(world+0xd640),L"Other"));
    pressed=0;frame();
    assert(!pressed);
    cursor={480,866,0};down=true;frame(); // Last icon of the first extra row.
    assert(!down&&pressed==8);
    cursor={225,464,0};down=true;pressed=0;frame(); // A native icon.
    assert(down&&!pressed);
    cursor={310+47,464,0};frame(); // Outside the first icon, inside the second.
    assert(pressed==0||pressed==2);
    // Blocked input.
    for(int blocked=0;blocked<2;++blocked){
        reset();
        cursor={310,464,0};down=true;pressed=0;
        if(blocked)world[0xff3]=1;
        else tool=3;
        frame();
        assert(drawn.size()==8&&down&&!pressed&&!world[0xfec]&&alphas[0]==.82f);
    }
    // No icons: other page, other tab, early exit of the game, bad list or bad scale.
    for(int state=0;state<7;++state){
        reset();
        cursor={310,464,0};down=true;pressed=0;
        if(state==0)page=0;
        if(state==1)tab.title=1500;
        if(state==2)content=60;
        if(state==3)list.end=list.begin;
        if(state==4)list.end=list.begin+sizeof(Tab)+1;
        if(state==5)list.limit=list.begin;
        if(state==6)scale=0;
        frame();
        assert(drawn.empty()&&down&&!pressed);
    }
    reset();
    *reinterpret_cast<Tab**>(world+0xc6f0)=nullptr;
    frame();
    assert(drawn.empty());
    const int before=nativeSettings;
    drawSettings(memory); // Not the world.
    assert(nativeSettings==before+1&&drawn.empty());

    // The call site. The native target must be code of a loaded module.
    auto site=memory+0x33d5a6;
    memcpy(site-3,"\x49\x8b\xce\xe8\0\0\0\0\xe9\x18\x05\x00\x00",13);
    const auto old=int32_t(reinterpret_cast<intptr_t>(previousPanel)-reinterpret_cast<intptr_t>(site+5));
    memcpy(site+1,&old,4);
    previousSettings=nullptr;
    for(int at:{-3,0,5}){
        site[at]^=1;
        assert(!installSettings()&&!previousSettings&&!memcmp(site+1,&old,4));
        site[at]^=1;
    }
    assert(installSettings()&&previousSettings==previousPanel);
    int32_t delta;
    memcpy(&delta,site+1,4);
    assert(site[0]==0xe8&&site+5+delta==memory+0xaa0000);
    void* relayTarget;
    memcpy(&relayTarget,memory+0xaa0006,sizeof relayTarget);
    assert(relayTarget==reinterpret_cast<void*>(drawSettings));
    puts("PASS Settings layout, eight icons, native rows, page checks, blocked input, single click and call site");
}
// Exercise both branches on a small stand-in for a native renderer.
void testBodyRoute(){
    auto block=static_cast<unsigned char*>(VirtualAlloc(nullptr,12288,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    assert(block);
    TsmHost stub{};
    stub.exeBase=block;
    stub.allocNear=[](unsigned char* site,size_t){return site+4096;};
    host=&stub;
    constexpr char body[]="\xb8\x01\x00\x00\x00\xc3";
    constexpr char done[]="\xb8\x02\x00\x00\x00\xc3\x90\x90";
    memcpy(block,body,6);
    memcpy(block+16,done,8);
    DWORD old;
    assert(VirtualProtect(block,4096,PAGE_EXECUTE_READ,&old));
    BodyRoute route;
    assert(!route.install(0,done,5,16,done));
    assert(route.install(0,body,5,16,done));
    auto renderBody=reinterpret_cast<int(*)()>(block);
    assert(renderBody()==1);
    *route.state=1;
    assert(renderBody()==2&&*route.state==2);
    assert(renderBody()==1);
    host=nullptr;
    VirtualFree(block,0,MEM_RELEASE);
    puts("PASS native body, custom body, route validation and one-time dispatch");
}
int main(){
    testBodyRoute();
    int hits=0;
    TsmMainMenuAction entry{sizeof(entry),"b",L"Second",VUE_MAIN_BEFORE_EXIT,1,[](void* p){++*static_cast<int*>(p);},&hits};
    assert(addMainAction(&entry)&&!addMainAction(&entry));

    auto addEntry=[&](const char* id,const wchar_t* label,int pos){
        entry.id=id;entry.title=label;entry.position=pos;
        assert(addMainAction(&entry));

    };
    entry.id="bad";entry.position=31;
    assert(!addMainAction(&entry));
    entry.position=-3;
    assert(!addMainAction(&entry));
    addEntry("a",L"First",VUE_MAIN_BEFORE_EXIT);
    addEntry("top",L"Top",0);
    addEntry("middle",L"Middle",2);
    addEntry("end",L"End",VUE_MAIN_END);
    static int nativeCount=8,selected=-1;
    previousMain=[](void* object){
        auto b=static_cast<unsigned char*>(object);
        selected=*reinterpret_cast<int*>(b+0x5068)==1?*reinterpret_cast<int*>(b+0x506c):-1;
        auto& list=*reinterpret_cast<MainList*>(b+0x11e0);
        list.count=nativeCount;
        for(int i=0;i<nativeCount;++i)list.rows[i].style=i+1;
        wcscpy_s(list.rows[nativeCount-1].title,L"Exit");
    };
    auto mainFrame=[](int index){
        *reinterpret_cast<int*>(memory+0x5068)=index>=0;
        *reinterpret_cast<int*>(memory+0x506c)=index;
        buildMain(memory);
    };
    auto& list=*reinterpret_cast<MainList*>(memory+0x11e0);
    for(int n:{8,9,25}){
        nativeCount=n;
        mainFrame(-1);
        assert(list.count==n+5&&!wcscmp(list.rows[0].title,L"Top"));
        assert(list.rows[2].style==2&&!wcscmp(list.rows[3].title,L"Middle"));
        assert(!wcscmp(list.rows[n+1].title,L"First")&&!wcscmp(list.rows[n+2].title,L"Second"));
        assert(!wcscmp(list.rows[n+3].title,L"Exit")&&list.rows[n+3].style==n);
        assert(!wcscmp(list.rows[n+4].title,L"End"));
        int before=hits;
        mainFrame(n+1);assert(selected==-1&&hits==before+1);
        mainFrame(n+2);assert(selected==-1&&hits==before+2);
        mainFrame(n+3);assert(selected==n-1&&hits==before+2);
        mainFrame(4);assert(selected==2&&hits==before+2);
        mainFrame(0);assert(selected==-1&&hits==before+3);
    }
    entry.id="late";
    assert(!addMainAction(&entry));
    memset(memory,0,0x5100);
    puts("PASS main menu placement, sorting, optional row, capacity and Exit click isolation");

    TsmHost stub{};
    stub.exeBase=memory;
    stub.log=[](const char*,...){}; // The drawing tools log that they cannot bind here.
    stub.readablePtr=[](const void*,size_t){return 1;};
    stub.allocNear=[](unsigned char*,size_t){return memory+0xaa0000;};
    host=&stub;
    void* draw=reinterpret_cast<void*>(render);
    void* mouse=reinterpret_cast<void*>(getPoint);
    void* press=reinterpret_cast<void*>(takePress);
    connect(panelDraw,draw);
    connect(mousePosition,mouse);
    connect(placeConsume,press);
    void* methods[15]{};
    methods[14]=reinterpret_cast<void*>(setIcon);
    void** texture=methods;
    void* hit=reinterpret_cast<void*>(collision);
    connect(placeCollision,hit);
    auto world=memory+worldRva;
    *reinterpret_cast<void**>(memory+0xa34dc8)=memory;
    *reinterpret_cast<float*>(memory+0x9dc08c)=1;
    *reinterpret_cast<int*>(memory+0x9e0374)=1920;
    *reinterpret_cast<float*>(world+0xae84)=800;
    *reinterpret_cast<float*>(world+0xae80)=50;
    Tab tab{};
    *reinterpret_cast<Tab**>(world+0xc6f0)=&tab;
    constexpr int titles[]={1500,8000,8080,59027,4206};
    auto& geometry=*reinterpret_cast<PanelState*>(memory+0xa082f8);
    geometry={55,55,{800,50,0}};
    auto initial=geometry;
    {
        // The first free place follows the last visible tab, without a gap.
        *reinterpret_cast<int*>(world+0xc874)=-1;
        Tab trade{};
        trade.children={0x1000,0x1000+9*0x50,0x1000+9*0x50};
        auto& hideTwo=*reinterpret_cast<int*>(world+0x5a0);
        auto& showSeventh=*reinterpret_cast<int*>(world+0x608);
        assert(tradeTabs(world,trade)==7);
        showSeventh=1;assert(tradeTabs(world,trade)==8);
        world[0x10438]=1;assert(tradeTabs(world,trade)==9);
        hideTwo=1;assert(tradeTabs(world,trade)==7);
        showSeventh=0;assert(tradeTabs(world,trade)==6);
        *reinterpret_cast<int*>(world+0xc874)=2;assert(tradeTabs(world,trade)==1);
        *reinterpret_cast<int*>(world+0xc874)=-1;
        hideTwo=0;world[0x10438]=0;
        for(float s:{.8f,1.f,1.5f})for(int tabs=1;tabs<=9;++tabs){
            auto near_=[](float p,float q){return std::fabs(p-q)<.01f;};
            Cell c[4];
            for(int k=0;k<4;++k)c[k]=cell(VUE_ECONOMY,k,785*s,50*s,55*s,s,tabs);
            assert(near_(c[0].x,(130+64*tabs)*s)&&near_(c[0].y,65*s)&&near_(c[0].size,56*s));
            int strip=0;
            for(int k=0;k<4;++k){
                assert(c[k].x+c[k].size/2<785*s);
                if(near_(c[k].y,65*s)){assert(!strip&&near_(c[k].x,(130+64*(tabs+k))*s));continue;}
                assert(near_(c[k].y,25*s)&&near_(c[k].x,(785-64-29*strip)*s));++strip;
            }
        }
    }
    TsmSidebarAction a{sizeof(a),"example",L"Action",0,[](void*){++clicks;},nullptr};
    static_assert(VUE_MINIMAP==5&&VUE_PLACE_COUNT==6&&VUE_SETTINGS==8&&placeSlots==9);
    for(int bad:{-1,6,7,9})assert(!registerPlaceAction(bad,&a));
    TsmPlaceTab noTab{sizeof(noTab),"example",L"Tab",0,tabBody,nullptr};
    assert(!registerPlaceTab(VUE_SETTINGS,&noTab));
    for(int i=0;i<VUE_PLACE_COUNT;++i){
        auto& p=places[i];
        assert(p.add(i,&a));
        bool native=i>=VUE_VEHICLES&&i<=VUE_REPLACEMENT;
        if(native){
            auto second=a;
            second.id="second";
            assert(p.add(i,&second));
            p.textures[1]=&methods;
        }
        p.seal();
        p.textures[0]=&texture;
        if(i<VUE_MINIMAP)tab.title=titles[i];
        ChildIcon children[9]{};
        auto begin=reinterpret_cast<uintptr_t>(children);
        auto end=begin+(i==VUE_LINES?5:9)*sizeof(ChildIcon);
        tab.children={begin,end,end};
        ReplacementType types[7]{};
        for(auto& t:types)t.texture=&texture;
        types[2].texture=nullptr;
        ReplacementPanel replacement{types,7,{},&texture};
        rowOriginal[i]=reinterpret_cast<void*>(simulateRow);
        if(i==VUE_OVERLAYS){
            rowOriginal[i]=reinterpret_cast<void*>(simulateOverlay);
            memcpy(memory+0x4c797b,"\x48\x8d\x3d\x26\x2f\x56\x00",7);
            memcpy(memory+0x4c7b27,"\x83\xfb\x0b\x0f\x8c\x65\xfe\xff\xff",9);
            updateOverlayTable();
            updateOverlayTable();
            assert(memory[0x4c7b29]==13&&overlayExtras==2);
            int32_t offset;
            memcpy(&offset,memory+0x4c797e,4);
            assert(memory+0x4c7982+offset==reinterpret_cast<unsigned char*>(overlayTable));
        }
        auto frame=[&](){
            calls=nativeHits=0;
            geometry=initial;
            auto panel=memory+0xa08070;
            switch(i){
            case VUE_VEHICLES:singleRow<VUE_VEHICLES>(world);break;
            case VUE_LINES:singleRow<VUE_LINES>(world);break;
            case VUE_REPLACEMENT:singleRow<VUE_REPLACEMENT>(&replacement);break;
            case VUE_OVERLAYS:runRow<VUE_OVERLAYS>(world,false);break;
            case VUE_MINIMAP:drawPlace<VUE_MINIMAP>(panel,0,0,1,1,0,true);break;
            default:drawPlace<-1>(panel,0,0,1,1,0,true);
            }
            if(native){
                assert(nativeHits==1&&!activeRow);
                assert(tab.children.begin==begin&&tab.children.end==end&&tab.children.limit==end);
                assert(replacement.types==types&&replacement.count==7&&replacement.special==&texture);
            }else{
                assert(!memcmp(&geometry,&initial,sizeof initial));
                assert(calls==2);
            }
        };
        clicks=0;
        if(!native){
            auto r=cell(i,0,800,50.f,55,1,7);
            cursor={r.x+1,r.y+1,0};
        }
        down=true;
        world[0xff3]=1;
        frame();
        assert(down&&!clicks);
        world[0xff3]=0;
        frame();
        frame();
        assert(!down&&clicks==1&&world[0xfec]);
        if(native){
            calls=0;
            down=true;
            drawPlace<-1>(memory+0xa08070,0,0,1,1,0,true);
            assert(calls==1&&down&&clicks==1);
        }else{
            cursor={};
            down=true;
            frame();
            assert(down&&clicks==1);
            if(i==VUE_ECONOMY){
                auto r=cell(i,0,800,50,55,1,7);
                pointerOffset=12;
                cursor={r.x+11,r.y+1,0};
                frame();
                assert(down&&clicks==1);
                cursor.x=r.x+12+r.size-1;
                frame();
                assert(!down&&clicks==2);
                pointerOffset=0;
            }
        }
    }
    *reinterpret_cast<void**>(memory+0x9df338)=memory;
    *reinterpret_cast<decltype(&tabPrint)*>(memory+0x8b1920)=tabPrint;
    ReplacementType types[7]{};
    for(auto& t:types)t.texture=&texture;
    types[2].texture=nullptr;
    ReplacementPanel panel{types,7,{},&texture};
    ChildIcon children[9]{};
    auto start=reinterpret_cast<uintptr_t>(children);
    tab.children={start,start+sizeof(children),start+sizeof(children)};
    *reinterpret_cast<void**>(world+0xd4e0)=&panel;
    *reinterpret_cast<void**>(world+0xd4b0)=memory;
    for(int i:{VUE_ECONOMY,VUE_VEHICLES,VUE_LINES,VUE_REPLACEMENT,VUE_OVERLAYS}){
        tab.title=titles[i];
        if(i==VUE_LINES)tab.children={start,start+5*sizeof(ChildIcon),start+5*sizeof(ChildIcon)};
        auto& p=places[i];
        p.entries.count=2;
        for(int j=0;j<2;++j){
            p.textures[j]=&texture;
            p.entries.actions[j].draw=tabBody;
            p.entries.actions[j].context=&bodies;
        }
        if(i==VUE_OVERLAYS)updateOverlayTable();
        routes[i].state=&gate;
        calls=bodies=rowsSeen=nativeHits=0;
        int base=i==VUE_LINES?5:i==VUE_VEHICLES?9:i==VUE_REPLACEMENT?7:overlayBase;
        auto frame=[&](int index,bool pressed){
            tabHit=index;
            down=pressed;
            memory[0xa9ef51]=static_cast<unsigned char>(pressed);
            switch(i){
            case VUE_LINES:runRow<VUE_LINES>(world);break;
            case VUE_VEHICLES:runRow<VUE_VEHICLES>(world);break;
            case VUE_REPLACEMENT:runRow<VUE_REPLACEMENT>(&panel);break;
            case VUE_OVERLAYS:runRow<VUE_OVERLAYS>(memory);break;
            default:{
                cursor={index==base?601.f:index==base+1?666.f:250.f,80,0};
                drawPlace<-1>(memory+0xa08070,0,0,1,1,0,true);
                TabPass pass(i,routes[i]);
                geometry={64,64,{240,65,0}};
                if(tradeHit(memory+0xa08070,&cursor,0,0))++nativeHits;
                finishRow();
                if(pass.skipped())assert(showPlaceTab(i,world));
            }}
            assert(!gate&&!TabPass::current);
        };
        frame(base,true);
        assert(!down&&selectedTab==p.entries.actions&&bodies==1);
        frame(base,false);
        assert(bodies==2);
        frame(base+1,true);
        assert(!down&&selectedTab==p.entries.actions+1&&bodies==3);
        world[0xff3]=1;
        frame(0,true);
        assert(selectedTab&&down&&bodies==4);
        world[0xff3]=0;
        frame(0,true);
        assert(!selectedTab&&down&&bodies==4&&nativeHits>=1&&rowsSeen==5);
        frame(base,true);
        tab.title=i==VUE_LINES?8000:8080;
        drawPlace<-1>(memory+0xa08070,0,0,1,1,0,true);
        assert(!selectedTab);
    }
    puts("PASS persistent rows, direct game and custom tab switches, blocked clicks and panel change");
    puts("PASS native icon rows, selection isolation, retired locations, blocked input, single click and list restore");
    testSettings();
}
