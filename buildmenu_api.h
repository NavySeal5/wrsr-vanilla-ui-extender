#pragma once
#define TSM_SERVICE_BUILDMENU "Tesmio.BuildMenu"
#define TSM_BUILDMENU_VERSION 1u
typedef struct TsmBuildMenuItem {
    unsigned structSize;
    const char *id, *category, *section;
    const wchar_t* sectionTitle;
    const char* icon;
    int sectionOrder, itemOrder;
    void (*onClick)(void*);
    void* userData;
} TsmBuildMenuItem;
typedef struct TsmBuildMenuApi {
    unsigned structSize;
    int (*registerItem)(const TsmBuildMenuItem*);
} TsmBuildMenuApi;
