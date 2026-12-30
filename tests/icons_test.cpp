// Tests of icons.inl with a temporary folder tree. The tests work in release builds too.
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <string>
#include "plugin.cpp"

#define CHECK(x) do{if(!(x)){std::printf("FAIL icons_test.cpp:%d %s\n",__LINE__,#x);std::exit(1);}}while(0)

namespace {
std::string logged;
void logLine(const char* format,...){
    char text[2048];
    va_list args;va_start(args,format);vsnprintf(text,sizeof text,format,args);va_end(args);
    logged+=text;logged+='\n';
}
bool said(const char* text){return logged.find(text)!=std::string::npos;}
std::wstring root,game,items,wip;
std::wstring fakeGame(){return game;}

void folders(const std::wstring& path){
    for(size_t i=root.size();i<=path.size();++i)
        if(i==path.size()||path[i]==L'\\')CreateDirectoryW(path.substr(0,i).c_str(),nullptr);
}
void write(const std::wstring& path,const char* text="x"){
    folders(path.substr(0,path.find_last_of(L'\\')));
    const HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);
    CHECK(file!=INVALID_HANDLE_VALUE);
    DWORD written;
    WriteFile(file,text,DWORD(strlen(text)),&written,nullptr);
    CloseHandle(file);
}
void remove(const std::wstring& path){
    WIN32_FIND_DATAW data;
    const HANDLE search=FindFirstFileW((path+L"\\*").c_str(),&data);
    if(search!=INVALID_HANDLE_VALUE){
        do{
            if(!wcscmp(data.cFileName,L".")||!wcscmp(data.cFileName,L".."))continue;
            const auto child=path+L'\\'+data.cFileName;
            if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)remove(child);
            else DeleteFileW(child.c_str());
        }while(FindNextFileW(search,&data));
        FindClose(search);
    }
    RemoveDirectoryW(path.c_str());
}
std::wstring subscribedFile(const wchar_t* item,const wchar_t* name){
    return items+L'\\'+item+L"\\media_soviet\\editor\\"+name;
}
std::wstring wipFile(const wchar_t* item,const wchar_t* name){
    return wip+L'\\'+item+L"\\media_soviet\\editor\\"+name;
}
std::wstring gameFile(const wchar_t* name){return game+L"\\media_soviet\\editor\\"+name;}

// The texture load function of the engine.
struct Call {void* texture;std::string path,prefix;int width,height;unsigned levels;int format;} call;
int calls,result;
std::string prefix="media_soviet/",prefixes;
const char* fakePrefix(){return prefix.c_str();}
void fakeSetPrefix(const char* text){prefix=text;prefixes+='['+prefix+']';}
int fakeLoad(void* texture,const char* path,int width,int height,unsigned levels,int format){
    ++calls;
    call={texture,path,prefix,width,height,levels,format};
    return result;
}
int otherLoad(void*,const char*,int,int,unsigned,int){return 7;}
void** page;
void* expectedTarget;
void** fakeSlot(void*& expected){expected=expectedTarget;return page;}
DWORD protection(){
    MEMORY_BASIC_INFORMATION m{};
    VirtualQuery(page,&m,sizeof m);
    return m.Protect;
}
void setSlot(void* target){
    DWORD old;
    CHECK(VirtualProtect(page,8,PAGE_READWRITE,&old));
    *page=target;
    CHECK(VirtualProtect(page,8,PAGE_READONLY,&old));
}
void reset(){
    icons::entries.clear();icons::idCount=0;icons::hookState=0;
    icons::scanned=false;icons::subscribed.clear();icons::unpublished.clear();
    icons::getPrefix=fakePrefix;icons::setPrefix=fakeSetPrefix;
    prefix="media_soviet/";prefixes.clear();logged.clear();
    calls=0;result=0;
    expectedTarget=reinterpret_cast<void*>(fakeLoad);
    setSlot(expectedTarget);
}
void* hooked(){return *page;}
int load(const char* name){
    static int texture;
    return reinterpret_cast<icons::Load>(*page)(&texture,name,3,4,5,6);
}
// The file that the game opens for a path, from the folder of the game.
bool opens(const std::string& path,const std::wstring& file){
    const auto full=icons::absolute(game+L"\\media_soviet\\"+icons::widen(path.c_str()));
    return !_wcsicmp(full.c_str(),file.c_str());
}

void testOrder(){
    reset();
    write(subscribedFile(L"20",L"a.png"));
    write(wipFile(L"9100000001",L"a.png"));
    write(gameFile(L"a.png"));
    write(wipFile(L"9100000001",L"b.png"));
    write(gameFile(L"b.png"));
    write(gameFile(L"c.png"));
    icons::Found found;
    CHECK(icons::locate("editor/a.png",found)&&!found.native&&found.file==subscribedFile(L"20",L"a.png"));
    CHECK(said("two mods have editor/a.png")); // A different item in workshop_wip.
    CHECK(icons::locate("editor/b.png",found)&&!found.native&&found.file==wipFile(L"9100000001",L"b.png"));
    CHECK(icons::locate("editor/c.png",found)&&found.native&&found.file==gameFile(L"c.png"));
    logged.clear();
    CHECK(!icons::locate("editor/none.png",found));
    CHECK(said("missing icon editor/none.png")&&said("784150")&&said("workshop_wip")&&said("(1 items)"));
    puts("PASS search order workshop, workshop_wip, game, and the missing file report");

    reset();
    write(subscribedFile(L"9",L"d.png"));
    write(subscribedFile(L"10",L"d.png"));
    write(subscribedFile(L"abc",L"d.png"));
    CHECK(icons::locate("editor/d.png",found)&&found.file==subscribedFile(L"9",L"d.png"));
    CHECK(said("two mods have editor/d.png")&&said("\\10\\")&&said("\\abc\\"));
    write(wipFile(L"20",L"e.png"));
    write(subscribedFile(L"20",L"e.png"));
    icons::scanned=false;logged.clear();
    CHECK(icons::locate("editor/e.png",found)&&found.file==subscribedFile(L"20",L"e.png"));
    CHECK(!said("two mods")); // The same item, for example of its author.
    puts("PASS numeric item order and duplicate warnings");
}
void testLogging(TsmHost& stub){
    stub.apiVersion=4;stub.structSize=sizeof stub;
    stub.exeModule=stub.engineModule=stub.exeBase;
    stub.findIatSlot=[](void*,const char*,const char*)->void**{return nullptr;};
    stub.patchIat=[](void*,const char*,const char*,void*,void**,const char*){return 0;};
    stub.provide=[](const char*,unsigned,const void*){return 1;};
    static int reads;
    stub.configString=[](const char* file,const char* section,const char* key,char* out,int size,const char* fallback){
        ++reads;
        CHECK(!strcmp(file,"plugins\\VanillaUIExtender.ini")&&!strcmp(section,"Logging"));
        CHECK(!strcmp(key,"VerboseLogging")&&!strcmp(fallback,"0"));
        auto path=std::string(".\\tesmioloader\\")+file;
        return int(GetPrivateProfileStringA(section,key,fallback,out,size,path.c_str()));
    };
    auto start=[&](const char* ini,bool verbose,bool invalid=false){
        reset();
        if(ini)write(game+L"\\tesmioloader\\plugins\\VanillaUIExtender.ini",ini);
        reads=0;
        TsmPluginInfo info{};
        CHECK(!TsmPluginInit(&stub,&info));
        CHECK(said(verbose?"VerboseLogging=1":"VerboseLogging=0")&&said("invalid VerboseLogging")==invalid);
        logged.clear();
        CHECK(icons::resolve("editor/b.png","editor/b.png")==icons::Ready);
        CHECK(icons::resolve("editor/reuse.png","editor/c.png")==icons::Ready);
        CHECK(said("icon editor/b.png is ")==verbose);
        CHECK(said("icon editor/reuse.png is the game file editor/c.png")==verbose);
        CHECK(verbose||logged.empty());
        CHECK(icons::resolve("editor/missing.png","editor/missing.png")==icons::Missing);
        CHECK(said("missing icon editor/missing.png")&&reads==int(stub.configString!=nullptr));
    };
    start(nullptr,false);
    start("[Logging]\r\nVerboseLogging=1\r\n",true);
    start("[Logging]\r\nOther=1\r\n",false);
    start("[Logging]\r\nVerboseLogging=0\r\n",false);
    start("[Logging]\r\nVerboseLogging=2\r\n",false,true);
    start("[Logging]\r\nVerboseLogging=1x\r\n",false,true);
    stub.configString=nullptr;
    start("[Logging]\r\nVerboseLogging=1\r\n",false);
    puts("PASS VerboseLogging startup, missing and invalid settings, icon paths and warnings");
}
bool loadFault(){
    __try {load("editor/a.png");}
    __except(EXCEPTION_EXECUTE_HANDLER){return true;}
    return false;
}
void testRedirect(){
    reset();
    CHECK(icons::resolve("editor/c.png","editor/c.png")==icons::Ready);
    CHECK(icons::resolve("editor/none.png","editor/none.png")==icons::Missing);
    CHECK(!icons::hookState&&icons::entries.empty()&&hooked()==reinterpret_cast<void*>(fakeLoad));
    CHECK(icons::resolve("editor/a.png","editor/a.png")==icons::Ready);
    CHECK(icons::hookState==1&&icons::entries.size()==1&&hooked()!=reinterpret_cast<void*>(fakeLoad));
    CHECK(protection()==PAGE_READONLY&&!said("chains to"));
    const void* detour=hooked();
    CHECK(icons::resolve("editor/b.png","editor/b.png")==icons::Ready&&hooked()==detour);

    result=42;
    CHECK(load("editor/a.png")==42&&calls==1&&call.width==3&&call.height==4&&call.levels==5&&call.format==6);
    CHECK(call.path.rfind("../",0)==0&&call.prefix=="media_soviet/"&&prefixes.empty());
    CHECK(opens(call.path,subscribedFile(L"20",L"a.png")));
    CHECK(said("cannot load")&&said("(result 42)"));
    result=3;logged.clear(); // The game already has the image.
    CHECK(load("editor/a.png")==3&&!said("cannot load"));
    result=0;
    CHECK(load("editor/b.png")==0&&opens(call.path,wipFile(L"9100000001",L"b.png")));
    for(const char* other:{"editor/c.png","editor/A.png","editor\\a.png"}){
        CHECK(load(other)==0&&call.path==other);
    }
    CHECK(!reinterpret_cast<icons::Load>(*page)(nullptr,"x",0,0,0,0)&&!call.texture&&call.path=="x");
    puts("PASS one hook, only registered names, other arguments, return value and restored protection");

    // A folder on a different drive has no relative path.
    prefix="Q:/other/";prefixes.clear();result=9;
    CHECK(load("editor/a.png")==9);
    std::string expected;
    CHECK(icons::narrow(subscribedFile(L"20",L"a.png"),expected));
    CHECK(call.path==expected&&call.prefix.empty()&&prefix=="Q:/other/"&&prefixes=="[][Q:/other/]");
    auto native=[]{
        icons::previous=fakeLoad;
        result=0;
        CHECK(prefix=="Q:/other/"&&load("native.png")==0&&call.prefix==prefix&&call.path=="native.png");
    };
    native();
    CHECK(!load("editor/a.png")&&call.prefix.empty());
    native();
    icons::previous=[](void*,const char*,int,int,unsigned,int)->int{throw 7;};
    try {load("editor/a.png");CHECK(false);}catch(int code){CHECK(code==7);}
    CHECK(!icons::replacementReady("editor/a.png"));
    native();
    icons::previous=[](void*,const char*,int,int,unsigned,int){
        RaiseException(0xe0012345,0,0,nullptr);return 1;
    };
    CHECK(loadFault());
    CHECK(!icons::replacementReady("editor/a.png"));
    result=0;icons::previous=fakeLoad;
    CHECK(!load("editor/a.png")&&icons::replacementReady("editor/a.png"));
    native();
    puts("PASS prefix and next native request after success, error, C++ and Windows exceptions");
    CHECK(icons::fromFolder(L"C:\\a\\b\\",L"c:\\A\\x\\y.png")==L"../x/y.png");
    CHECK(icons::fromFolder(L"C:\\a",L"D:\\a\\y.png").empty());
    puts("PASS full path with an empty prefix for a different drive");
}
void testChain(){
    reset();
    setSlot(reinterpret_cast<void*>(otherLoad));
    CHECK(icons::resolve("editor/a.png","editor/a.png")==icons::Ready&&said("texture load chains to"));
    CHECK(load("editor/c.png")==7&&load("editor/a.png")==7&&!calls&&protection()==PAGE_READONLY);
    puts("PASS chain to a function of another module");

    reset();
    static int data;
    setSlot(&data);
    write(subscribedFile(L"20",L"maintab_a.png"));
    problems::hookReady=+[](){return true;};
    problems::count=0;
    CHECK(icons::resolve("editor/a.png","editor/a.png")==icons::Unavailable);
    CHECK(icons::resolve("editor/b.png","editor/b.png")==icons::Unavailable);
    CHECK(icons::hookState<0);
    CHECK(!iconReady("a",L"maintab"));
    CHECK(hooked()==&data&&problems::count==1&&icons::entries.empty());
    CHECK(icons::resolve("editor/c.png","editor/c.png")==icons::Ready); // Needs no hook.
    puts("PASS unavailable hook fails only icons that need it and reports one problem");
}
void testPathFormat(){
    const std::string longest=std::string(123,'a')+".png";
    CHECK(icons::validPath(longest.c_str())&&!icons::validPath(("a"+longest).c_str()));
    CHECK(icons::validPath("editor/speed_fast.png"));
    for(const char* path:{(const char*)nullptr,"",".png","editor","/a.png","\\a.png","C:/a.png",
                         "../a.png","editor/../editor/a.png","editor\\a.png","editor/a.dds",
                         "bad\nname.png","a*.png","a?.png","a\".png","a<.png","a>.png","a|.png"})
        CHECK(!icons::validPath(path));
    puts("PASS icon path format and the 127 byte limit");
}
void testChoices(){
    reset();
    write(wipFile(L"9100000001",L"maintab_own.png"));
    write(gameFile(L"speed_fast.png"));
    write(subscribedFile(L"20",L"pick.png"));
    write(gameFile(L"maintab_plain.png"));
    using icons::useIcon;
    for(const char* id:{(const char*)nullptr,"","Upper","a b","../a",
                        "0123456789012345678901234567890123456789012345678901234567890123"})
        CHECK(!useIcon(id,"editor/speed_fast.png"));
    CHECK(!useIcon("pick","editor\\speed_fast.png")&&!useIcon("pick","editor/none.png"));
    CHECK(!icons::idCount&&!icons::hookState);
    CHECK(useIcon("pick","editor/speed_fast.png")&&!icons::hookState&&icons::entries.empty());
    CHECK(useIcon("pick","editor/pick.png")&&useIcon("pick","editor/speed_fast.png"));
    CHECK(!useIcon("pick","editor/none.png")); // Keeps the last choice.
    CHECK(iconReady("pick",L"maintab")&&icons::entries.size()==1);
    CHECK(load("editor/maintab_pick.png")==0&&call.path=="editor/speed_fast.png"&&prefixes.empty());
    logged.clear();
    CHECK(!useIcon("pick","editor/pick.png")&&said("late"));
    CHECK(iconReady("pick",L"maintab")&&icons::entries.size()==1);
    puts("PASS game icon through useIcon, replaced choice, invalid and late calls");

    CHECK(useIcon("category","editor/pick.png")&&iconReady("category",L"bottomtab"));
    CHECK(load("editor/bottomtab_category.png")==0&&opens(call.path,subscribedFile(L"20",L"pick.png")));
    CHECK(iconReady("own",L"maintab")&&load("editor/maintab_own.png")==0);
    CHECK(opens(call.path,wipFile(L"9100000001",L"maintab_own.png")));
    const auto entries=icons::entries.size();
    CHECK(iconReady("plain",L"maintab")&&icons::entries.size()==entries); // A game file needs no redirect.
    CHECK(!iconReady("absent",L"maintab"));
    CHECK(useIcon("absent","editor/pick.png")&&iconReady("absent",L"maintab")); // A retry is possible.
    puts("PASS button and category icons from mods, the game and a retry");

    Registry r;
    const auto longPath=std::string(124,'a')+".png";
    TsmVanillaUIExtenderItem item{sizeof(item),"one","water","s",L"Section",longPath.c_str(),0,0,[](void*){},nullptr};
    CHECK(!r.add(&item));
    item.icon=longPath.c_str()+1;CHECK(r.add(&item));
    TsmVanillaUIExtenderChoice options[]={{"x","editor/a.png",[](void*){},nullptr},
                                          {"y","editor/b.png",[](void*){},nullptr}};
    auto push=+[](List*,Tool* const*){};
    CHECK(r.attach("one",options,2,push)&&r.choices.size()==2);
    r.detach("one");
    CHECK(r.choices.empty()&&!r.buttons[0].choiceCount&&r.attach("one",options,2,push));
    CHECK(sizeof api==api.structSize&&api.useIcon==useIcon);
    puts("PASS icon path limit, removed choices and the new API entry");
}
void testFailedIds(){
    reset();
    write(gameFile(L"working.png"));
    CHECK(api.useIcon("keep","editor/working.png"));
    CHECK(DeleteFileW(gameFile(L"working.png").c_str()));
    CHECK(!iconReady("keep",L"maintab"));
    for(int i=0;i<icons::idLimit;++i){
        char id[64];sprintf_s(id,"missing_%d",i);
        CHECK(!iconReady(id,L"maintab"));
    }
    CHECK(icons::idCount==1&&icons::entries.empty());
    write(gameFile(L"working.png"));
    CHECK(iconReady("keep",L"maintab")&&api.useIcon("another_mod","editor/working.png"));
    for(int i=2;i<icons::idLimit;++i){
        char id[64];sprintf_s(id,"valid_%d",i);
        CHECK(api.useIcon(id,"editor/working.png"));
    }
    logged.clear();
    CHECK(!api.useIcon("full","editor/working.png")&&said("icon ID table is full"));
    CHECK(iconReady("another_mod",L"maintab")&&icons::idCount==icons::idLimit);
    puts("PASS failed icon registrations preserve the prior choice and leave ID slots for other mods");
}
void testLargeChoiceSets(){
    reset();
    registry={};
    // Simulate the game bindings that registerChoices checks at startup.
    auto base=host->exeBase;
    memcpy(base+0x20c00,"\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x41\x08\x48\x8b\xfa\x48\x8b\xd9",20);
    memcpy(base+0x55464,"\xe8\x97\xb7\xfc\xff",5);
    memcpy(base+0x9bf50,"\xe8\x4b\x56\x30\x00",5);
    memcpy(base+0x9bfdd,"\xe8\xbe\x55\x30\x00",5);
    int hits[1026]{};
    auto click=[](void* data){++*static_cast<int*>(data);};
    auto addGroup=[&](const char* parent,unsigned n){
        TsmVanillaUIExtenderItem item{sizeof(item),parent,"roads","tools",L"Tools","editor/a.png",
                                     0,-int(registry.buttons.size()),[](void*){},nullptr};
        CHECK(registry.add(&item));
        const auto first=registry.choices.size();
        char ids[128][32],paths[128][64];
        TsmVanillaUIExtenderChoice choices[128];
        CHECK(n<=std::size(choices)&&first+n<=std::size(hits));
        for(unsigned i=0;i<n;++i){
            sprintf_s(ids[i],"option_%zu",first+i);
            sprintf_s(paths[i],"editor/%s.png",ids[i]);
            auto file=icons::widen(ids[i])+L".png";
            write(subscribedFile(L"20",file.c_str()));
            choices[i]={ids[i],paths[i],click,hits+first+i};
        }
        if(first==128){
            // A failed icon check must leave the parent and earlier groups intact.
            choices[n-1].icon="../bad.png";
            CHECK(!api.registerChoices(parent,choices,n));
            CHECK(registry.choices.size()==first&&!registry.buttons.back().choiceCount);
            CHECK(icons::entries.size()==first);
            choices[n-1].icon=paths[n-1];
        }
        CHECK(api.registerChoices(parent,choices,n));
        CHECK(registry.choices.size()==first+n&&icons::entries.size()==first+n);
    };
    // Model 110 choices across nine buttons, then register other mods.
    for(int i=0;i<9;++i)addGroup(("splitter_"+std::to_string(i)).c_str(),i==8?14:12);
    CHECK(registry.choices.size()==110);
    addGroup("other",18);
    for(int i=0;i<7;++i)addGroup(("more_"+std::to_string(i)).c_str(),128);
    CHECK(registry.choices.size()==1024);
    addGroup("last",2);
    CHECK(registry.setColumns("other",6)&&registry.setRemember("last"));
    registry.beginMenu();
    CHECK(registry.groupRows(&registry.choices[127].tool,18)==3);
    CHECK(registry.placedChoice(&registry.choices[110].tool,&registry.choices[127].tool,true)==&registry.choices[122].tool);
    for(int i:{0,109,110,127,128,511,512,1023,1024,1025}){
        auto& tool=registry.choices[i].tool;
        auto name=L"option_"+std::to_wstring(i)+L".png";
        CHECK(load(tool.icon)==0&&opens(call.path,subscribedFile(L"20",name.c_str())));
        Tool* selected=&tool;
        CHECK(!registry.dispatch(&tool,selected,true,true)&&!selected&&!hits[i]);
        registry.finishClick(selected);
        CHECK(hits[i]==1);
        tool.texture=&registry;
    }
    auto last=&registry.choices.back();
    CHECK(registry.buttons[0].remembered==last);
    registry.beginMenu();
    CHECK(&registry.choices.back()==last&&!last->tool.texture&&!registry.buttons[0].remembered);
    puts("PASS 110 choices on nine buttons, other mods up to 1026 distinct icons, rollback, clicks and reload");
}
void testReplacementIcons(){
    reset();
    Registry r;
    r.replacementIcon=icons::replacementReady;
    TsmVanillaUIExtenderItem parent{sizeof(parent),"panel","heatpipes",nullptr,nullptr,"editor/face.png",
                                    0,1,[](void*){},nullptr};
    TsmVanillaUIExtenderChoice choices[]={{"hot","editor/hot.png",[](void*){},nullptr},
                                         {"cold","editor/cold.png",[](void*){},nullptr}};
    CHECK(r.add(&parent,0x105f0,0)&&r.attach(parent.id,choices,2,[](List*,Tool* const*){}));
    CHECK(r.addHidden("heatpipes","heating_pipe_small"));
    Tool native{};
    strcpy_s(native.name,"heating_pipe_small");
    auto build=[&](bool expectRemoval){
        r.beginMenu();
        Item entries[]={{&native},{&r.buttons[0].tool}};
        int names[]={0x105f0},ends[]={2};
        auto view=[](auto& values){
            auto addr=reinterpret_cast<uintptr_t>(values);
            return List{addr,addr+sizeof values,addr+sizeof values};
        };
        auto buttons=view(entries),titles=view(names),stops=view(ends);
        int removed=r.hide(*lookup("heatpipes"),buttons,titles,stops,[](Item*){});
        CHECK(removed==(expectRemoval?1:-2)&&ends[0]==(expectRemoval?1:2));
        CHECK((entries[0].tool==&native)==!expectRemoval);
    };
    auto face=wipFile(L"9100000001",L"face.png");
    write(face);
    CHECK(icons::resolve(parent.icon,parent.icon)==icons::Ready);
    for(auto& child:choices)CHECK(icons::resolve(child.icon,child.icon)==icons::Missing);
    logged.clear();
    build(false);
    CHECK(!said("missing icon")); // Do not repeat the startup message on each reload.
    write(gameFile(L"hot.png"));build(false);
    write(wipFile(L"9100000001",L"cold.png"));build(true);
    CHECK(DeleteFileW(face.c_str()));build(false);
    write(face);build(true);
    strcpy_s(r.choices[0].tool.icon,"../bad.png");build(false);
    strcpy_s(r.choices[0].tool.icon,choices[0].icon);
    result=42;CHECK(load(parent.icon)==42);build(false);
    result=0;CHECK(!load(parent.icon));build(true);
    puts("PASS native tools stay available for missing, invalid and failed icons until the group is usable");
}
void testPaths(){
    reset();
    std::string ansi;
    const std::wstring odd=L"\x4E2D\x6587";
    if(!icons::narrow(odd,ansi)){
        write(subscribedFile(odd.c_str(),L"odd.png"));
        write(wipFile(L"9100000001",L"odd.png"));
        icons::shortPath=+[](LPCWSTR,LPWSTR,DWORD)->DWORD{return 0;};
        icons::Found found;
        CHECK(icons::locate("editor/odd.png",found)&&found.file==wipFile(L"9100000001",L"odd.png"));
        CHECK(said("these characters"));
        // A short name that the code page has is good.
        static std::wstring brief;
        brief=subscribedFile(L"BRIEF~1",L"odd.png");
        icons::shortPath=+[](LPCWSTR,LPWSTR out,DWORD size)->DWORD{
            wcscpy_s(out,size,brief.c_str());return DWORD(brief.size());};
        CHECK(icons::locate("editor/odd.png",found)&&found.file==brief);
        icons::shortPath=GetShortPathNameW;
        puts("PASS folder name outside the code page");
    }else puts("SKIP folder name outside the code page (UTF-8 or a matching code page)");

    reset();
    const size_t base=items.size()+wcslen(L"\\\\media_soviet\\editor\\long.png");
    CHECK(base<245);
    const std::wstring name(253-base,L'1');
    write(subscribedFile(name.c_str(),L"long.png"));
    CHECK(subscribedFile(name.c_str(),L"long.png").size()==253);
    icons::Found found;
    CHECK(!icons::locate("editor/long.png",found)&&said("longer than 250"));
    write(wipFile(L"9100000001",L"long.png"));
    icons::scanned=false;
    CHECK(icons::locate("editor/long.png",found)&&found.file==wipFile(L"9100000001",L"long.png"));
    puts("PASS too long path uses the next place");
}
void testCallbackFaults(){
    reset();
    write(gameFile(L"active.png"));
    callbacks::log=logLine;
    static int filters,draws,clicks;
    callbacks::filter=[](const char* id,void* info)->long{
        CHECK(!strcmp(id,"first")&&info);
        ++filters;
        return EXCEPTION_EXECUTE_HANDLER;
    };
    TsmVanillaUIExtenderItem item{sizeof(item),"first","water","s",L"Section","editor/base.png",
        0,1,[](void*){++clicks;},nullptr};
    CHECK(registry.add(&item));
    CHECK(api.setActiveIcon(item.id,"editor/active.png",[](void*)->int{
        if(draws)RaiseException(0xe0012345,0,0,nullptr);
        return 1;
    }));
    item.id="next";item.itemOrder=2;
    CHECK(registry.add(&item));
    CHECK(api.setActiveIcon(item.id,"editor/active.png",[](void*)->int{
        if(draws>3)throw 1;
        return 1;
    }));
    registry.beginMenu();
    auto& first=registry.buttons[0];
    auto& next=registry.buttons[1];
    first.tool.texture=next.tool.texture=&clicks;
    originalDraw=reinterpret_cast<void*>(+[](void*,Tool* tool,Tool**,float,float,float,int,bool,bool){
        if(!tool->texture)tool->texture=&draws;
        ++draws;
        return false;
    });
    auto draw=[](Button& b){drawItem(host->exeBase+worldRva,&b.tool,nullptr,0,0,1,0,true,false);};
    logged.clear();
    draw(first);
    CHECK(first.showingActive&&first.tool.texture==&draws);
    draw(first);
    CHECK(!first.showingActive&&!first.isActive&&first.tool.texture==&clicks&&!strcmp(first.tool.icon,item.icon));
    CHECK(filters==1&&draws==2&&said("failed callback for first"));
    draw(next);
    CHECK(next.showingActive&&next.tool.texture==&draws);
    logged.clear();
    draw(first);
    CHECK(logged.empty()&&filters==1&&first.tool.texture==&clicks);
    draw(next);
    CHECK(!next.isActive&&next.tool.texture==&clicks&&said("failed callback for next")&&filters==1);
    Tool* selected=&first.tool;
    registry.dispatch(selected,selected,true);
    registry.finishClick(selected);
    CHECK(clicks==1&&!selected&&draws==5);
    puts("PASS active icon faults restore the normal texture, log once and preserve draws and clicks");
}
void testSetting(){
    reset();
    const auto other=root+L"\\library";
    write(other+L"\\77\\media_soviet\\editor\\set.png");
    std::string value;
    CHECK(icons::narrow(other,value));
    write(game+L"\\tesmioloader\\tesmioloader.ini",("[tesmioloader]\r\nworkshop_path = "+value+"\\\r\n").c_str());
    icons::Found found;
    CHECK(icons::locate("editor/set.png",found)&&found.file==other+L"\\77\\media_soviet\\editor\\set.png");
    CHECK(!icons::locate("editor/d.png",found)); // The default folder is not used.
    reset();
    write(game+L"\\tesmioloader\\tesmioloader.ini","[tesmioloader]\r\nworkshop_path =\r\n");
    CHECK(icons::locate("editor/d.png",found)&&found.file==subscribedFile(L"9",L"d.png"));
    puts("PASS workshop_path setting and the default Steam folder");
}
}
int main(){
    wchar_t file[MAX_PATH]{};
    GetModuleFileNameW(nullptr,file,MAX_PATH);
    *wcsrchr(file,L'\\')=0;
    root=std::wstring(file)+L"\\icons_test_tree";
    remove(root);
    CreateDirectoryW(root.c_str(),nullptr);
    game=root+L"\\steamapps\\common\\Game";
    items=root+L"\\steamapps\\workshop\\content\\784150";
    wip=game+L"\\media_soviet\\workshop_wip";
    folders(game+L"\\media_soviet\\editor");
    CHECK(SetCurrentDirectoryW(game.c_str()));

    TsmHost stub{};
    static unsigned char memory[0xab0000];
    stub.exeBase=memory;
    stub.log=logLine;
    stub.readablePtr=[](const void*,size_t){return 1;};
    host=&stub;
    icons::gameFolder=fakeGame;
    icons::findSlot=fakeSlot;
    page=static_cast<void**>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    CHECK(page);

    testOrder();
    testLogging(stub);
    testRedirect();
    testChain();
    testPathFormat();
    testChoices();
    testFailedIds();
    testReplacementIcons();
    testPaths();
    testSetting();
    testCallbackFaults();
    testLargeChoiceSets();
    SetCurrentDirectoryW(file);
    remove(root);
}
