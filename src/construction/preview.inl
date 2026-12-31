// SPDX-License-Identifier: GPL-3.0-only
// Steam 26953348. At 3360BF the game copies this frame's network parts for
// the renderer and empties both source lists. Never edit a segment or mesh.
namespace preview {
constexpr size_t partsRva=0x9e1018,shadowsRva=0x9e10a8;
struct Part {
    unsigned char node[0xc0];
    uintptr_t mesh;
    float offset;
    int colour;
    float tint[4];
};
static_assert(sizeof(Part)==0xe0&&offsetof(Part,mesh)==0xc0&&offsetof(Part,colour)==0xcc);
using Transfer=void(*)(void*,unsigned char);
Transfer previous{};

// 5B3D3E skips SaveOriginalValues for a negative colour. Otherwise
// 5B3D54 takes the material from mesh+190. C3D reads its first two
// pointers at 9E1B0 and steps through records of size 228 (hex).
bool validMaterial(uintptr_t mesh,uintptr_t& material){
    material=0;
    if(!mesh||mesh>UINTPTR_MAX-0x198||
       !host->readablePtr(reinterpret_cast<void*>(mesh+0x190),sizeof material)||
       !readField(mesh+0x190,&material,sizeof material))return false;
    uintptr_t bounds[2]{};
    if(!material||material>UINTPTR_MAX-sizeof bounds||
       !host->readablePtr(reinterpret_cast<void*>(material),sizeof bounds)||
       !readField(material,bounds,sizeof bounds))return false;
    const auto [first,last]=bounds;
    return first==last||(first&&last>first&&(last-first)%0x228==0&&
        host->readablePtr(reinterpret_cast<void*>(first),last-first));
}

void report(size_t index,const Part& part,uintptr_t material){
    static uint64_t reported=UINT64_MAX;
    if(reported==registry.menuSerial)return;
    reported=registry.menuSerial;
    char name[64]{},asset[128]{};
    uintptr_t tool{},definition{};
    const auto world=reinterpret_cast<uintptr_t>(host->exeBase)+worldRva;
    if(readField(world+0xd4c8,&tool,sizeof tool)&&tool&&tool<=UINTPTR_MAX-sizeof(Tool)){
        if(!readField(tool,name,sizeof name)||!memchr(name,0,sizeof name))name[0]=0;
        if(readField(tool+0x48,&definition,sizeof definition)&&definition&&
           (!readField(definition,asset,sizeof asset)||!memchr(asset,0,sizeof asset)))asset[0]=0;
    }
    host->log("Vanilla UI Extender skipped a network model with an invalid material. "
              "menu=%llu tool=%.64s building=%.128s index=%zu colour=%d mesh=%p material=%p",
              registry.menuSerial,name,asset,index,part.colour,
              reinterpret_cast<void*>(part.mesh),reinterpret_cast<void*>(material));
}

template<class Reject>
void filter(List& list,Reject reject){
    if(!list.begin||list.begin%alignof(Part)||list.begin>=list.end||list.end>list.limit||
       (list.end-list.begin)%sizeof(Part)||!writableChoices(list.begin,list.end-list.begin)||
       !writableChoices(reinterpret_cast<uintptr_t>(&list.end),sizeof list.end))return;
    auto parts=reinterpret_cast<Part*>(list.begin);
    const auto count=(list.end-list.begin)/sizeof(Part);
    size_t kept=0;
    for(size_t i=0;i<count;++i){
        if(reject(i,parts[i]))continue;
        if(kept!=i)memcpy(parts+kept,parts+i,sizeof(Part));
        ++kept;
    }
    if(kept!=count)list.end=list.begin+kept*sizeof(Part);
}
void transfer(void* context,unsigned char clear){
    if(!clear&&republic.inRepublic){
        auto base=host->exeBase;
        // Alternating parts can share meshes. Forget all results at the end
        // of this transfer. The game can reuse an address on the next one.
        struct Result {uintptr_t mesh;bool valid;};
        Result recent[8]{};
        size_t used=0,next=0;
        filter(*reinterpret_cast<List*>(base+partsRva),[&](size_t i,const Part& part){
            if(part.colour<0)return false;
            for(size_t j=0;j<used;++j)
                if(recent[j].mesh==part.mesh)return !recent[j].valid;
            uintptr_t material{};
            const bool valid=validMaterial(part.mesh,material);
            recent[next]={part.mesh,valid};
            next=(next+1)%std::size(recent);
            if(used<std::size(recent))++used;
            if(!valid){
                report(i,part,material);
                // The submitter also sends this mesh to the shadow pass.
                filter(*reinterpret_cast<List*>(base+shadowsRva),
                       [&](size_t,const Part& shadow){return shadow.mesh==part.mesh;});
            }
            return !valid;
        });
    }
    previous(context,clear);
}
bool route(){
    auto base=host->exeBase;
    auto site=base+0x3360bf;
    return !memcmp(site-2,"\x33\xd2",2)&&!memcmp(site+5,"\x33\xd2\x49\x8b\xce\xe8",6)&&
           !memcmp(base+0x5abebe,"\x48\x2b\x0d\x53\x51\x43\x00",7)&&
           !memcmp(base+0x5ac384,"\x48\x2b\x0d\x1d\x4d\x43\x00",7)&&
           !memcmp(base+0x5b3d4c,"\x48\x8b\x84\x38\xc0\x00\x00\x00\x48\x8b\x98\x90\x01\x00\x00",15)&&
           routeStartupCall<Transfer>(site,transfer,previous,"network model transfer");
}
bool install(){
    return bind(engine,"?SaveOriginalValues@C3D_MATERIAL@@QEAAXXZ",0x9e1b0)&&route();
}
}
