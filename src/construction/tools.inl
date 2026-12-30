// Native records belong to one construction menu. Clients get copies of
// names. Only the game thread uses this API.
namespace nativeTools {
bool enabled{},inAction{};
std::map<std::string,Tool*,std::less<>> byName;
std::map<Tool*,const char*> byAddress;

int enableNativeTools(){
    if(registry.sealed||!mainReady()||!menuReady()){
        host->log("Vanilla UI Extender cannot enable native tools. Check startup order and menu hooks.");
        return 0;
    }
    enabled=true;
    return 1;
}
void reset(){
    inAction=false;
    byAddress.clear();
    byName.clear();
}
bool addRecord(Tool* tool){
    if(!tool||registry.owns(tool))return true;
    char name[64];
    auto at=reinterpret_cast<uintptr_t>(tool);
    if(at%alignof(Tool)||!readField(at,name,sizeof name))return false;
    if(!*name||!memchr(name,0,sizeof name))return true;
    auto [it,added]=byName.try_emplace(name,tool);
    // The button face can be a choice. Only distinct records conflict.
    if(!added&&it->second!=tool)it->second=nullptr;
    return true;
}
bool readableList(List list,size_t stride,size_t count){
    if(list.begin==list.end)return true;
    return list.begin&&!(list.begin%8)&&list.end>list.begin&&list.end<=list.limit&&
           (list.end-list.begin)%stride==0&&list.end-list.begin<=count*stride&&
           host->readablePtr(reinterpret_cast<void*>(list.begin),list.end-list.begin);
}
bool scan(void* world){
    List categories{};
    if(!categoryList(world,categories))return false;
    for(auto at=categories.begin;at<categories.end;at+=sizeof(NativeCategory)){
        auto items=reinterpret_cast<const NativeCategory*>(at)->items;
        if(!readableList(items,sizeof(Item),maxCategoryItems))return false;
        for(auto pos=items.begin;pos<items.end;pos+=sizeof(Item)){
            auto& item=*reinterpret_cast<const Item*>(pos);
            if(!addRecord(item.tool)||!readableList(item.choices,sizeof(Tool*),32768))return false;
            for(auto p=item.choices.begin;p<item.choices.end;p+=sizeof(Tool*))
                if(!addRecord(*reinterpret_cast<Tool* const*>(p)))return false;
        }
    }
    for(auto& [name,tool]:byName)if(tool)byAddress.emplace(tool,name.c_str());
    return true;
}
void rebuild(void* world){
    reset();
    if(!enabled)return;
    try {
        if(scan(world))return;
    }catch(const std::bad_alloc&){}
    // A skipped list could contain a second tool with an indexed name.
    reset();
    host->log("Vanilla UI Extender cannot index the complete construction menu. Native tool IDs are off for this build.");
}
Tool* find(const char* id){
    if(!id||!*id||strnlen(id,64)==64)return nullptr;
    auto it=byName.find(id);
    if(it==byName.end()||!it->second)return nullptr;
    char live[64];
    if(!readField(reinterpret_cast<uintptr_t>(it->second),live,sizeof live)||
       strncmp(live,id,sizeof live))return nullptr;
    return it->second;
}
Tool* activeTool(){
    Tool* tool{};
    if(!byAddress.empty())readField(reinterpret_cast<uintptr_t>(host->exeBase+worldRva)+0xd4c8,&tool,sizeof tool);
    return tool;
}
int hasNativeTool(const char* id){return find(id)!=nullptr;}
int isNativeToolActive(const char* id){
    auto tool=find(id);
    return tool&&tool==activeTool();
}
int getActiveNativeToolId(char* dest,unsigned capacity){
    if(!dest||!capacity)return 0;
    dest[0]=0;
    auto it=byAddress.find(activeTool());
    if(it==byAddress.end()||find(it->second)!=it->first||strlen(it->second)>=capacity)return 0;
    strcpy_s(dest,capacity,it->second);
    return 1;
}

using Callback=void(*)(void*);
struct Listener {char id[64];Callback before,after;void* data;} listeners[32]{};
unsigned count{};
int registerConstructionDraw(const char* id,Callback before,Callback after,void* data){
    if(!id||!*id||strnlen(id,64)==64||(!before&&!after)||count==std::size(listeners))return 0;
    for(unsigned i=0;i<count;++i)if(!strcmp(listeners[i].id,id))return 0;
    if(!enableNativeTools())return 0;
    auto& entry=listeners[count++];
    strcpy_s(entry.id,id);
    entry.before=before;
    entry.after=after;
    entry.data=data;
    return 1;
}
void notify(bool before){
    const auto serial=registry.menuSerial;
    for(unsigned i=0;i<count&&serial==registry.menuSerial;++i){
        auto& entry=listeners[i];
        auto& fn=before?entry.before:entry.after;
        if(fn&&!callbacks::click(entry.id,fn,entry.data))
            entry.before=entry.after=nullptr;
    }
}
}
