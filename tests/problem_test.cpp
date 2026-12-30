#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "plugin.cpp"

// Not assert: NDEBUG must not remove a check.
#define CHECK(x) do{if(!(x)){std::printf("FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)

// Fields are only added at the end. Old offsets do not change.
static_assert(offsetof(TsmVanillaUIExtenderApi,registerItem)==8);
static_assert(offsetof(TsmVanillaUIExtenderApi,registerTexture)==offsetof(TsmVanillaUIExtenderApi,speedButtonSize)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,registerMapLayer)==offsetof(TsmVanillaUIExtenderApi,registerTexture)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,reportProblem)==offsetof(TsmVanillaUIExtenderApi,registerMapLayer)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,useIcon)==offsetof(TsmVanillaUIExtenderApi,reportProblem)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,setChoiceColumns)==offsetof(TsmVanillaUIExtenderApi,useIcon)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,hideNative)==offsetof(TsmVanillaUIExtenderApi,setChoiceColumns)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,rememberChoice)==offsetof(TsmVanillaUIExtenderApi,hideNative)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,setActiveIcon)==offsetof(TsmVanillaUIExtenderApi,rememberChoice)+8);
static_assert(offsetof(TsmVanillaUIExtenderApi,setActiveIcon)+8==offsetof(TsmVanillaUIExtenderApi,registerRepublicReset));
static_assert(offsetof(TsmVanillaUIExtenderApi,registerRepublicReset)+8==offsetof(TsmVanillaUIExtenderApi,hideBuildingChoice));
static_assert(offsetof(TsmVanillaUIExtenderApi,hideBuildingChoice)+8==offsetof(TsmVanillaUIExtenderApi,enableNativeTools));
static_assert(offsetof(TsmVanillaUIExtenderApi,enableNativeTools)+11*8==offsetof(TsmVanillaUIExtenderApi,getCapability));
static_assert(offsetof(TsmVanillaUIExtenderApi,getCapability)+5*8==sizeof(TsmVanillaUIExtenderApi));

namespace {
std::string logged;
int logs;
SRWLOCK logLock=SRWLOCK_INIT;
void logLine(const char* format,...){
    char buffer[1024];
    va_list args;
    va_start(args,format);
    vsnprintf(buffer,sizeof buffer,format,args);
    va_end(args);
    AcquireSRWLockExclusive(&logLock);
    logged+=buffer;logged+='\n';++logs;
    ReleaseSRWLockExclusive(&logLock);
}
int readable(const void* p,size_t n){
    MEMORY_BASIC_INFORMATION m{};
    return VirtualQuery(p,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))&&
        static_cast<const char*>(p)+n<=static_cast<char*>(m.BaseAddress)+m.RegionSize;
}
std::wstring shown,title;
int dialogs;
bool reenter;
void fakeDialog(const wchar_t* text,const wchar_t* caption){
    ++dialogs;shown=text;title=caption;
    if(reenter){
        // A modal dialog can run the menu again. A new report must not open a second dialog.
        const TsmProblem p{sizeof(p),L"Inside",L"Made during the dialog."};
        CHECK(problems::report(&p));
        for(int i=0;i<200;++i)problems::frame();
        CHECK(dialogs==1);
    }
}
bool yes(){return true;}
void clear(){
    problems::count=problems::more=problems::waited=0;
    logged.clear();logs=dialogs=0;shown.clear();
}
void frames(int n){while(n--)problems::frame();}
int send(const wchar_t* mod,const wchar_t* reason,const void* site=nullptr,const void* target=nullptr){
    const TsmProblem p{sizeof(p),mod,reason,site,target};
    return api.reportProblem(&p);
}
std::wstring found(const void* code,bool site){
    wchar_t name[64]{};
    problems::owner(code,site,name);
    return name;
}
unsigned char* stubs;
void absolute(unsigned char* at,const void* to){ // FF 25 with a displacement of 0.
    memcpy(at,"\xff\x25\0\0\0\0",6);memcpy(at+6,&to,8);
}
void relative(unsigned char* at,unsigned char code,const void* to){
    at[0]=code;
    const auto offset=int32_t(static_cast<const unsigned char*>(to)-(at+5));
    memcpy(at+1,&offset,4);
}

void testInput(){
    clear();
    TsmProblem p{sizeof(p),L"Mod",L"Reason."};
    CHECK(!api.reportProblem(nullptr));
    p.structSize=sizeof(p)-1;CHECK(!api.reportProblem(&p));
    p.structSize=sizeof p;p.mod=nullptr;CHECK(!api.reportProblem(&p));
    p.mod=L"";CHECK(!api.reportProblem(&p));
    p.mod=L"Mod";p.reason=nullptr;CHECK(!api.reportProblem(&p));
    p.reason=L"";CHECK(!api.reportProblem(&p));
    p.reason=reinterpret_cast<const wchar_t*>(uintptr_t(16));CHECK(!api.reportProblem(&p));
    CHECK(!api.reportProblem(reinterpret_cast<const TsmProblem*>(uintptr_t(16))));
    CHECK(!problems::count&&logs==8&&logged.find("rejected an invalid problem report")!=std::string::npos);

    wchar_t mod[100],reason[400];
    for(auto& c:mod)c=L'm';
    for(auto& c:reason)c=L'r';
    mod[99]=reason[399]=0;
    mod[62]=0xd83d;mod[63]=0xde00; // The pair does not fit.
    CHECK(send(mod,reason));
    CHECK(wcslen(problems::entries[0].mod)==62&&wcslen(problems::entries[0].reason)==255);
    wcscpy_s(mod,L"Copied");wcscpy_s(reason,L"Kept.");
    CHECK(send(mod,reason));
    wcscpy_s(mod,L"gone");wcscpy_s(reason,L"gone");
    CHECK(!wcscmp(problems::entries[1].mod,L"Copied")&&!wcscmp(problems::entries[1].reason,L"Kept."));
    logged.clear();
    CHECK(send(L"Copied",L"Kept.")&&problems::count==2);
    CHECK(logged=="Vanilla UI Extender problem report: Copied: Kept. Found there: unknown\n");
    logged.clear();
    CHECK(send(L"\x017d\nx",L"Line."));
    CHECK(logged=="Vanilla UI Extender problem report: ??x: Line. Found there: unknown\n");
    puts("PASS invalid input, truncation, copied strings, duplicate and log text");
}
void testOwner(){
    auto ntdll=GetModuleHandleW(L"ntdll.dll");
    auto foreign=reinterpret_cast<const unsigned char*>(GetProcAddress(ntdll,"RtlGetVersion"));
    auto game=reinterpret_cast<const unsigned char*>(&logLine); // The test program is the game.
    auto part=reinterpret_cast<const unsigned char*>(GetProcAddress(
        static_cast<HMODULE>(host->engineModule),"BCryptOpenAlgorithmProvider"));
    CHECK(foreign&&part);
    auto is=[](const std::wstring& name){return !_wcsicmp(name.c_str(),L"ntdll.dll");};
    stubs=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    CHECK(stubs);
    auto s=[](int i){return stubs+i*32;};
    CHECK(is(found(foreign,false))&&is(found(foreign,true)));
    absolute(s(0),foreign);CHECK(is(found(s(0),true))&&is(found(s(0),false)));
    // FF 25 with a displacement that is not 0, before the slot.
    memcpy(s(2),&foreign,8);
    memcpy(s(3),"\xff\x25",2);
    const auto back=int32_t(s(2)-(s(3)+6));
    memcpy(s(3)+2,&back,4);
    CHECK(is(found(s(3),true)));
    relative(s(4),0xe9,s(0));CHECK(is(found(s(4),true)));
    relative(s(5),0xe8,s(0));CHECK(is(found(s(5),true)));
    CHECK(found(s(5),false).empty()); // A call counts only at a changed site.
    relative(s(6),0xe9,s(5));CHECK(found(s(6),true).empty()); // Only the first hop.
    memcpy(s(7),"\x48\xb8",2);memcpy(s(7)+2,&foreign,8);memcpy(s(7)+10,"\xff\xe0",2);
    CHECK(is(found(s(7),true)));
    memcpy(s(7)+10,"\xff\xd0",2);CHECK(found(s(7),true).empty());
    // Eight hops are the limit.
    for(int i=10;i<19;++i)relative(s(i),0xe9,s(i+1));
    absolute(s(17),foreign);CHECK(is(found(s(10),true)));
    relative(s(17),0xe9,s(18));absolute(s(18),foreign);CHECK(found(s(10),true).empty());
    relative(s(20),0xe9,s(20));CHECK(found(s(20),true).empty());
    absolute(s(21),reinterpret_cast<void*>(uintptr_t(16)));CHECK(found(s(21),true).empty());
    CHECK(found(reinterpret_cast<void*>(uintptr_t(16)),true).empty());
    CHECK(found(stubs+0x10000-1,true).empty());
    CHECK(found(game,true).empty()&&found(game,false).empty());
    relative(s(22),0xe8,s(23));memset(s(23),0x90,8);
    CHECK(found(s(22),true).empty()&&found(s(23),true).empty()); // Private memory.
    CHECK(found(part,true).empty()&&found(part,false).empty());
    absolute(s(24),part);CHECK(found(s(24),true).empty());
    // An original call to game code stays without a name.
    absolute(s(24),game);relative(s(25),0xe8,game-0);
    if(llabs(game-(s(25)+5))<0x7fff0000)CHECK(found(s(25),true).empty());

    clear();
    CHECK(send(L"A",L"Target first.",s(0),foreign)&&send(L"B",L"Site only.",s(0),game));
    CHECK(is(problems::entries[0].dll)&&is(problems::entries[1].dll));
    absolute(s(0),game); // The name is stored at report time.
    CHECK(is(problems::entries[1].dll));
    CHECK(logged.find("A: Target first. Found there: ntdll.dll")!=std::string::npos);
    frames(61);
    CHECK(dialogs==1&&shown.find(L"Target first.\nFound at the game function: ")!=std::wstring::npos);
    puts("PASS jump forms, hop limit, unreadable, game, private and engine code");
}
void testDialog(){
    clear();
    frames(500);CHECK(!dialogs);
    CHECK(send(L"First mod",L"The mod is off."));
    frames(60);CHECK(!dialogs);
    frames(1);CHECK(dialogs==1&&title==L"Mod problems");
    CHECK(shown==L"Some mods could not start correctly.\n\nFirst mod\nThe mod is off.\n\n"
                 L"The file tesmioloader.log contains more details.");
    CHECK(send(L"First mod",L"The mod is off."));
    frames(500);CHECK(dialogs==1);
    CHECK(send(L"Late mod",L"Late."));
    frames(60);CHECK(dialogs==1);
    frames(1);CHECK(dialogs==2&&shown.find(L"Late mod")!=std::wstring::npos&&shown.find(L"First mod")==std::wstring::npos);

    clear();
    CHECK(send(L"Outside",L"Before the dialog."));
    reenter=true;frames(61);reenter=false;
    CHECK(dialogs==1&&!problems::showing&&problems::count==2);
    frames(61);CHECK(dialogs==2&&shown.find(L"Inside")!=std::wstring::npos);
    puts("PASS wait of 60 frames, one dialog, late report and no second dialog inside the first");
}
void testLimits(){
    clear();
    wchar_t mod[64],reason[256];
    for(auto& c:reason)c=L'r';
    reason[255]=0;
    for(int i=0;i<32;++i){
        swprintf_s(mod,L"%062dx",i);
        CHECK(send(mod,reason,nullptr,GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion")));
    }
    CHECK(!send(L"Extra",L"One.")&&!send(L"Extra",L"Two.")&&problems::count==32&&problems::more==2);
    CHECK(logged.find("problem list is full")!=std::string::npos&&logged.find("Extra: Two.")!=std::string::npos);
    CHECK(send(mod,reason)); // A stored report is still accepted.
    frames(61);
    size_t entries=0;
    for(size_t at=0;(at=shown.find(L"Found at the game function",at))!=std::wstring::npos;++at)++entries;
    CHECK(dialogs==1&&entries==8&&shown.find(L"And 26 more.\n\nThe file tesmioloader.log")!=std::wstring::npos);
    CHECK(shown.find(L"contains more details.")!=std::wstring::npos&&!problems::more);
    frames(500);CHECK(dialogs==1);
    puts("PASS full list and text with more than eight reports");
}
DWORD WINAPI sender(void* data){
    const int thread=int(reinterpret_cast<uintptr_t>(data));
    wchar_t mod[64];
    for(int i=0;i<200;++i){
        swprintf_s(mod,L"Thread %d report %d",thread,i%6);
        send(mod,L"Together.");
    }
    return 0;
}
void testThreads(){
    clear();
    HANDLE threads[4];
    for(int i=0;i<4;++i){
        threads[i]=CreateThread(nullptr,0,sender,reinterpret_cast<void*>(uintptr_t(i)),0,nullptr);
        CHECK(threads[i]);
    }
    for(int i=0;i<1000;++i)problems::frame();
    CHECK(WaitForMultipleObjects(4,threads,TRUE,INFINITE)!=WAIT_FAILED);
    for(auto t:threads)CloseHandle(t);
    CHECK(problems::count==24&&!problems::more);
    for(int i=0;i<problems::count;++i)
        for(int j=0;j<i;++j)CHECK(wcscmp(problems::entries[i].mod,problems::entries[j].mod));
    puts("PASS reports from four threads");
}
MainList nativeList{};
void nativeMenu(void*){nativeList.count=3;}
void testMenu(){
    clear();
    static MainList list{},before{};
    for(int n:{0,3,30,35}){
        list.count=n;
        for(int i=0;i<30;++i){swprintf_s(list.rows[i].title,L"Row %d",i);list.rows[i].style=i;}
        before=list;
        MainLayout layout;
        layout.arrange(list);
        CHECK(!memcmp(&list,&before,sizeof list)&&!layout.owner);
        int event=1,index=2;
        CHECK(!layout.translate(list,event,index)&&event==1&&index==2);
    }
    CHECK(!logs&&mainActions.sealed);
    const TsmMainMenuAction late{sizeof(late),"late",L"Late",VUE_MAIN_END,0,[](void*){},nullptr};
    CHECK(!api.registerMainMenuAction(&late)&&!mainActions.count);

    // The builder of the game shows the report.
    clear();
    static unsigned char object[0x5070];
    previousMain=nativeMenu;
    CHECK(send(L"Menu mod",L"Off."));
    for(int i=0;i<61;++i){CHECK(!dialogs);buildMain(object);}
    CHECK(dialogs==1&&!reinterpret_cast<MainList*>(object+0x11e0)->count&&!logged.empty());
    puts("PASS native menu without extra entries stays the same, and the builder shows reports");
}
}
void choiceProtectionTests(){
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const size_t page=info.dwPageSize;
    auto memory=static_cast<unsigned char*>(VirtualAlloc(nullptr,3*page,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    CHECK(memory);
    Registry r;
    CHECK(r.addExclusion("electric","123/control"));
    r.seal();
    Tool parent{"coal"},house{"control"},other{"foreign"};
    auto choices=new(memory+2*page-2*sizeof(Tool*)) Tool*[3]{&parent,&house,&other};
    auto start=reinterpret_cast<uintptr_t>(choices);
    auto end=start+3*sizeof(Tool*);
    auto item=new(memory) Item{&parent,{start,end,end}};
    auto filter=[&](const char* category){
        return r.filterChoices(*lookup(category),*item,[](uintptr_t,size_t){return true;},writableChoices,
            [&](Tool* t,char (&id)[128]){strcpy_s(id,t==&house?"123/control":"456/control");return true;});
    };
    DWORD old{};
    CHECK(VirtualProtect(memory+2*page,page,PAGE_READONLY,&old));
    CHECK(filter("electric")==-1&&choices[1]==&house&&item->choices.end==end);
    CHECK(VirtualProtect(memory+2*page,page,PAGE_READWRITE,&old));
    CHECK(VirtualProtect(memory,page,PAGE_READONLY,&old));
    CHECK(filter("electric")==-1&&choices[1]==&house&&item->choices.end==end);
    CHECK(VirtualProtect(memory+page,2*page,PAGE_READONLY,&old));
    CHECK(filter("terraintools")==0&&choices[1]==&house&&item->choices.end==end);
    CHECK(VirtualProtect(memory,3*page,PAGE_READWRITE,&old));
    CHECK(filter("electric")==1&&choices[1]==&other&&item->choices.end==end-sizeof(Tool*));
    CHECK(VirtualFree(memory,0,MEM_RELEASE));
    puts("PASS read-only choice storage, page boundary, unchanged group and writable retry");
}
int main(){
    choiceProtectionTests();
    static TsmHost h{};
    h.log=logLine;h.readablePtr=readable;
    h.exeModule=GetModuleHandleW(nullptr);
    h.engineModule=LoadLibraryW(L"bcrypt.dll");
    host=&h;
    CHECK(h.engineModule);
    problems::dialog=fakeDialog;

    // The real hook check fails for this program.
    CHECK(!TsmPluginStart());
    CHECK(!send(L"Mod",L"No menu.")&&!problems::count);
    CHECK(logged.find("Mod: No menu. Found there: unknown")!=std::string::npos);
    CHECK(logged.find("The player will not see this report.")!=std::string::npos);
    selfProblem(L"Off.");
    CHECK(!problems::count);
    frames(100);CHECK(!dialogs);
    puts("PASS no main menu hook: log only");

    problems::hookReady=yes;
    clear();
    selfProblem(L"Off.");selfProblem(L"Off.");
    CHECK(problems::count==1&&!wcscmp(problems::entries[0].mod,L"Vanilla UI Extender"));
    testInput();
    testOwner();
    testDialog();
    testLimits();
    testThreads();
    testMenu();
}
