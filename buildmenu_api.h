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
typedef struct TsmSidebarAction {
    unsigned structSize;
    const char* id;          // editor/maintab_<id>.png
    const wchar_t* title;    // hover text
    int order;
    void (*onClick)(void*);
    void* userData;
} TsmSidebarAction;
typedef struct TsmBuildMenuChoice {
    const char* id;
    const char* icon;
    void (*onClick)(void*);
    void* userData;
} TsmBuildMenuChoice;
typedef struct TsmBuildMenuApi {
    unsigned structSize;
    int (*registerItem)(const TsmBuildMenuItem*);
    // Since 1.1. Check structSize first. Position is a zero-based gap in
    // the original section. -1 appends. Only itemOrder orders ties.
    // The native title replaces section, sectionTitle and sectionOrder.
    int (*registerNative)(const TsmBuildMenuItem*,int titleId,int position);
    // Since 1.2. Declare the category and its item together, in any load order.
    // The game loads media_soviet/editor/bottomtab_<category>.png.
    int (*registerCategoryItem)(const TsmBuildMenuItem*,const wchar_t* categoryTitle);
    // Since 1.3. Check structSize before use.
    int (*registerSidebarAction)(const TsmSidebarAction*);
    // Since 1.4. Attach once after registering the level 2 button.
    // The array specifies display order. A successful call replaces the
    // direct action with a group. The parent is absent from level 3.
    int (*registerChoices)(const char* parentId,const TsmBuildMenuChoice* choices,unsigned count);
} TsmBuildMenuApi;
