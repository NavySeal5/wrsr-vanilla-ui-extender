// Included after icons.inl. Only the game allocates or grows a choice vector.
namespace nativeChoices {
bool verified(){
    auto base=host->exeBase;
    return !memcmp(base+0x20c00,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x41\x08\x48\x8b\xfa\x48\x8b\xd9",20)&&
           !memcmp(base+0x55464,"\xe8\x97\xb7\xfc\xff",5)&&
           !memcmp(base+0x9bf50,"\xe8\x4b\x56\x30\x00",5)&&
           !memcmp(base+0x9bfdd,"\xe8\xbe\x55\x30\x00",5);
}
bool nameValid(const char* id){return id&&*id&&strnlen(id,64)<64;}
int record(const char* category,const char* parent,const char* id,
           const TsmVanillaUIExtenderChoice* choice,int position){
    auto target=category?lookup(category):nullptr;
    if(registry.sealed||!target||!nameValid(parent)||!nameValid(id))return 0;
    auto& edits=registry.edits;
    if(choice){
        if(!choice->onClick||!icons::validPath(choice->icon)||position< -1||
           position>int(Registry::maxChoicesPerButton)||registry.hasChoice(id)||registry.findButton(id))return 0;
    }else{
        if(!strcmp(parent,id))return 0;
        for(size_t i=0;i<edits.size();++i){
            auto& e=edits[i];
            if(e.hide&&e.category==target&&!strcmp(e.parent,parent)&&!strcmp(e.tool.name,id))return int(i+1);
        }
    }
    try {edits.emplace_back();}
    catch(const std::bad_alloc&){return 0;}
    auto& e=edits.back();
    e.category=target;
    strcpy_s(e.parent,parent);
    strcpy_s(e.tool.name,id);
    e.hide=!choice;
    if(choice){
        strcpy_s(e.tool.icon,choice->icon);
        e.click=choice->onClick;
        e.context=choice->userData;
        e.position=position;
    }
    return int(edits.size());
}
int addNativeChoice(const char* category,const char* parent,const TsmVanillaUIExtenderChoice* choice,int position){
    int handle=choice?record(category,parent,choice->id,choice,position):0;
    if(handle&&menuReady()&&mainReady()&&verified()&&icons::replacementReady(choice->icon)){
        registry.pushChoice=reinterpret_cast<PushChoice>(host->exeBase+0x20c00);
        return handle;
    }
    if(handle)registry.edits.pop_back();
    host->log("Vanilla UI Extender rejected a native choice. Check the ID, position, icon and menu hooks.");
    return 0;
}
int hideNativeChoice(const char* category,const char* parent,const char* child){
    if(!registry.sealed&&menuReady()&&mainReady()){
        if(int handle=record(category,parent,child,nullptr,0))return handle;
    }
    host->log("Vanilla UI Extender rejected a native choice filter. Check the category, names and menu hooks.");
    return 0;
}
int getNativeChoiceStatus(int handle){
    return handle>0&&size_t(handle)<=registry.edits.size()?registry.edits[handle-1].status:VUE_CHOICE_UNKNOWN;
}
void reset(){
    for(auto& e:registry.edits)e.status=VUE_CHOICE_PENDING;
}
bool readable(uintptr_t at,size_t size){
    return size&&size<=UINTPTR_MAX-at&&host->readablePtr(reinterpret_cast<void*>(at),size);
}
bool validTool(Tool* tool){
    auto address=reinterpret_cast<uintptr_t>(tool);
    return tool&&address%alignof(Tool)==0&&readable(address,sizeof tool->name)&&
           memchr(tool->name,0,sizeof tool->name);
}
int locate(List categories,const NativeChoice& edit,Item*& item){
    const List* list=nullptr;
    for(auto pos=categories.begin;pos<categories.end;pos+=sizeof(NativeCategory)){
        auto c=reinterpret_cast<const NativeCategory*>(pos);
        if(!memchr(c->key,0,sizeof c->key)||strcmp(c->key,edit.category->key))continue;
        if(list)return VUE_CHOICE_CONFLICT;
        list=&c->items;
    }
    if(!list||list->begin==list->end)return VUE_CHOICE_MISSING;
    auto n=list->end-list->begin;
    if(!list->begin||list->begin%8||list->end>list->limit||n%sizeof(Item)||
       n>maxCategoryItems*sizeof(Item)||!readable(list->begin,n))return VUE_CHOICE_INVALID;
    for(auto pos=list->begin;pos<list->end;pos+=sizeof(Item)){
        auto candidate=reinterpret_cast<Item*>(pos);
        if(!candidate->tool||registry.owns(candidate->tool))continue;
        if(!validTool(candidate->tool))return VUE_CHOICE_INVALID;
        if(strcmp(candidate->tool->name,edit.parent))continue;
        if(item)return VUE_CHOICE_CONFLICT;
        item=candidate;
    }
    return item?VUE_CHOICE_APPLIED:VUE_CHOICE_MISSING;
}
using Iterator=std::vector<NativeChoice*>::iterator;
constexpr size_t capacity=Registry::maxChoicesPerButton;
// Read the original group once. Plan all removals before any insertions.
// Positions count the original entries, including the face of the group.
int apply(Item& item,Iterator first,Iterator last){
    auto& v=item.choices;
    auto size=v.end-v.begin;
    if(!v.begin||v.begin%8||v.end<=v.begin||v.end>v.limit||v.end%8||v.limit%8||
       v.limit-v.begin>32768*sizeof(Tool*))return VUE_CHOICE_INVALID;
    if(size>capacity*sizeof(Tool*))return VUE_CHOICE_FULL;
    if(!readable(v.begin,size)||!writableChoices(v.begin,v.limit-v.begin)||
       !writableChoices(reinterpret_cast<uintptr_t>(&v),sizeof v))return VUE_CHOICE_INVALID;
    auto tools=reinterpret_cast<Tool**>(v.begin);
    Tool* original[capacity]{};
    size_t count=0;
    for(size_t i=0;i<size/sizeof(Tool*);++i){
        auto tool=tools[i];
        // A second pass can see the same allocation. Do not insert twice.
        if(registry.nativeChoice(tool))continue;
        if(registry.owner(tool)||!validTool(tool))return VUE_CHOICE_INVALID;
        original[count++]=tool;
    }
    if(std::count(original,original+count,item.tool)!=1)return VUE_CHOICE_INVALID;
    bool removed[capacity]{};
    size_t total=count;
    Tool* result[capacity]{};
    size_t next=0,used=0;
    auto copyUntil=[&](size_t end){
        while(next<end){
            if(!removed[next])result[used++]=original[next];
            ++next;
        }
    };
    for(auto it=first;it!=last;++it){
        auto& e=**it;
        size_t hits=0,index=0;
        for(size_t i=0;i<count;++i)if(!strcmp(original[i]->name,e.tool.name)){++hits;index=i;}
        if(e.hide){
            if(!hits)e.status=VUE_CHOICE_MISSING;
            else if(hits>1||original[index]==item.tool||removed[index])e.status=VUE_CHOICE_CONFLICT;
            else {removed[index]=true;--total;e.status=VUE_CHOICE_APPLIED;}
            continue;
        }
        auto gap=e.position<0?count:size_t(e.position);
        if(hits)e.status=VUE_CHOICE_CONFLICT;
        else if(gap>count||!e.click||e.clicking||!registry.pushChoice||
                (registry.replacementIcon&&!registry.replacementIcon(e.tool.icon)))e.status=VUE_CHOICE_INVALID;
        else if(total>=capacity)e.status=VUE_CHOICE_FULL;
        else {
            copyUntil(gap);
            result[used++]=&e.tool;
            ++total;
            e.status=VUE_CHOICE_APPLIED;
        }
    }
    copyUntil(count);
    if(used==size/sizeof(Tool*)&&std::equal(result,result+used,tools))return VUE_CHOICE_APPLIED;
    // The verified native append can relocate the allocation. Re-read begin.
    for(size_t i=size/sizeof(Tool*);i<used;++i)registry.pushChoice(&v,&result[i]);
    std::copy_n(result,used,reinterpret_cast<Tool**>(v.begin));
    v.end=v.begin+used*sizeof(Tool*);
    return VUE_CHOICE_APPLIED;
}
bool sameParent(const NativeChoice* a,const NativeChoice* b){
    return a->category==b->category&&!strcmp(a->parent,b->parent);
}
void rebuild(void* world){
    if(registry.edits.empty())return;
    List categories{};
    std::vector<NativeChoice*> order;
    for(auto& e:registry.edits)e.status=VUE_CHOICE_INVALID;
    if(!categoryList(world,categories))return;
    try {order.reserve(registry.edits.size());}
    catch(const std::bad_alloc&){host->log("Vanilla UI Extender cannot allocate the list of native choices.");return;}
    for(auto& e:registry.edits)order.push_back(&e);
    std::sort(order.begin(),order.end(),[](auto a,auto b){
        if(int key=strcmp(a->category->key,b->category->key))return key<0;
        if(int key=strcmp(a->parent,b->parent))return key<0;
        if(a->hide!=b->hide)return a->hide;
        if(a->position!=b->position)return unsigned(a->position)<unsigned(b->position);
        return strcmp(a->tool.name,b->tool.name)<0;
    });
    for(auto first=order.begin();first!=order.end();){
        auto last=first+1;
        while(last!=order.end()&&sameParent(*first,*last))++last;
        Item* item=nullptr;
        int status=locate(categories,**first,item);
        if(status==VUE_CHOICE_APPLIED)status=apply(*item,first,last);
        for(auto it=first;it!=last;++it){
            auto& e=**it;
            if(status!=VUE_CHOICE_APPLIED)e.status=status;
            if(verboseLogging||e.status!=VUE_CHOICE_APPLIED)
                host->log("Vanilla UI Extender choice %s/%s/%s status %d",e.category->key,e.parent,e.tool.name,e.status);
        }
        first=last;
    }
}
}
