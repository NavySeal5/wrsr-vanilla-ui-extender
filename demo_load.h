#pragma once
// Line load test of the demo map layer. No clock and no game calls, so that demo_test.cpp can test it.
constexpr int loadCounts[]={0,1000,10000};
constexpr int loadSteps=sizeof(loadCounts)/sizeof(loadCounts[0]);
struct LoadMeter {
    static constexpr int warmUp=30,window=120,logLimit=3;
    long long frequency{1}; // Timestamp ticks in one second.
    double frameMs{},callMs{}; // The latest average. Valid if windows is not 0.
    int windows{},frames{},skip{warmUp};
    bool started{};
    long long previous{},pending{},frameSum{},callSum{};
    void reset(){
        const long long keep=frequency;
        *this={};
        frequency=keep;
    }
    // The duration of the lines call in the current draw.
    void call(long long ticks){pending=ticks;}
    // Call at each draw. An interval contains the lines call of the draw before it.
    // Return true if a new average must go to the log.
    bool frame(long long now){
        const long long interval=now-previous,inside=pending;
        const bool first=!started;
        previous=now;pending=0;started=true;
        // Longer than 1 s: a pause or a load.
        if(first||interval>frequency)return false;
        if(skip){--skip;return false;}
        frameSum+=interval;callSum+=inside;
        if(++frames<window)return false;
        frameMs=1000.0*double(frameSum)/double(frequency)/window;
        callMs=1000.0*double(callSum)/double(frequency)/window;
        frames=0;frameSum=callSum=0;
        return ++windows<=logLimit;
    }
};
