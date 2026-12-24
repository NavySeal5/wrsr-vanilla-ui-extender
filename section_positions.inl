// One pass covers the storage loop and the shared tail of a building window.
struct Pass {
    Byte* window{};
    void* context{};
    float* cursor{};
    float panelX{};
    bool done[32]{};
    bool shared{};
    bool storageSeen{};
    bool directionSeen[2]{};
    unsigned listReturn{};
    float listX{};
};
thread_local Pass pass;
bool visibleCpp(Section& s,const TsmBuildingFrame& f){
    try{return !s.visible||s.visible(&f,s.data)!=0;}
    catch(...){disable(s);return false;}
}
bool visibleAt(Section& s,const TsmBuildingFrame& f){
    __try{return visibleCpp(s,f);}
    __except(host->faultFilter(s.id,GetExceptionInformation())){disable(s);return false;}
}
void emit(const TsmBuildingFrame&,float*,int,const char*);
void emitOne(int i,TsmBuildingFrame f,float* y){
    if(pass.done[i])return;
    pass.done[i]=true;
    auto& s=sections[i];
    f.y=*y;
    if(s.disabled||!visibleAt(s,f))return;
    emit(f,y,VUE_BEFORE,s.id);
    float start=*y;
    guarded(s,f,y,GetTickCount64());
    if(*y>start)boundary(static_cast<Byte*>(f.window)+0x680,y);
    emit(f,y,VUE_AFTER,s.id);
}
void emit(const TsmBuildingFrame& f,float* y,int placement,const char* anchor){
    if(placement!=VUE_BOTTOM){
        for(int i=0;i<count;++i){
            auto& s=sections[i];
            if(s.placement==placement&&!strcmp(s.anchor,anchor))emitOne(i,f,y);
        }
        return;
    }
    // Resolve missing parents first, even if a child has a lower order.
    for(int round=0;round<count;++round){
        bool progress=false;
        for(int i=0;i<count;++i){
            if(pass.done[i])continue;
            auto& s=sections[i];
            int parent=0;
            while(parent<count&&strcmp(s.anchor,sections[parent].id))++parent;
            if(parent<count&&!pass.done[parent])continue;
            if(s.placement!=VUE_BOTTOM&&s.missing==VUE_SKIP)pass.done[i]=true;
            else emitOne(i,f,y);
            progress=true;
        }
        if(!progress)break;
    }
}
