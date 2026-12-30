// Icon files of mods, since 1.21. Included in plugin.cpp after verifiedModules.
// A mod puts no file into the game's own folders. Its icons are in the media_soviet folder
// of its Workshop item. Search order for a path relative to media_soviet:
//   1. <workshop items>\<item>\media_soviet\<path>              subscribed items
//   2. <game>\media_soviet\workshop_wip\<item>\media_soviet\<path>
//   3. <game>\media_soviet\<path>                                the icons of the game
// The game asks for a relative name. The hook on Load2DFromFile gives it the file that was found.
//
// C3DPath_GetFullPath of the engine puts the path prefix ("media_soviet/") in front of each
// path, also in front of an absolute path. Thus the hook passes a path relative to that folder.
// For a file on a different drive it clears the prefix for this one load. The game does the
// same when it loads a file from its open file dialog.
namespace icons {
constexpr int idLimit=256;
constexpr size_t nameSize=128;  // The game keeps a texture name in a buffer of 0x90 bytes.
constexpr size_t pathLimit=250; // Load2DFromFile keeps 265 bytes of the path.
constexpr const char* loadSymbol="?Load2DFromFile@C3DAPI_D3D11_TEXTURE@@UEAAHPEBDHHIW4_C3DFORMAT@@@Z";
enum Result {Ready,Missing,Unavailable};
struct Entry {
    char source[nameSize]; // The requested path relative to media_soviet.
    wchar_t wide[260];     // The full path of a file in a Workshop item. Empty for a game icon.
    char file[260];
    std::atomic<bool> failed{false};
};
// The engine can load an icon while a mod registers more paths. Map entries
// keep their addresses. Never remove one or hold the lock in an engine call.
std::map<std::string,Entry,std::less<>> entries;
std::shared_mutex entryMutex;
Entry* findEntry(const char* name){
    std::shared_lock lock(entryMutex);
    auto it=entries.find(name);
    return it==entries.end()?nullptr:&it->second;
}
struct Id {char id[64];char path[nameSize];bool used;};
Id ids[idLimit];
int idCount;

using Load=int(*)(void*,const char*,int,int,unsigned,int);
using GetPrefix=const char*(*)();
using SetPrefix=void(*)(const char*);
Load previous;
GetPrefix getPrefix;
SetPrefix setPrefix;
int hookState; // 0: not installed, 1: installed, -1: it cannot be installed.

std::wstring exeFolder(){
    wchar_t file[MAX_PATH]{};
    const DWORD n=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!n||n>=MAX_PATH)return {};
    auto leaf=wcsrchr(file,L'\\');
    if(!leaf)return {};
    return std::wstring(file,leaf);
}
void** engineSlot(void*& expected){
    if(!verifiedModules()||!bind(engine,loadSymbol,0x179f0)||
       !bind(engine,"?C3DPath_GetPathPrefix@@YAPEADXZ",0x77280)||
       !bind(engine,"?C3DPath_SetPathPrefix@@YAXPEBD@Z",0x77290))return nullptr;
    getPrefix=reinterpret_cast<GetPrefix>(engine+0x77280);
    setPrefix=reinterpret_cast<SetPrefix>(engine+0x77290);
    expected=engine+0x179f0;
    return reinterpret_cast<void**>(engine+0x188c68); // Slot 2 of the texture class.
}
// Tests replace these.
std::wstring (*gameFolder)()=exeFolder;
void** (*findSlot)(void*& expected)=engineSlot;
DWORD (WINAPI *shortPath)(LPCWSTR,LPWSTR,DWORD)=GetShortPathNameW;

std::wstring game,workshop;
std::vector<std::wstring> subscribed,unpublished; // Item folders.
bool scanned;

std::wstring widen(const char* text){
    const int n=MultiByteToWideChar(CP_ACP,0,text,-1,nullptr,0);
    if(n<1)return {};
    std::wstring wide(n,0);
    MultiByteToWideChar(CP_ACP,0,text,-1,wide.data(),n);
    wide.resize(n-1);
    return wide;
}
// False if the code page cannot represent each character.
bool narrow(const std::wstring& wide,std::string& text){
    const bool utf=GetACP()==CP_UTF8;
    const DWORD flags=utf?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS;
    BOOL lost=FALSE;
    char buffer[1024];
    const int n=WideCharToMultiByte(CP_ACP,flags,wide.c_str(),-1,buffer,sizeof buffer,nullptr,utf?nullptr:&lost);
    if(n<1||lost)return false;
    text=buffer;
    return true;
}
// One character that the code page does not have must not remove a log line.
std::string printable(const std::wstring& wide){
    char buffer[1024]{};
    WideCharToMultiByte(CP_ACP,0,wide.c_str(),-1,buffer,sizeof buffer-1,nullptr,nullptr);
    return buffer;
}
bool validPath(const char* path){
    if(!path)return false;
    const size_t length=strnlen(path,nameSize);
    if(length<5||length>=nameSize||path[0]=='/'||_stricmp(path+length-4,".png")||strstr(path,".."))return false;
    for(size_t i=0;i<length;++i)
        if(static_cast<unsigned char>(path[i])<32||strchr("\\:*?\"<>|",path[i]))return false;
    return true;
}
bool validId(const char* id){
    if(!id||!*id||strnlen(id,64)>=64)return false;
    for(auto c=id;*c;++c)
        if(!((*c>='a'&&*c<='z')||(*c>='0'&&*c<='9')||*c=='_'))return false;
    return true;
}
// Numbers in numeric order, then other names.
bool itemOrder(const std::wstring& a,const std::wstring& b){
    auto number=[](const std::wstring& s){
        const auto leaf=s.substr(s.find_last_of(L'\\')+1);
        const bool digits=leaf.find_first_not_of(L"0123456789")==std::wstring::npos;
        const auto first=digits?leaf.find_first_not_of(L'0'):0;
        const auto value=first==std::wstring::npos?std::wstring():leaf.substr(first);
        return std::make_tuple(!digits,digits?value.size():0,value,leaf);
    };
    return number(a)<number(b);
}
std::vector<std::wstring> folders(const std::wstring& root){
    std::vector<std::wstring> found;
    WIN32_FIND_DATAW data;
    const HANDLE search=FindFirstFileW((root+L"\\*").c_str(),&data);
    if(search==INVALID_HANDLE_VALUE)return found;
    do{
        if((data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&
           wcscmp(data.cFileName,L".")&&wcscmp(data.cFileName,L".."))
            found.push_back(root+L'\\'+data.cFileName);
    }while(FindNextFileW(search,&data));
    FindClose(search);
    std::sort(found.begin(),found.end(),itemOrder);
    return found;
}
std::wstring absolute(const std::wstring& path){
    wchar_t full[1024];
    const DWORD n=GetFullPathNameW(path.c_str(),1024,full,nullptr);
    return n&&n<1024?std::wstring(full,n):path;
}
// Read the folders one time.
void scan(){
    if(scanned)return;
    scanned=true;
    game=gameFolder();
    wchar_t setting[MAX_PATH]{};
    GetPrivateProfileStringW(L"tesmioloader",L"workshop_path",L"",setting,MAX_PATH,
                             (game+L"\\tesmioloader\\tesmioloader.ini").c_str());
    workshop=setting;
    while(!workshop.empty()&&(workshop.back()==L'\\'||workshop.back()==L'/'))workshop.pop_back();
    if(workshop.empty())workshop=absolute(game+L"\\..\\..\\workshop\\content\\784150");
    else if(!(workshop.size()>1&&(workshop[1]==L':'||(workshop[0]==L'\\'&&workshop[1]==L'\\'))))
        workshop=absolute(game+L'\\'+workshop);
    subscribed=folders(workshop);
    unpublished=folders(game+L"\\media_soviet\\workshop_wip");
}
struct Found {std::wstring file;bool native{};};
// The path for a file that the game must open. Empty if the game cannot open it.
std::wstring usable(const std::wstring& file){
    std::wstring result=file;
    std::string ansi;
    if(!narrow(result,ansi)){
        wchar_t brief[1024];
        const DWORD n=shortPath(file.c_str(),brief,1024);
        if(!n||n>=1024||!narrow(std::wstring(brief,n),ansi)){
            host->log("Vanilla UI Extender cannot use %s: the game cannot open a path with these characters",
                      printable(file).c_str());
            return {};
        }
        result.assign(brief,n);
    }
    if(result.size()>pathLimit||ansi.size()>pathLimit){
        host->log("Vanilla UI Extender cannot use %s: the path is longer than %zu characters",
                  printable(file).c_str(),pathLimit);
        return {};
    }
    return result;
}
bool isFile(const std::wstring& path){
    const DWORD attributes=GetFileAttributesW(path.c_str());
    return attributes!=INVALID_FILE_ATTRIBUTES&&!(attributes&FILE_ATTRIBUTE_DIRECTORY);
}
// The path must be valid.
bool locate(const char* path,Found& found,bool report=true){
    scan();
    std::wstring relative=widen(path);
    std::replace(relative.begin(),relative.end(),L'/',L'\\');
    std::wstring first,firstItem;
    for(auto* tier:{&subscribed,&unpublished})for(auto& item:*tier){
        const auto file=item+L"\\media_soviet\\"+relative;
        if(!isFile(file))continue;
        const auto name=item.substr(item.find_last_of(L'\\')+1);
        if(first.empty()){
            first=usable(file);
            firstItem=name;
        }else if(report&&name!=firstItem)
            host->log("Vanilla UI Extender warning: two mods have %s. Used %s, not %s",path,
                      printable(first).c_str(),printable(file).c_str());
    }
    if(!first.empty()){found={first,false};return true;}
    const auto native=game+L"\\media_soviet\\"+relative;
    if(isFile(native)){found={native,true};return true;}
    if(report)host->log("Vanilla UI Extender missing icon %s. Searched %s\\<item>\\media_soviet (%zu items), "
              "%s\\media_soviet\\workshop_wip\\<item>\\media_soviet (%zu items) and %s\\media_soviet",path,
              printable(workshop).c_str(),subscribed.size(),printable(game).c_str(),unpublished.size(),
              printable(game).c_str());
    return false;
}

// The path of a file from a folder, both absolute. Empty for a different drive.
std::wstring fromFolder(const std::wstring& folder,const std::wstring& file){
    auto split=[](const std::wstring& path){
        std::vector<std::wstring> parts;
        size_t start=0;
        while(start<path.size()){
            size_t end=path.find_first_of(L"\\/",start);
            if(end==std::wstring::npos)end=path.size();
            if(end>start)parts.push_back(path.substr(start,end-start));
            start=end+1;
        }
        return parts;
    };
    const auto from=split(folder),to=split(file);
    size_t common=0;
    while(common<from.size()&&common+1<to.size()&&
          CompareStringOrdinal(from[common].c_str(),-1,to[common].c_str(),-1,TRUE)==CSTR_EQUAL)++common;
    if(!common||from[0].size()!=2||from[0][1]!=L':')return {};
    std::wstring result;
    for(size_t i=common;i<from.size();++i)result+=L"../";
    for(size_t i=common;i<to.size();++i){
        result+=to[i];
        if(i+1<to.size())result+=L'/';
    }
    return result;
}
// Release the path strings before the engine call. A Windows fault can bypass
// their destructors when the caller uses /EHsc.
bool relativePath(const char* prefix,const wchar_t* file,char (&out)[pathLimit+1]){
    const auto folder=absolute(*prefix?widen(prefix):L".");
    const auto path=fromFolder(folder,file);
    std::string text;
    if(path.empty()||!narrow(path,text)||text.size()>pathLimit)return false;
    strcpy_s(out,text.c_str());
    return true;
}
// Keep the prefix change inside one unwind scope, including Windows faults.
int loadAbsolute(void* texture,const char* file,int width,int height,unsigned levels,int format,const char* saved){
    __try {
        setPrefix("");
        return previous(texture,file,width,height,levels,format);
    }__finally {setPrefix(saved);}
}
bool loaded(int result){return result==0||result==3;}
int load(void* texture,const char* path,int width,int height,unsigned levels,int format){
    auto entry=path?findEntry(path):nullptr;
    if(!entry)return previous(texture,path,width,height,levels,format);
    // A thrown exception can skip the return code. Leave the failure set in that case.
    entry->failed=true;
    int result;
    if(!entry->wide[0]){
        result=previous(texture,entry->source,width,height,levels,format);
    }else{
        const char* prefix=getPrefix();
        char relative[pathLimit+1];
        if(relativePath(prefix,entry->wide,relative)){
            result=previous(texture,relative,width,height,levels,format);
        }else{
            char saved[512];
            if(strnlen(prefix,sizeof saved)==sizeof saved){
                host->log("Vanilla UI Extender cannot save the texture prefix for %s",path);
                return 1;
            }
            strcpy_s(saved,prefix);
            result=loadAbsolute(texture,entry->file,width,height,levels,format,saved);
        }
    }
    // 3: the game already has this image, for example from registerTexture. It uses it again.
    entry->failed=!loaded(result);
    if(!loaded(result))host->log("Vanilla UI Extender cannot load %s for %s (result %d)",
                        entry->wide[0]?entry->file:entry->source,path,result);
    return result;
}
bool install(){
    void* expected=nullptr;
    void** slot=findSlot(expected);
    if(!slot||!host->readablePtr(slot,sizeof *slot))return false;
    void* target=*slot;
    if(target!=expected&&!known(target,"texture load"))return false;
    previous=reinterpret_cast<Load>(target);
    DWORD protection,ignored;
    if(!VirtualProtect(slot,sizeof *slot,PAGE_READWRITE,&protection))return false;
    const bool ok=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(load),target)==target;
    VirtualProtect(slot,sizeof *slot,protection,&ignored);
    return ok;
}
bool hooked(){
    if(!hookState){
        hookState=install()?1:-1;
        if(hookState<0){
            host->log("Vanilla UI Extender cannot redirect texture files. Check the game version and other hooks.");
            selfProblem(L"Some mod icons are off. The game version or another mod does not match.");
        }
    }
    return hookState>0;
}
// Make the game load the file at path when it asks for name.
Result resolve(const char* name,const char* path,bool recheck=false)try{
    if(!name||strnlen(name,nameSize)>=nameSize)return Missing;
    if(auto entry=findEntry(name)){
        if(recheck){
            if(entry->failed||strcmp(entry->source,path))return Missing;
            if(entry->wide[0])return isFile(entry->wide)?Ready:Missing;
        }
        if(path&&strcmp(entry->source,path))
            host->log("Vanilla UI Extender %s already uses %s, not %s",name,entry->source,path);
        return Ready;
    }
    if(!validPath(path)){
        host->log("Vanilla UI Extender does not search the icon %.127s. Use a path relative to media_soviet "
                  "with forward slashes and .png.",name);
        return Missing;
    }
    Found found;
    if(!locate(path,found,!recheck))return Missing;
    if(found.native&&!strcmp(name,path))return Ready; // The game finds it.
    // A rebuild can reuse an existing texture hook, but must never install one.
    if(recheck&&hookState!=1)return Missing;
    if(!hooked())return Unavailable;
    std::string ansi;
    if(!found.native&&!narrow(found.file,ansi))return Missing;
    {
        std::unique_lock lock(entryMutex);
        auto [it,added]=entries.try_emplace(name);
        if(!added)return Ready;
        auto& e=it->second;
        strcpy_s(e.source,path);
        wcscpy_s(e.wide,found.native?L"":found.file.c_str());
        strcpy_s(e.file,ansi.c_str());
    }
    if(verboseLogging){
        if(found.native)host->log("Vanilla UI Extender icon %s is the game file %s",name,path);
        else host->log("Vanilla UI Extender icon %s is %s",name,ansi.c_str());
    }
    return Ready;
}catch(const std::bad_alloc&){
    host->log("Vanilla UI Extender has insufficient memory for icon %s",name);
    return Unavailable;
}
bool replacementReady(const char* path){
    return validPath(path)&&resolve(path,path,true)==Ready;
}
Id* findId(const char* id){
    for(int i=0;i<idCount;++i)if(!strcmp(ids[i].id,id))return ids+i;
    return nullptr;
}
Id* addId(const char* id){
    if(idCount==idLimit){
        host->log("Vanilla UI Extender icon ID table is full. Skipped %s",id);
        return nullptr;
    }
    auto& next=ids[idCount++];
    next={};
    strncpy_s(next.id,id,_TRUNCATE);
    return &next;
}
// API since 1.21.
int useIcon(const char* id,const char* path){
    if(!validId(id)||!validPath(path)){
        host->log("Vanilla UI Extender rejected an invalid icon choice");return 0;
    }
    auto choice=findId(id);
    if(choice&&choice->used){
        host->log("Vanilla UI Extender rejected a late icon choice for %s",id);return 0;
    }
    Found found;
    if(!locate(path,found))return 0;
    if(!choice)choice=addId(id);
    if(!choice)return 0;
    strcpy_s(choice->path,path);
    return 1;
}
}
// The icon of a button or category: editor/<prefix>_<id>.png or the file from useIcon.
bool iconReady(const char* id,const wchar_t* prefix){
    char name[icons::nameSize];
    if(sprintf_s(name,"editor/%ls_%s.png",prefix,id)<0)return false;
    auto choice=icons::findId(id);
    if(!choice&&icons::idCount==icons::idLimit){
        host->log("Vanilla UI Extender icon ID table is full. Skipped %s",id);
        return false;
    }
    if(icons::resolve(name,choice&&choice->path[0]?choice->path:name)!=icons::Ready)return false;
    if(!choice)choice=icons::addId(id);
    if(!choice)return false;
    choice->used=true;
    return true;
}
