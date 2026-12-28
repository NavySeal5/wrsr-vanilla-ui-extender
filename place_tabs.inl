// The panel background and title belong to the common sidebar dispatcher.
// Replace only its body. Keep the game's filter and selection fields intact.
bool showPlaceTab(int target,void* object){
    if(!selectedTab||target!=selectedPlace)return false;
    auto b=host->exeBase;
    auto world=b+worldRva;
    auto tab=*reinterpret_cast<Tab**>(world+0xc6f0);
    if(!tab||!host->readablePtr(tab,sizeof(Tab))||panelTarget(tab->title)!=target)return false;
    void* expected=world;
    if(target==VUE_OVERLAYS)expected=*reinterpret_cast<void**>(world+0xd4b0);
    if(target==VUE_REPLACEMENT)expected=*reinterpret_cast<void**>(world+0xd4e0);
    if(object!=expected)return false;

    TsmPlaceFrame f{};
    f.structSize=sizeof(f);
    f.place=target;
    f.manager=b+0x9e0fc0;
    f.font=*reinterpret_cast<void**>(b+0x9df338);
    f.print=*reinterpret_cast<decltype(f.print)*>(b+0x8b1920);
    float s=f.scale=*reinterpret_cast<float*>(b+0x9dc08c);
    float top=*reinterpret_cast<float*>(world+0xae80);
    f.x=(*reinterpret_cast<float*>(world+0xae84)-576)*s;
    f.y=top+96*s;
    f.width=552*s;
    f.height=360*s;
    if(!f.font||!f.print||!(s>=.25f&&s<=4))return false;
    f.y=std::max(f.y,TabPass::current->bottom+12*s);
    float height=f.y-top+f.height+24*s;
    *reinterpret_cast<float*>(world+0xae88)=height;
    if(target==VUE_REPLACEMENT)
        *reinterpret_cast<double*>(static_cast<unsigned char*>(object)+0xb8)=double(top+height);
    auto action=selectedTab;
    if(!callbacks::invoke(action->key,action->draw,[&]{canvas::drawTab(f,action->draw,action->context);})){
        selectedTab=nullptr;
        if(target==VUE_OVERLAYS)updateOverlayTable();
    }
    return true;
}

// Keep the game hit tests and the tooltip path for every native tab.
bool tradeHit(void* panel,Point3* point,float dx,float dy){
    auto hit=reinterpret_cast<Collision>(placeCollision.get());
    bool over=hit&&hit(panel,point,dx,dy);
    auto pass=TabPass::current;
    if(pass&&pass->target==VUE_ECONOMY)pass->icon(true,over);
    return over;
}
// Vehicles and trade apply their selection tint after the hit test.
void tabDraw(void* panel,float u,float v,float w,float h,float angle,bool enabled){
    auto pass=TabPass::current;
    auto b=host->exeBase;
    if(pass&&pass->route.state&&*pass->route.state==1)
        memcpy(b+0xa0831c,b+(pass->highlight?0x953ba0:0x9537c0),16);
    auto draw=reinterpret_cast<DrawPanel>(panelDraw.get());
    if(draw)draw(panel,u,v,w,h,angle,enabled);
}
void* tradeOriginal[2]{};
void tradeBody(void* world,float* x,float* bottom,void* option){
    TabPass pass(VUE_ECONOMY,routes[VUE_ECONOMY],_ReturnAddress()==host->exeBase+0x33d8cf);
    reinterpret_cast<decltype(&tradeBody)>(tradeOriginal[0])(world,x,bottom,option);
    if(pass.skipped())showPlaceTab(VUE_ECONOMY,world);
}
void tradeDetail(void* world,float* x,float* bottom){
    TabPass pass(VUE_ECONOMY,tradeDetailRoute,_ReturnAddress()==host->exeBase+0x33d8ab);
    reinterpret_cast<decltype(&tradeDetail)>(tradeOriginal[1])(world,x,bottom);
    if(pass.skipped()&&showPlaceTab(VUE_ECONOMY,world)){
        auto w=host->exeBase+worldRva;
        *bottom=*reinterpret_cast<float*>(w+0xae80)+*reinterpret_cast<float*>(w+0xae88);
    }
}
bool installTabBody(int target){
    auto b=host->exeBase;
    if(!known(*reinterpret_cast<void**>(b+0x8b1920),"tab text"))return false;
    auto& route=routes[target];
    auto tint=[&](size_t site){
        return routeSidebarCall(b+site,panelDraw.slot,reinterpret_cast<void*>(tabDraw));
    };
    if(target==VUE_VEHICLES){
        static const bool ready=tint(0x36c55d)&&route.install(0x36c69a,"\x41\xbc\x01\x00\x00\x00",6,
            0x377367,"\x48\x8b\x8d\x50\x12\x00\x00\x48");
        return ready;
    }
    if(target==VUE_LINES){
        static const bool ready=tint(0x377a8e)&&route.install(0x377af3,"\x48\x8b\x7c\x24\x70\x45\x33\xed",8,
            0x379e17,"\x48\x8b\x4c\x24\x78\x48\x85\xc9");
        return ready;
    }
    if(target==VUE_OVERLAYS)return route.install(0x4c7b39,"\x41\x0f\x28\xf0\xf3\x0f\x59\xf7",8,
        0x4ce91b,"\x48\x8b\x8d\xb0\x04\x00\x00\x48");
    if(target==VUE_REPLACEMENT)return route.install(0x63a995,"\x8b\x97\x84\x00\x00\x00",6,
        0x63bd00,"\x4c\x8d\x9c\x24\x10\x01\x00\x00");
    auto hit=[&](size_t site){
        return routeSidebarCall(b+site,placeCollision.slot,reinterpret_cast<void*>(tradeHit));
    };
    static const bool trade=hit(0x380e41)&&hit(0x393024)&&tint(0x380f84)&&tint(0x393122)&&
        route.install(0x381293,"\xf3\x44\x0f\x58\xf8",5,0x392ba5,"\x48\x8d\x8d\x10\x01\x00\x00\xe8")&&
        tradeDetailRoute.install(0x39334c,"\xf3\x44\x0f\x58\xd1",5,0x3a146e,"\x48\x8d\x4d\x50\xe8\x99\x14\xc7");
    if(!trade)return false;
    if(!host->installInlineHook)return false;
    auto hook=[&](int i,size_t offset,void* fn,const char* bytes){
        return tradeOriginal[i]||(!memcmp(b+offset,bytes,21)&&
            host->installInlineHook(b+offset,fn,&tradeOriginal[i],
                reinterpret_cast<const unsigned char*>(bytes),21,"Vanilla UI Extender trade panel"));
    };
    return hook(0,0x380930,reinterpret_cast<void*>(tradeBody),
                "\x40\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xac\x24\xc8\xe5\xff\xff")&&
           hook(1,0x392c20,reinterpret_cast<void*>(tradeDetail),
                "\x48\x8b\xc4\x55\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xa8\xe8\xf1\xff\xff");
}
