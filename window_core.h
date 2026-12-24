#pragma once
// Window order and ownership of the mouse, Escape and the keyboard. No Windows or game calls.
#include <cstddef>
#include <cstring>
#include <vector>
#include "vanilla_ui_extender_api.h"

namespace windowCore {
constexpr int maxWindows=32,maxAreas=8,buttonCount=3;
constexpr int none=-1,game=-2,swallowed=-3; // Owners. A value from 0 is a window.
constexpr int closeEvent=-1;                // Event type: run the close callback.
constexpr unsigned keyCount=256,escapeKey=0x1B;
constexpr std::size_t queueLimit=128;       // Releases can go above it, see push.

struct Sample { // True input of one frame, before a part of it is hidden.
    bool focused,known;
    float x,y;
    bool held[buttonCount],pressed[buttonCount];
    float wheel;
    bool escapeHeld,escapePressed;
};
struct Hide { bool button[buttonCount],wheel,escape; };
struct Event { int window; TsmWindowInput in; };

struct Core {
    struct Window {
        bool open{},disabled{},keyboard{};
        int areaCount{};
        TsmRect areas[maxAreas]{};
    };
    Window windows[maxWindows]{};
    int count{};
    int order[maxWindows]{},openCount{}; // order[0] is the front window.
    int owner[buttonCount]{none,none,none};
    bool sent[buttonCount]{};            // The owner got DOWN and needs UP.
    int escape=none;
    int hover=none;                      // The window that has the pointer.
    float x{},y{};
    bool primed{},blurred{};
    int target=none;                     // Keyboard window.
    bool noKeyboard{};                   // The keyboard binding failed.
    bool delivered[keyCount]{};          // Keys down in the target window.
    bool eaten[keyCount]{};              // Keys that the game must not see until their release.
    bool lastEaten{};
    bool hidden[keyCount]{};             // Scan codes hidden in the input arrays until release.
    int hiddenCount{};
    std::vector<Event> events;

    int add(){return count<maxWindows?count++:none;}
    int front()const{return openCount?order[0]:none;}
    bool owns()const{
        for(int o:owner)if(o>=0)return true;
        return false;
    }
    // False: the input of the game must stay unchanged.
    bool active()const{
        for(int o:owner)if(o>=0||o==swallowed)return true;
        return openCount||escape==swallowed||hiddenCount;
    }
    static bool releases(int type){
        return type==VUE_INPUT_UP||type==VUE_INPUT_KEY_UP||type==VUE_INPUT_CANCEL||type==closeEvent;
    }
    // Releases ignore the limit. Their number stays bounded: UP and KEY_UP follow only a
    // queued DOWN, and CANCEL and close are queued one time for each window.
    bool push(int w,int type,int button=0,float wheel=0,unsigned code=0){
        if(windows[w].disabled)return false;
        const Event e{w,{sizeof(TsmWindowInput),type,x,y,button,wheel,code}};
        if(type==VUE_INPUT_MOVE&&!events.empty()&&events.back().window==w&&events.back().in.type==type){
            events.back()=e;return true;
        }
        if(type==VUE_INPUT_CANCEL||type==closeEvent){
            for(auto i=events.rbegin();i!=events.rend();++i)
                if(i->window==w){
                    if(i->in.type==type)return true;
                    break;
                }
        }
        if(!releases(type)&&events.size()>=queueLimit)return false;
        events.push_back(e);
        return true;
    }
    void retarget(){
        int next=front();
        if(next>=0&&(!windows[next].keyboard||blurred||noKeyboard))next=none;
        if(next==target)return;
        if(target>=0)for(unsigned key=0;key<keyCount;++key){
            if(delivered[key])push(target,VUE_INPUT_KEY_UP,0,0,key);
            delivered[key]=false;
        }
        target=next;
    }
    void forget(){
        for(int i=0;i<buttonCount;++i){owner[i]=none;sent[i]=false;}
        escape=none;hover=none;primed=false;
    }
    bool remove(int w){
        int at=0;
        while(at<openCount&&order[at]!=w)++at;
        if(at==openCount)return false;
        for(;at+1<openCount;++at)order[at]=order[at+1];
        --openCount;
        return true;
    }
    void open(int w){
        if(w<0||w>=count||windows[w].disabled)return;
        // No frame was read while idle, so the old owners are not valid.
        if(!active())forget();
        remove(w);
        for(int i=openCount;i>0;--i)order[i]=order[i-1];
        order[0]=w;++openCount;
        windows[w].open=true;
        retarget();
    }
    void close(int w){
        if(w<0||w>=count||!remove(w))return;
        windows[w].open=false;
        bool had=hover==w||target==w;
        for(int i=0;i<buttonCount;++i)
            if(owner[i]==w){owner[i]=swallowed;sent[i]=false;had=true;}
        if(hover==w)hover=none;
        retarget();
        if(had)push(w,VUE_INPUT_CANCEL);
    }
    void disable(int w){
        if(w<0||w>=count)return;
        windows[w].disabled=true; // Stops all new events.
        close(w);
        std::size_t keep=0;
        for(const auto& e:events)if(e.window!=w)events[keep++]=e;
        events.resize(keep);
    }
    void setAreas(int w,const TsmRect* areas,unsigned n){
        if(w<0||w>=count)return;
        auto& window=windows[w];
        window.areaCount=0;
        if(!areas)return;
        for(unsigned i=0;i<n&&window.areaCount<maxAreas;++i){
            const auto& r=areas[i];
            // A comparison with NaN is false.
            if(r.right>r.left&&r.bottom>r.top)window.areas[window.areaCount++]=r;
        }
    }
    void setKeyboard(int w,bool wanted){
        if(w<0||w>=count)return;
        windows[w].keyboard=wanted;
        retarget();
    }
    int hit(float px,float py)const{
        for(int k=0;k<openCount;++k){
            const auto& window=windows[order[k]];
            for(int i=0;i<window.areaCount;++i){
                const auto& r=window.areas[i];
                if(px>=r.left&&px<r.right&&py>=r.top&&py<r.bottom)return order[k];
            }
        }
        return none;
    }
    void blur(){
        if(blurred)return;
        blurred=true;
        for(int k=0;k<openCount;++k)push(order[k],VUE_INPUT_CANCEL);
        forget();
        target=none;
        std::memset(delivered,0,sizeof delivered);
        std::memset(eaten,0,sizeof eaten);
        std::memset(hidden,0,sizeof hidden);
        hiddenCount=0;lastEaten=false;
    }
    Hide update(const Sample& s){
        Hide out{};
        if(!s.focused){blur();return out;}
        blurred=false;retarget();
        // Buttons that are down in the first frame were pressed before. They stay with the game.
        const bool first=!primed;
        primed=true;
        if(escape==none&&(s.escapeHeld||s.escapePressed)){
            const int w=front();
            if(!first&&w>=0){
                escape=swallowed;
                close(w);
                push(w,closeEvent);
            }else escape=game;
        }
        out.escape=escape==swallowed;
        if(!s.escapeHeld)escape=none;

        if(s.known){
            if(s.x!=x||s.y!=y){x=s.x;y=s.y;moved=true;}
        }
        const int below=s.known?hit(s.x,s.y):none;
        bool fresh[buttonCount]{};
        for(int i=0;i<buttonCount;++i){
            if(owner[i]!=none||!(s.held[i]||s.pressed[i]))continue;
            if(!first&&below>=0){owner[i]=below;fresh[i]=true;open(below);}
            else owner[i]=!first&&owns()?swallowed:game;
        }
        int pointer=none;
        bool gameDrag=false;
        for(int i=0;i<buttonCount;++i){
            if(pointer<0&&owner[i]>=0)pointer=owner[i];
            gameDrag=gameDrag||(owner[i]==game&&s.held[i]);
        }
        if(pointer<0&&!gameDrag)pointer=below;
        if(pointer!=hover){
            if(hover>=0)push(hover,VUE_INPUT_LEAVE);
            hover=pointer;moved=true;
        }
        if(hover>=0&&moved&&s.known)push(hover,VUE_INPUT_MOVE);
        moved=false;
        for(int i=0;i<buttonCount;++i)
            if(fresh[i])sent[i]=push(owner[i],VUE_INPUT_DOWN,i);
        if(below>=0&&s.wheel!=0)push(below,VUE_INPUT_WHEEL,0,s.wheel);

        const bool owned=owns();
        out.wheel=below>=0||owned;
        for(int i=0;i<buttonCount;++i){
            // The game lost this button. Do not give it back as a new press.
            if(owned&&owner[i]==game)owner[i]=swallowed;
            out.button[i]=owned||owner[i]==swallowed;
            if(!s.held[i]){ // The release frame is still hidden.
                if(owner[i]>=0&&sent[i])push(owner[i],VUE_INPUT_UP,i);
                owner[i]=none;sent[i]=false;
            }
        }
        if(!active())forget();
        return out;
    }
    // The input object has three arrays by scan code: held, pressed and released. The engine
    // reads the device state in each frame and compares it with the held array of the last one.
    void filterKeys(unsigned char* input){
        const bool capture=target>=0;
        if(!capture&&!hiddenCount)return;
        for(unsigned key=0;key<keyCount;++key){
            unsigned char &held=input[key],&pressed=input[keyCount+key],&released=input[2*keyCount+key];
            const bool down=held!=0;
            if(capture&&down){
                // The game saw this key go down before the capture. Give it the release now.
                released=!hidden[key]&&!pressed;
                if(!hidden[key]){hidden[key]=true;++hiddenCount;}
                held=pressed=0;
            }else if(hidden[key]){
                held=pressed=released=0;
                if(!down){hidden[key]=false;--hiddenCount;}
            }
        }
    }
    // Window messages. True: the game must not get the message.
    bool keyDown(unsigned key,bool repeat){
        if(key>=keyCount)return false;
        // A repeat stays where the first press went.
        // The input refresh can close the last window before the Escape message arrives.
        lastEaten=repeat?eaten[key]:key==escapeKey?openCount||escape==swallowed:target>=0;
        eaten[key]=lastEaten;
        if(!lastEaten)return false;
        if(target>=0&&key!=escapeKey&&push(target,VUE_INPUT_KEY_DOWN,0,0,key))delivered[key]=true;
        return true;
    }
    bool keyUp(unsigned key){
        if(key>=keyCount)return false;
        const bool eat=eaten[key];
        eaten[key]=false;
        if(delivered[key]&&target>=0)push(target,VUE_INPUT_KEY_UP,0,0,key);
        delivered[key]=false;
        return eat;
    }
    bool character(unsigned code){
        if(target<0)return lastEaten;
        if(code!=escapeKey)push(target,VUE_INPUT_CHAR,0,0,code);
        return true;
    }
private:
    bool moved{};
};
}
