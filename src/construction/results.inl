// Results describe one completed menu. Only the game thread can read them.
namespace menuResults {
bool ready{};
uint64_t completedSerial{};
void reset(){ready=false;}
int published(int result){
    return ready&&completedSerial==registry.menuSerial?result:VUE_MENU_PENDING;
}
bool valid(const char* id,size_t limit=64){
    return id&&*id&&strnlen(id,limit)<limit;
}
const Tool* registered(const char* id){
    auto& index=registry.resultIndex;
    if(registry.sealed&&index.empty()){
        try {
            index.reserve(registry.buttons.size()+registry.choices.size());
            for(auto& b:registry.buttons)index.push_back(&b.tool);
            for(auto& c:registry.choices)index.push_back(&c.tool);
            std::sort(index.begin(),index.end(),[](auto a,auto b){return strcmp(a->name,b->name)<0;});
        }catch(const std::bad_alloc&){index.clear();}
    }
    if(!index.empty()){
        auto it=std::lower_bound(index.begin(),index.end(),id,
            [](auto tool,const char* key){return strcmp(tool->name,key)<0;});
        return it!=index.end()&&!strcmp((*it)->name,id)?*it:nullptr;
    }
    // Before sealing, a registration can move the records. Also use this
    // path if there is not enough memory for the optional index.
    if(auto b=registry.findButton(id))return &b->tool;
    for(auto& c:registry.choices)if(!strcmp(c.tool.name,id))return &c.tool;
    return nullptr;
}
int getItemStatus(const char* id){
    auto tool=valid(id)?registered(id):nullptr;
    if(!tool)return VUE_MENU_UNKNOWN;
    if(auto c=registry.choiceFor(tool))return published(c->result);
    return published(registry.find(tool)->result);
}
int getHiddenStatus(const char* category,const char* id){
    if(!valid(category)||!valid(id))return VUE_MENU_UNKNOWN;
    const auto target=lookup(category);
    for(int i=0;i<registry.hiddenCount;++i){
        const auto& h=registry.hidden[i];
        if(h.category==target&&!strcmp(h.button,id))return published(h.result);
    }
    return VUE_MENU_UNKNOWN;
}
int getBuildingChoiceStatus(const char* category,const char* asset){
    if(!valid(category)||!valid(asset,128))return VUE_MENU_UNKNOWN;
    const auto target=lookup(category);
    for(auto& e:registry.exclusions)
        if(e.category==target&&!strcmp(e.asset,asset))return published(e.result);
    return VUE_MENU_UNKNOWN;
}

constexpr int nativeCount=int(std::size(catalog));
int slot(const char* key){
    if(auto native=lookup(key))return int(native-catalog);
    for(int i=0;i<registry.customCount;++i)
        if(!strcmp(registry.custom[i].key,key))return nativeCount+i;
    return -1;
}
void checkChoices(Button& b,const List& list){
    if(!b.choiceCount||!list.begin||list.begin%8||list.end<=list.begin||list.end>list.limit||
       (list.end-list.begin)%8||list.end-list.begin>Registry::maxChoicesPerButton*sizeof(Tool*)||
       !host->readablePtr(reinterpret_cast<void*>(list.begin),list.end-list.begin))return;
    for(auto at=list.begin;at<list.end;at+=sizeof(Tool*)){
        auto choice=registry.choiceFor(*reinterpret_cast<Tool* const*>(at));
        if(choice && &registry.buttons[choice->parentIndex]==&b)choice->result=VUE_MENU_PRESENT;
    }
}
int inspect(const NativeCategory& entry,int index){
    const auto& items=entry.items;
    if(index>=nativeCount&&entry.title!=categoryBase+(index-nativeCount))return VUE_MENU_CONFLICT;
    if(!items.begin||items.begin%8||items.end<=items.begin||items.end>items.limit||
       (items.end-items.begin)%sizeof(Item)||items.end-items.begin>maxCategoryItems*sizeof(Item)||
       !host->readablePtr(reinterpret_cast<void*>(items.begin),items.end-items.begin))return VUE_MENU_BUILD_FAILED;
    auto category=index<nativeCount?&catalog[index]:&registry.custom[index-nativeCount].category;
    bool hides=registry.hiddenIn(*category)!=0;
    for(auto at=items.begin;at<items.end;at+=sizeof(Item)){
        const auto& item=*reinterpret_cast<const Item*>(at);
        if(auto b=registry.owner(item.tool)){
            if(b->category==category){
                b->result=VUE_MENU_PRESENT;
                checkChoices(*b,item.choices);
            }
        }else if(hides){
            // A second original with the same name can survive a removal.
            char name[64];
            bool known=item.tool&&readField(reinterpret_cast<uintptr_t>(item.tool),name,sizeof name)&&
                       memchr(name,0,sizeof name);
            for(int i=0;i<registry.hiddenCount;++i){
                auto& h=registry.hidden[i];
                if(h.category!=category||h.result==VUE_MENU_BUILD_FAILED)continue;
                if(!known)h.result=VUE_MENU_BUILD_FAILED;
                else if(!strcmp(h.button,name))h.result=VUE_MENU_KEPT;
            }
        }
    }
    return VUE_MENU_PRESENT;
}
void complete(void* world){
    if(registry.buttons.empty()&&!registry.hiddenCount&&registry.exclusions.empty())return;
    // Do not assume that a successful insertion survived the native builder.
    // Read the final vectors once. Never retain their addresses.
    List categories{};
    int states[nativeCount+std::size(registry.custom)]{};
    bool validList=categoryList(world,categories);
    if(validList){
        for(auto at=categories.begin;at<categories.end;at+=sizeof(NativeCategory)){
            auto& entry=*reinterpret_cast<const NativeCategory*>(at);
            if(!memchr(entry.key,0,sizeof entry.key)){validList=false;break;}
            int i=slot(entry.key);
            if(i>=0)states[i]=states[i]?VUE_MENU_CONFLICT:inspect(entry,i);
        }
    }
    auto outcome=[&](const Category* category,int result)->int{
        int i=slot(category->key);
        if(!validList||i<0)return VUE_MENU_BUILD_FAILED;
        if(states[i]==VUE_MENU_PRESENT)return result;
        if(states[i])return states[i];
        if(i<nativeCount)return VUE_MENU_CATEGORY_MISSING;
        return (categories.end-categories.begin)/sizeof(NativeCategory)>=128?
               VUE_MENU_CATEGORY_FULL:VUE_MENU_BUILD_FAILED;
    };
    for(auto& b:registry.buttons)b.result=outcome(b.category,b.result);
    for(auto& c:registry.choices){
        const auto parent=registry.buttons[c.parentIndex].result;
        if(parent!=VUE_MENU_PRESENT)c.result=parent;
    }
    for(int i=0;i<registry.hiddenCount;++i){
        auto& h=registry.hidden[i];
        h.result=outcome(h.category,h.result);
    }
    for(auto& e:registry.exclusions)e.result=outcome(e.category,e.result);
    completedSerial=registry.menuSerial;
    ready=true;
}
}
