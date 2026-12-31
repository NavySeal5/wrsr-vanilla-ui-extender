// Native controls for Steam build 26953348. Use the index for this menu only.
namespace nativeControl {
// The native test for tool requirements uses a shared scratch list. Read its
// inputs instead. The game must keep its list for the current tooltip.
bool validList(List list,size_t stride){
    if(list.end<list.begin||list.end>list.limit||list.begin%8)return false;
    const auto bytes=list.end-list.begin;
    return !bytes||(list.begin&&bytes%stride==0&&bytes/stride<=65536&&
        host->readablePtr(reinterpret_cast<void*>(list.begin),bytes));
}
bool unlocked(const unsigned char* world,Tool* tool){
    if(world[0x10c0])return false; // No editor support.
    const bool research=world[0x1450b]!=0,yearLimit=world[0x5c9]==1;
    if(!research&&!yearLimit)return true;
    int year{};
    List requirements{};
    memcpy(&year,world+0x5bc,sizeof year);
    memcpy(&requirements,world+0x11818,sizeof requirements);
    if(!validList(requirements,0x138))return false;
    for(auto at=requirements.begin;at<requirements.end;at+=0x138){
        List targets{};
        if(!readField(at+0xc8,&targets,sizeof targets)||!validList(targets,sizeof(Tool*)))return false;
        for(auto pos=targets.begin;pos<targets.end;pos+=sizeof(Tool*)){
            Tool* target{};
            if(!readField(pos,&target,sizeof target))return false;
            if(target!=tool)continue;
            float progress{};
            int firstYear{};
            if(!readField(at+0x120,&progress,sizeof progress)||!std::isfinite(progress)||
               !readField(at+0x118,&firstYear,sizeof firstYear))return false;
            if(progress<1.f&&(research||(firstYear>0&&firstYear>year)))return false;
            break;
        }
    }
    return true;
}
int selectNativeTool(const char* id){
    // The native click already reset the construction state and the click
    // timer. Do not select from a draw callback or overwrite another action.
    if(!nativeTools::inAction||!icons::validId(id))return 0;
    auto tool=nativeTools::find(id);
    if(!tool)return 0;
    // Only the ordinary road tools in the asphalt group have been checked.
    if(strcmp(id,"road_asphalt")&&strcmp(id,"road_mud")&&strcmp(id,"road_gravel")&&
       strcmp(id,"road_asphaltside")&&strcmp(id,"road_panel"))return 0;
    auto world=host->exeBase+worldRva;
    auto& selected=*reinterpret_cast<Tool**>(world+0xd4c8);
    uintptr_t definition{},variants[2]{};
    auto at=reinterpret_cast<uintptr_t>(tool);
    if(selected||!readField(at+0x48,&definition,sizeof definition)||definition||
       !readField(at+0x98,variants,sizeof variants)||variants[0]!=variants[1]||
       !unlocked(world,tool))return 0;
    selected=tool;
    return 1;
}

struct Icon {
    int normal{},active{};
    int (*test)(void*){};
    void* data{};
};
std::map<std::string,Icon,std::less<>> overrides;
int addIcon(const char* id,const char* path,int (*test)(void*),void* data)try{
    if(registry.sealed||!icons::validId(id)||!icons::validPath(path))return 0;
    const auto existing=overrides.find(id);
    if(existing!=overrides.end()&&(test?existing->second.active:existing->second.normal)){
        host->log("Vanilla UI Extender kept the first %s icon for %s",test?"active":"normal",id);
        return 0;
    }
    if(!nativeTools::enableNativeTools())return 0;
    int handle=canvas::registerTexture(path);
    if(!handle)return 0;
    auto& icon=overrides[id];
    if(test){
        icon.active=handle;
        icon.test=test;
        icon.data=data;
    }else icon.normal=handle;
    return 1;
}catch(const std::bad_alloc&){
    host->log("Vanilla UI Extender cannot allocate a native icon");
    return 0;
}
int setNativeToolIcon(const char* id,const char* path){
    return addIcon(id,path,nullptr,nullptr);
}
int setNativeToolActiveIcon(const char* id,const char* path,int (*test)(void*),void* data){
    return test?addIcon(id,path,test,data):0;
}
void* texture(Tool* tool){
    if(overrides.empty()||!tool||!icons::validId(tool->name))return nullptr;
    const auto it=overrides.find(tool->name);
    if(it==overrides.end()||nativeTools::find(tool->name)!=tool)return nullptr;
    auto& icon=it->second;
    if(icon.test&&callbacks::active(it->first.c_str(),icon.test,icon.data)){
        auto active=canvas::textures[icon.active-1].object;
        if(active)return active;
    }
    return icon.normal?canvas::textures[icon.normal-1].object:nullptr;
}
// On Windows x64, protection covers a whole 4 KiB page. Share the loader's
// query for one menu draw only. Still read the live table and method each time.
bool readableTexture(void* image){
    constexpr uintptr_t pageSize=4096;
    const auto at=reinterpret_cast<uintptr_t>(image);
    if(!at||at>UINTPTR_MAX-sizeof(uintptr_t))return false;
    const auto page=at/pageSize;
    if(!drawingConstruction||texturePages.serial!=registry.menuSerial||!page||
       at%pageSize>pageSize-sizeof(uintptr_t))return host->readablePtr(image,sizeof(uintptr_t))!=0;
    auto& cached=texturePages.pages[page%std::size(texturePages.pages)];
    if(cached==page)return true;
    if(!host->readablePtr(image,sizeof(uintptr_t)))return false;
    cached=page;
    return true;
}
// A mod can keep a tool record after C3D releases the texture. Check the
// method at +70 before the game uses it at 3A1675 or 3A20B6.
bool canBind(void* image){
    uintptr_t table{},method{};
    if(!readableTexture(image)||!readField(reinterpret_cast<uintptr_t>(image),&table,sizeof table)||
       !table||table>UINTPTR_MAX-0x78)return false;
    // Slot 2 in this table is the load hook in icons.inl. Allow other
    // texture implementations and mods that wrap the bind method.
    const auto base=reinterpret_cast<uintptr_t>(engine);
    if(table!=base+0x188c58&&!host->readablePtr(reinterpret_cast<void*>(table+0x70),sizeof method))return false;
    if(!readField(table+0x70,&method,sizeof method)||!method)return false;
    if(method==base+0x18b70)return true;
    MEMORY_BASIC_INFORMATION region{};
    return VirtualQuery(reinterpret_cast<void*>(method),&region,sizeof region)&&region.State==MEM_COMMIT&&
           !(region.Protect&PAGE_GUARD)&&(region.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|
                                        PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY));
}
void reportTexture(Tool* tool,const char* source,void* image,const char* action){
    static uint64_t reported=UINT64_MAX;
    if(reported==registry.menuSerial)return;
    reported=registry.menuSerial;
    host->log("Vanilla UI Extender invalid %s texture. %s menu=%llu tool=%.64s record=%p texture=%p",
              source,action,registry.menuSerial,tool->name,tool,image);
}
bool prepareDraw(void* world,Tool* tool,bool overrideIcon){
    // The panel branch still draws the tool icon later.
    if(tool->flags[0]){
        auto panel=*reinterpret_cast<void**>(static_cast<unsigned char*>(world)+0xb058);
        if(!canBind(panel)){
            reportTexture(tool,"panel",panel,"Skipped draw.");
            return false;
        }
    }
    if(overrideIcon||canBind(tool->texture))return true;
    if(!*tool->icon||!memchr(tool->icon,0,sizeof tool->icon)||
       !writableChoices(reinterpret_cast<uintptr_t>(&tool->texture),sizeof tool->texture)){
        reportTexture(tool,"tool",tool->texture,"Skipped draw.");
        return false;
    }
    // A null slot and a path request the game's usual lazy load at 3A1615.
    if(tool->texture){
        reportTexture(tool,"tool",tool->texture,"Requested a new icon.");
        tool->texture=nullptr;
    }
    return true;
}
bool draw(Draw original,void* world,Tool* tool,Tool** hover,float x,float y,float scale,
          int state,bool inputEnabled,bool detail){
    if(!tool)return false;
    const auto serial=registry.menuSerial;
    auto image=texture(tool);
    if(serial!=registry.menuSerial)return false;
    if(checkTextures&&image&&!canBind(image)){
        reportTexture(tool,"override",image,"Used the game icon.");
        image=nullptr;
    }
    const bool replace=image&&writableChoices(reinterpret_cast<uintptr_t>(&tool->texture),sizeof(void*));
    if(checkTextures&&!prepareDraw(world,tool,replace))return false;
    if(!replace)
        return original(world,tool,hover,x,y,scale,state,inputEnabled,detail);
    // Keep the tool address. The game uses it to select and highlight tools.
    auto saved=tool->texture;
    tool->texture=image;
    bool clicked{};
    __try{
        clicked=original(world,tool,hover,x,y,scale,state,inputEnabled,detail);
    }__finally{
        if(serial==registry.menuSerial&&tool->texture==image)tool->texture=saved;
    }
    return clicked;
}
}
