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
// Borrowed for this call only. Coordinates and returned height are in scaled pixels.
typedef struct TsmBuildingFrame {
    unsigned structSize;
    const char* asset;
    unsigned buildingType;
    float mapX, mapZ, x, y, scale;
    void *context, *window;
    const void* building;
    void *manager, *font;
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    unsigned long long expansionId;
} TsmBuildingFrame;
typedef struct TsmBuildingSection {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    int order;
    int (*visible)(const TsmBuildingFrame*,void*); // Optional. Null shows all completed buildings.
    float (*draw)(const TsmBuildingFrame*,void*); // Expanded body only. Return height used.
    void* userData;
} TsmBuildingSection;
enum VueSectionPlacement { VUE_BOTTOM, VUE_TOP, VUE_BEFORE, VUE_AFTER };
enum VueMissingAnchor { VUE_FALLBACK_BOTTOM, VUE_SKIP };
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
    // Since 1.6. Append a collapsible section after the native sections.
    int (*registerBuildingSection)(const TsmBuildingSection*);
    // Since 1.7. Anchor is a native name or another section ID, null for top/bottom.
    int (*registerBuildingSectionAt)(const TsmBuildingSection*,int placement,const char* anchor,int missing);
} TsmVanillaUIExtenderApi;
