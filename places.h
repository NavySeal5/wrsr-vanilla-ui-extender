#pragma once
#include "sidebar.h"

namespace menu {
struct Place {
    Sidebar entries{};
    void* textures[16]{};
    bool add(int target,const TsmSidebarAction* action,decltype(Action::draw) draw=nullptr){
        // The resource strip has two empty cells between bauxite and text.
        // Lines has five native tabs. The ninth would wrap onto the filters.
        int limit=target==VUE_SETTINGS?8:target==VUE_MINIMAP?2:(target==VUE_LINES?3:4);
        return entries.count<limit&&entries.add(action,draw);
    }
    void seal(){
        auto& s=entries;
        std::sort(s.actions,s.actions+s.count,[](const Action& a,const Action& b){
            return a.order!=b.order?a.order<b.order:strcmp(a.key,b.key)<0;
        });
        s.sealed=true;
    }
};
inline int panelTarget(int title){
    switch(title){
    case 1500:return VUE_ECONOMY;
    case 8000:return VUE_VEHICLES;
    case 8080:return VUE_LINES;
    case 59027:return VUE_OVERLAYS;
    case 4206:return VUE_REPLACEMENT;
    default:return -1;
    }
}
struct Cell {
    float x,y,size;
    bool contains(float px,float py)const{
        return px>=x&&py>=y&&px<x+size&&py<y+size;
    }
};
// An icon of the "Other" row on the Settings page. x and y are the CENTRE of the icon,
// not a corner, because the game draws this row in that way. Do not use contains().
// The first five slots share the row with the native icons. More slots are in rows of
// five below the end of the page content.
inline Cell settingsCell(int index,int native,float top,float end,float scale){
    const int slot=native+index,row=slot/5;
    return {(140+85*(slot%5))*scale,row?end+(66+92*(row-1))*scale:top+364*scale,92*scale};
}
// Panel origin is the right edge and the game's title reference line.
// tabs is the number of trade tabs that the game shows now.
inline Cell cell(int target,int index,float x,float y,float width,float scale,int tabs=8){
    float i=float(index);
    if(target==VUE_MINIMAP)
        return {x+.06f*width,y+(1.06f+i)*width,.88f*width};
    if(target!=VUE_ECONOMY)return {};
    // The game puts its first tab at 130 and the next tabs at steps of 64.
    // Continue this row up to the panel edge. The other buttons use the title strip.
    const int slot=tabs+index;
    const auto fits=[&](int s){return (130+64*s)*scale<=x-70*scale;};
    if(fits(slot))return {(130+64*slot)*scale,y+15*scale,56*scale};
    i=float(index);
    for(int s=tabs;s<slot&&fits(s);++s)--i;
    // Reserve the last 38 units for the close button.
    return {x-(64+29*i)*scale,y-25*scale,26*scale};
}
}
