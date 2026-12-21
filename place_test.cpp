#include <cassert>
#include "plugin.cpp"

namespace {
unsigned char memory[0xab0000];
Point3 cursor;
bool down;
int calls,clicks;
void render(void*,float,float,float,float,float,bool){++calls;}
bool takePress(void*){bool result=down;down=false;return result;}
Point3* getPoint(void*,Point3* out){*out=cursor;return out;}
void setIcon(void*,int,void*){}
void connect(Chain& chain,void*& slot){
    chain.slot=&slot;
    chain.last=slot;
}
}
int main(){
    TsmHost stub{};
    stub.exeBase=memory;
    stub.readablePtr=[](const void*,size_t){return 1;};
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
    TsmSidebarAction a{sizeof(a),"example",L"Action",0,[](void*){++clicks;},nullptr};
    for(int i=0;i<VUE_PLACE_COUNT;++i){
        DrawPanel fn=drawPlace<-1>;
        if(i==VUE_MINIMAP)fn=drawPlace<VUE_MINIMAP>;
        else if(i==VUE_VIEW)fn=drawPlace<VUE_VIEW>;
        else if(i==VUE_BUILD_SETTINGS)fn=drawPlace<VUE_BUILD_SETTINGS>;
        else tab.title=titles[i];
        auto& p=places[i];
        assert(p.add(i,&a));
        p.seal();
        p.textures[0]=&texture;
        auto frame=[&](){
            calls=0;
            fn(memory+0xa08070,0,0,1,1,0,true);
            assert(!memcmp(&geometry,&initial,sizeof initial));
        };
        auto r=cell(i,0,800,50,55,1);
        clicks=0;
        cursor={r.x+1,r.y+1,0};
        down=true;
        world[0xff3]=1;
        frame();
        assert(calls==2&&down&&!clicks);
        world[0xff3]=0;
        frame();
        frame();
        assert(calls==2&&!down&&clicks==1&&world[0xfec]);
        cursor={};
        down=true;
        frame();
        assert(down&&clicks==1);
        if(i<VUE_MINIMAP){
            tab.title=1100;
            frame();
            assert(calls==1);
        }
    }
    puts("PASS eight simulated draw paths, panel selection, blocked input, single click and geometry restore");
}
