#pragma once
#include <excpt.h>

namespace callbacks {
inline long (*filter)(const char*,void*){};
inline void (*log)(const char*,...){};

// Keep C++ unwinding separate from the Windows exception handler.
template<class Body> bool call(Body& body){
    try {body();return true;}
    catch(...){return false;}
}
template<class Body> bool guarded(const char* id,Body& body){
    __try {return call(body);}
    __except(filter?filter(id,GetExceptionInformation()):EXCEPTION_EXECUTE_HANDLER){return false;}
}
template<class Fn,class Body> bool invoke(const char* id,Fn& fn,Body body){
    if(!fn)return false;
    if(guarded(id,body))return true;
    fn=nullptr;
    if(log)log("Vanilla UI Extender disabled a failed callback for %s",id);
    return false;
}
inline bool click(const char* id,void (*&fn)(void*),void* data){
    return invoke(id,fn,[&]{fn(data);});
}
inline bool active(const char* id,int (*&fn)(void*),void* data){
    bool result=false;
    return invoke(id,fn,[&]{result=fn(data)!=0;})&&result;
}
}
