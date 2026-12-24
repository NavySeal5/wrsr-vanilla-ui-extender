#pragma once
#include <cstring>
#include "vanilla_ui_extender_api.h"

namespace speed {
struct Button {
    char id[64]{};
    wchar_t label[4]{};
    void (*click)(void*){};
    int (*active)(void*){};
    void* data{};
    void* texture{};
    char icon[128]{};
};
struct Row {
    Button buttons[2]{};
    unsigned count{};
    bool sealed{};
    bool add(const TsmSpeedButton* items,unsigned n){
        if(sealed||!items||!n||n>2-count)return false;
        for(unsigned i=0;i<n;++i){
            auto& p=items[i];
            if(p.structSize<sizeof(p)||!p.id||!*p.id||strlen(p.id)>=64||
               !p.multiplier||p.multiplier>99||!p.onClick)return false;
            for(unsigned j=0;j<count+i;++j)if(!strcmp(buttons[j].id,p.id))return false;
            auto& b=buttons[count+i];
            strcpy_s(b.id,p.id);
            swprintf_s(b.label,L"%ux",p.multiplier);
            b.click=p.onClick;b.active=p.isActive;b.data=p.userData;
            if(p.icon&&*p.icon){
                if(strlen(p.icon)>=128||p.icon[0]=='/'||p.icon[0]=='\\'||strstr(p.icon,"..")||strchr(p.icon,':'))return false;
                strcpy_s(b.icon,p.icon);
            }
        }
        count+=n;
        return true;
    }
};
struct Layout {
    float weather=280, weatherTextTerm=240, population=430, step=110, extra=70;
    float pitch=45, textEnd=80, icon=43, populationEnd=140;
    float extension=0;
    float panelEnd()const{return population+4*step+extra+textEnd;}
    void moveWeather(unsigned n){
        float shift=n*pitch;
        weather+=shift;
        // The game adds the same term twice to the weather text origin.
        weatherTextTerm+=shift*.5f;
    }
    float center(unsigned i)const{return 252.5f+(i+.5f)*pitch;}
    bool hit(unsigned i,float x,float y)const{
        float left=252.5f+i*pitch;
        return x>=left&&x<left+pitch&&y>=2&&y<57;
    }
};
inline Layout layout(unsigned n,float width,bool panel=false){
    Layout l;
    if(panel&&width<2100+90*n){
        l.pitch=36;
        l.moveWeather(n);
        l.population=l.weather+140;
        l.step=84;
        l.extra=55;
        l.textEnd=65;
        l.icon=34;
        l.populationEnd=119;
        l.extension=l.panelEnd()+40-950;
        return l;
    }
    if(!n&&!panel)return l;
    if(width<1900+90*n){
        l.pitch=36;
        l.step=100;
        l.extra=55;
    }
    l.moveWeather(n);
    l.population+=n*l.pitch;
    l.extension=panel ? l.panelEnd()+40-950 : (l.pitch==36 ? 20 : n*l.pitch);
    return l;
}
}
