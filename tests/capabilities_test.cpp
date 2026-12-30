#include <cassert>
#include "plugin.cpp"

using Api=TsmVanillaUIExtenderApi;
static_assert(offsetof(Api,getCapability)==offsetof(Api,getNativeChoiceStatus)+sizeof(Api::getNativeChoiceStatus));
static_assert(TSM_VANILLA_UI_EXTENDER_VERSION==1);

// Model a client built with the 1.29 header that can also load an older provider.
static int query(const Api* service,int key){
    if(!service||service->structSize<offsetof(Api,getCapability)+sizeof(service->getCapability)||
       !service->getCapability)return 0;
    return service->getCapability(key);
}
static void checkService(){
    auto old=api;
    old.structSize=unsigned(offsetof(Api,getCapability));
    assert(!query(&old,VUE_LIMIT_SHARED_CHOICES));
    old.structSize=sizeof old;
    old.getCapability=nullptr;
    assert(!query(&old,VUE_LIMIT_SHARED_CHOICES)&&!query(nullptr,VUE_FEATURE_CHOICES));
    assert(api.getCapability==getCapability);
    for(int key:{-1,0,31,100,126,INT_MAX})assert(!query(&api,key));
    assert(api.registerSatietyPanel&&!query(&api,VUE_FEATURE_SATIETY_PANEL));
    for(int key=1;key<=29;++key)assert(query(&api,key)==1);
    // The limit IDs and their values form part of the 1.29 client contract.
    constexpr int limits[]={128,16,-1,128,-1,12,12,128,32,32,32,32,256,256,32,32,32,8,16,16,2,4,3,2,8};
    for(int i=0;i<int(std::size(limits));++i)assert(query(&api,101+i)==limits[i]);
    assert(query(&api,VUE_LIMIT_SHARED_BUTTONS)==VUE_NO_FIXED_LIMIT);
    assert(query(&api,VUE_LIMIT_SHARED_CHOICES)==VUE_NO_FIXED_LIMIT);
    assert(!host&&!registry.sealed&&registry.buttons.empty()&&registry.choices.empty()&&
           !nativeTools::enabled&&!menuListeners.count&&!republic.count&&!canvas::textureCount);
    puts("PASS capability keys, limits, retired and unknown features, old providers and queries without hooks");
}
static void checkGroups(){
    const int limit=query(&api,VUE_LIMIT_CHOICES_PER_BUTTON);
    assert(limit==128);
    auto click=[](void*){};
    auto push=[](List*,Tool* const*){};
    TsmVanillaUIExtenderChoice choices[128]{};
    char names[128][32]{};
    for(auto id:{"first","second"}){
        TsmVanillaUIExtenderItem item{sizeof item,id,"roads","group",L"Group","gui/test.png",0,0,click,nullptr};
        assert(registry.add(&item));
        for(int i=0;i<limit;++i){
            sprintf_s(names[i],"%s_%d",id,i);
            choices[i]={names[i],item.icon,click,nullptr};
        }
        assert(!registry.attach(id,choices,limit+1,push));
        assert(registry.attach(id,choices,limit,push));
    }
    registry.beginMenu();
    assert(registry.choices.size()==2u*limit);
    assert(query(&api,VUE_LIMIT_CHOICES_PER_BUTTON)==limit);
    assert(query(&api,VUE_LIMIT_SHARED_CHOICES)==VUE_NO_FIXED_LIMIT);
    assert(query(&api,VUE_LIMIT_CATEGORY_ITEMS)==128);
    puts("PASS two full choice groups, per-button overflow and unchanged limits after registration");
}
int main(){
    checkService();
    checkGroups();
}
