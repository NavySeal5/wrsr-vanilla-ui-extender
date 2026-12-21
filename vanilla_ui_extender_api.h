#pragma once
#define TSM_SERVICE_VANILLA_UI_EXTENDER "Tesmio.BuildMenu"
#define TSM_VANILLA_UI_EXTENDER_VERSION 1u
typedef struct TsmVanillaUIExtenderItem {
    unsigned structSize;
    const char *id, *category, *section;
    const wchar_t* sectionTitle;
    const char* icon;
    int sectionOrder, itemOrder;
    void (*onClick)(void*);
    void* userData;
} TsmVanillaUIExtenderItem;
typedef struct TsmSidebarAction {
    unsigned structSize;
    const char* id;          // editor/maintab_<id>.png
    const wchar_t* title;    // hover text
    int order;
    void (*onClick)(void*);
    void* userData;
} TsmSidebarAction;
typedef struct TsmVanillaUIExtenderChoice {
    const char* id;
    const char* icon;
    void (*onClick)(void*);
    void* userData;
} TsmVanillaUIExtenderChoice;
enum VuePlace {
    VUE_ECONOMY, VUE_VEHICLES, VUE_LINES, VUE_OVERLAYS, VUE_REPLACEMENT,
    VUE_MINIMAP, VUE_VIEW, VUE_BUILD_SETTINGS, VUE_PLACE_COUNT
};
typedef struct TsmVanillaUIExtenderApi {
    unsigned structSize;
    int (*registerItem)(const TsmVanillaUIExtenderItem*);
    // Since 1.1. Check structSize first. Position is a zero-based gap in
    // the original section. -1 appends. Only itemOrder orders ties.
    // The native title replaces section, sectionTitle and sectionOrder.
    int (*registerNative)(const TsmVanillaUIExtenderItem*,int titleId,int position);
    // Since 1.2. Declare the category and its item together, in any load order.
    // The game loads media_soviet/editor/bottomtab_<category>.png.
    int (*registerCategoryItem)(const TsmVanillaUIExtenderItem*,const wchar_t* categoryTitle);
    // Since 1.3. Check structSize before use.
    int (*registerSidebarAction)(const TsmSidebarAction*);
    // Since 1.4. Attach once after registering the level 2 button.
    // The array specifies display order. A successful call replaces the
    // direct action with a group. The parent is absent from level 3.
    int (*registerChoices)(const char* parentId,const TsmVanillaUIExtenderChoice* choices,unsigned count);
    // Since 1.5. Check structSize. Actions keep the native tab selected.
    int (*registerPlaceAction)(int place,const TsmSidebarAction*);
} TsmVanillaUIExtenderApi;
