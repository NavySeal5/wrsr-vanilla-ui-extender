// Problem reports from mods, since 1.20. The player gets one dialog in the main menu.
// Included in plugin.cpp after main_menu.inl.
#pragma comment(lib,"user32.lib")
namespace problems {
struct Entry {wchar_t mod[64],reason[256],dll[64];bool shown;};
constexpr int limit=32,perDialog=8,delay=60;
Entry entries[limit];
int count,more; // more: reports that did not fit.
SRWLOCK lock=SRWLOCK_INIT;
int waited; // Menu frames with a report that was not shown.
bool showing;

template<size_t N> void truncate(wchar_t (&to)[N],const wchar_t* from){
    wcsncpy_s(to,from,_TRUNCATE);
    const size_t n=wcslen(to);
    if(n&&IS_HIGH_SURROGATE(to[n-1]))to[n-1]=0;
}
bool copy(const TsmProblem* p,Entry& e,const void*& site,const void*& target){
    __try{
        if(!p||p->structSize<sizeof(*p)||!p->mod||!p->reason)return false;
        truncate(e.mod,p->mod);
        truncate(e.reason,p->reason);
        site=p->site;target=p->target;
        return e.mod[0]&&e.reason[0];
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// The module of executable image code.
HMODULE moduleOf(const void* p){
    constexpr DWORD code=PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY;
    MEMORY_BASIC_INFORMATION m{};
    HMODULE module=nullptr;
    if(!VirtualQuery(p,&m,sizeof m)||m.State!=MEM_COMMIT||m.Type!=MEM_IMAGE||!(m.Protect&code)||
       !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(p),&module))return nullptr;
    return module;
}
bool fetch(const unsigned char* p,void* to,size_t size){
    if(!host->readablePtr(p,size))return false;
    memcpy(to,p,size);
    return true;
}
// The destination of a known jump at p, or null. A call counts only at a changed call site.
const unsigned char* jump(const unsigned char* p,bool call){
    unsigned char b[12];
    int32_t offset;
    const unsigned char* to=nullptr;
    if(!fetch(p,b,2))return nullptr;
    if(b[0]==0xff&&b[1]==0x25){
        if(!fetch(p,b,6))return nullptr;
        memcpy(&offset,b+2,4);
        if(!fetch(p+6+offset,&to,sizeof to))return nullptr;
    }else if(b[0]==0xe9||(call&&b[0]==0xe8)){
        if(!fetch(p,b,5))return nullptr;
        memcpy(&offset,b+1,4);
        to=p+5+offset;
    }else if(b[0]==0x48&&b[1]==0xb8){
        if(!fetch(p,b,12)||b[10]!=0xff||b[11]!=0xe0)return nullptr;
        memcpy(&to,b+2,sizeof to);
    }
    return to;
}
// Follow the jumps from the code to a mod DLL. The game and its engine are not mods.
void owner(const void* code,bool site,wchar_t (&name)[64]){
    auto p=static_cast<const unsigned char*>(code);
    bool call=false;
    for(int hop=0;p;++hop){
        const HMODULE module=moduleOf(p);
        if(module&&module!=static_cast<HMODULE>(host->exeModule)&&module!=static_cast<HMODULE>(host->engineModule)){
            wchar_t path[MAX_PATH];
            const DWORD n=GetModuleFileNameW(module,path,MAX_PATH);
            if(!n||n>=MAX_PATH)return;
            auto leaf=wcsrchr(path,L'\\');
            truncate(name,leaf?leaf+1:path);
            return;
        }
        if(hop==8||(call&&hop==1&&module))return; // A call to game code is an original call.
        if(!hop)call=site&&host->readablePtr(p,1)&&*p==0xe8;
        p=jump(p,site&&!hop);
    }
}
// The loader log takes narrow text. One other character must not remove the line.
template<size_t N> void plain(wchar_t (&text)[N]){
    for(auto& c:text)if(c&&(c<32||c>126))c=L'?';
}
BOOL CALLBACK gameWindow(HWND window,LPARAM result){
    if(!IsWindowVisible(window)||GetWindow(window,GW_OWNER))return TRUE;
    *reinterpret_cast<HWND*>(result)=window;
    return FALSE;
}
void messageBox(const wchar_t* text,const wchar_t* title){
    HWND window=nullptr; // The menu builder runs on the thread of the game window.
    EnumThreadWindows(GetCurrentThreadId(),gameWindow,reinterpret_cast<LPARAM>(&window));
    int shows=1; // The game can hide the system pointer.
    while(ShowCursor(TRUE)<0&&shows<16)++shows;
    MessageBoxW(window,text,title,MB_OK|MB_ICONWARNING|MB_SETFOREGROUND);
    while(shows--)ShowCursor(FALSE);
}
// Tests replace these two.
bool (*hookReady)()=mainReady;
void (*dialog)(const wchar_t* text,const wchar_t* title)=messageBox;

// This advice applies only to the current construction menu. A reload
// restores the native tools, so never add it to the startup report.
void constructionFailure(const char* id){
    host->log("Vanilla UI Extender construction action %s failed. Reload the republic to restore the original buttons.",id);
    if(showing)return;
    wchar_t name[64]{},text[256];
    MultiByteToWideChar(CP_ACP,0,id,-1,name,int(std::size(name)));
    swprintf_s(text,L"Construction action %ls failed.\nReload the republic to restore the original buttons.",name);
    showing=true;
    dialog(text,L"Vanilla UI Extender");
    showing=false;
}

int report(const TsmProblem* p){
    Entry e{};
    const void* site=nullptr;
    const void* target=nullptr;
    if(!copy(p,e,site,target)){
        host->log("Vanilla UI Extender rejected an invalid problem report");
        return 0;
    }
    // Look now. The code can change later.
    if(target)owner(target,false,e.dll);
    if(!e.dll[0]&&site)owner(site,true,e.dll);
    Entry line=e;
    plain(line.mod);plain(line.reason);plain(line.dll);
    host->log("Vanilla UI Extender problem report: %ls: %ls Found there: %ls",
              line.mod,line.reason,line.dll[0]?line.dll:L"unknown");
    if(!hookReady()){
        host->log("Vanilla UI Extender main menu is unavailable. The player will not see this report.");
        return 0;
    }
    AcquireSRWLockExclusive(&lock);
    int i=0;
    while(i<count&&(wcscmp(entries[i].mod,e.mod)||wcscmp(entries[i].reason,e.reason)))++i;
    const bool accepted=i<limit;
    if(!accepted)++more;
    else if(i==count)entries[count++]=e;
    ReleaseSRWLockExclusive(&lock);
    if(!accepted)host->log("Vanilla UI Extender problem list is full");
    return accepted;
}
// Make the dialog text and mark its reports as shown. False if there is no new report.
template<size_t N> bool take(wchar_t (&text)[N]){
    size_t length=0;
    auto add=[&](const wchar_t* format,auto... values){
        const int n=_snwprintf_s(text+length,N-length,_TRUNCATE,format,values...);
        length=n<0?wcslen(text):length+n;
    };
    int found=0;
    add(L"Some mods could not start correctly.\n\n");
    AcquireSRWLockExclusive(&lock);
    for(int i=0;i<count;++i){
        auto& e=entries[i];
        if(e.shown)continue;
        e.shown=true;
        if(++found>perDialog)continue;
        add(L"%ls\n%ls\n",e.mod,e.reason);
        if(e.dll[0])add(L"Found at the game function: %ls\n",e.dll);
        add(L"\n");
    }
    int rest=found>perDialog?found-perDialog:0;
    if(found){rest+=more;more=0;}
    ReleaseSRWLockExclusive(&lock);
    if(rest)add(L"And %d more.\n\n",rest);
    add(L"The file tesmioloader.log contains more details.");
    return found>0;
}
bool pending(){
    AcquireSRWLockShared(&lock);
    bool found=false;
    for(int i=0;i<count&&!found;++i)found=!entries[i].shown;
    ReleaseSRWLockShared(&lock);
    return found;
}
// Call in each frame of the main menu, on the game thread.
void frame(){
    if(showing)return; // The dialog can run the menu again.
    if(!pending()){waited=0;return;}
    if(++waited<=delay)return; // Let the menu appear first.
    waited=0;
    wchar_t text[4096]{};
    if(!take(text))return;
    showing=true;
    dialog(text,L"Mod problems");
    showing=false;
}
}
void selfProblem(const wchar_t* reason,const void* site){
    const TsmProblem p{sizeof(p),L"Vanilla UI Extender",reason,site,nullptr};
    problems::report(&p);
}
