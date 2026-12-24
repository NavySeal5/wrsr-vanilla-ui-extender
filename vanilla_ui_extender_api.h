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
// Main menu uses the title as a row label. No icon is required.
typedef struct TsmMainMenuAction {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    int position; // VueMainPosition or a zero-based gap in the original list
    int order;
    void (*onClick)(void*);
    void* userData;
} TsmMainMenuAction;
enum VueMainPosition { VUE_MAIN_BEFORE_EXIT=-2, VUE_MAIN_END=-1, VUE_MAIN_TOP=0 };
typedef struct TsmVanillaUIExtenderChoice {
    const char* id;
    const char* icon;
    void (*onClick)(void*);
    void* userData;
} TsmVanillaUIExtenderChoice;
enum VuePlace {
    VUE_ECONOMY, VUE_VEHICLES, VUE_LINES, VUE_OVERLAYS, VUE_REPLACEMENT,
    VUE_MINIMAP, VUE_PLACE_COUNT  // IDs 6 and 7 are retired. Do not reuse them.
};
// Since 1.16. Drawing tools for one callback. Use the pointer only during that call.
// Positions and sizes are in the drawing coordinates of the frame. Colours are 0xAARRGGBB.
// Each function restores the panel state of the game. Invalid values draw nothing.
typedef struct TsmCanvas {
    unsigned structSize;
    float scale;
    void (*fillRect)(const struct TsmCanvas*,float x,float y,float width,float height,unsigned color);
    void (*line)(const struct TsmCanvas*,float x1,float y1,float x2,float y2,float thickness,unsigned color);
    // The texture is a handle from registerTexture. Use 0xffffffff for the original colours.
    void (*image)(const struct TsmCanvas*,int texture,float x,float y,float width,float height,unsigned color);
    // The input functions return 0 in a map layer.
    int (*hover)(const struct TsmCanvas*,float x,float y,float width,float height);
    // Return 1 for a new left press in the area. Uses up the press.
    int (*press)(const struct TsmCanvas*,float x,float y,float width,float height);
    // Draw a game style button. Return 1 when the player clicks it. Uses up the press.
    int (*button)(const struct TsmCanvas*,float x,float y,float width,float height,const wchar_t* label);
    // Show a game tooltip for this frame. Call it while hover returns 1.
    void (*tooltip)(const struct TsmCanvas*,const wchar_t* text);
} TsmCanvas;
// Valid only during draw. All dimensions are in screen pixels.
typedef struct TsmPlaceFrame {
    unsigned structSize;
    int place;
    float x,y,width,height,scale;
    void *manager,*font;
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    const TsmCanvas* canvas; // Since 1.16. Null if the drawing tools are unavailable.
} TsmPlaceFrame;
typedef struct TsmPlaceTab {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    int order;
    void (*draw)(const TsmPlaceFrame*,void*);
    void* userData;
} TsmPlaceTab;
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
    // Since 1.15. Test the mouse against a rectangle in drawing coordinates. Includes
    // scroll, visible area and window input state. Does not consume the press.
    // Null if the pointer binding is unavailable.
    int (*inClickArea)(const struct TsmBuildingFrame*,float x,float y,float width,float height);
    const TsmCanvas* canvas; // Since 1.16. Null if the drawing tools are unavailable.
    float mapY; // Since 1.18. Height of the building origin.
} TsmBuildingFrame;
typedef struct TsmBuildingAction {
    unsigned structSize;
    const char* id; // Unique ASCII key. Supply editor/maintab_<id>.png.
    const wchar_t* tooltip;
    int order;
    int (*visible)(const TsmBuildingFrame*,void*); // Optional. Completed buildings only.
    void (*click)(const TsmBuildingFrame*,void*);
    void* userData;
} TsmBuildingAction;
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
typedef struct TsmSpeedButton {
    unsigned structSize;
    const char* id;
    unsigned multiplier; // 1..99, displayed as Nx
    void (*onClick)(void*);
    int (*isActive)(void*); // Optional
    void* userData;
    const char* icon; // Optional PNG path relative to media_soviet.
} TsmSpeedButton;
// Since 1.17. Draw on the map. Below: the game interface covers the marks. Above: the marks cover it.
enum VueMapPhase { VUE_MAP_BELOW_UI, VUE_MAP_ABOVE_UI };
typedef struct TsmMapLine {
    float x1,y1,z1,x2,y2,z2; // Map positions. y is the height.
    float thickness;         // Screen pixels.
    unsigned color;          // 0xAARRGGBB
} TsmMapLine;
typedef struct TsmMapFrame {
    unsigned structSize;
    int phase;
    float width,height,scale; // Screen size in pixels and UI scale.
    void *manager,*font;
    // Text of a layer below the interface can appear above the interface.
    void (*print)(void*,void*,float,float,unsigned,const wchar_t*,...);
    const TsmCanvas* canvas;  // Screen coordinates. Never null.
    // Return 0 if the position is behind the camera. The result can be outside the screen.
    int (*toScreen)(const struct TsmMapFrame*,float x,float y,float z,float* screenX,float* screenY);
    // Draw many lines in one call. Cuts lines at the camera and at the screen edges.
    void (*lines)(const struct TsmMapFrame*,const TsmMapLine*,unsigned count);
} TsmMapFrame;
typedef struct TsmMapLayer {
    unsigned structSize;
    const char* id;
    int phase; // VueMapPhase
    int order; // Lower orders draw first. IDs break ties.
    int (*visible)(void*); // Optional. Null shows the layer in all frames.
    void (*draw)(const TsmMapFrame*,void*);
    void* userData;
} TsmMapLayer;
// Since 1.18. Windows that a mod draws with Direct3D 11, for example with its own ImGui copy.
// The extender owns the window order and the input. All callbacks run in the display call.
typedef struct TsmRect { float left,top,right,bottom; } TsmRect; // Back buffer pixels.
typedef struct TsmWindowFrame {
    unsigned structSize;
    void* device;     // ID3D11Device. Create resources again if it changes.
    void* context;    // Immediate ID3D11DeviceContext. The extender restores targets and viewports.
    void* target;     // ID3D11RenderTargetView of the back buffer. It is bound before draw.
    void* nativeWindow; // HWND
    float width,height,scale; // Back buffer pixels and UI scale.
    int front;        // 1 for the front window.
} TsmWindowFrame;
enum VueInputType {
    VUE_INPUT_MOVE,   // x, y
    VUE_INPUT_LEAVE,  // The pointer is not over this window.
    VUE_INPUT_DOWN,   // button, x, y
    VUE_INPUT_UP,     // button, x, y. Also after a release outside the window.
    VUE_INPUT_WHEEL,  // wheel in notches
    VUE_INPUT_KEY_DOWN, VUE_INPUT_KEY_UP, // code is a Windows virtual key.
    VUE_INPUT_CHAR,   // code is a UTF-16 unit.
    VUE_INPUT_CANCEL  // Focus loss or close. Release all buttons and keys.
};
typedef struct TsmWindowInput {
    unsigned structSize;
    int type;   // VueInputType
    float x,y;
    int button; // 0 left, 1 right, 2 middle
    float wheel;
    unsigned code;
} TsmWindowInput;
typedef struct TsmWindow {
    unsigned structSize;
    const char* id;
    void (*draw)(const TsmWindowFrame*,void*);
    void (*input)(const TsmWindowInput*,void*);
    void (*close)(void*); // Escape. The extender closes the window first.
    void* userData;
} TsmWindow;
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
    // Since 1.8. Economy, vehicles, replacement and overlays. Lines since 1.10.1.
    int (*registerPlaceTab)(int place,const TsmPlaceTab*);
    // Since 1.10. Title screen only. Check structSize first.
    int (*registerMainMenuAction)(const TsmMainMenuAction*);
    // Since 1.11. Register one or two buttons together. All or none.
    int (*registerSpeedButtons)(const TsmSpeedButton*,unsigned count);
    // Since 1.12. One read-only panel with the satiety icon. Return up to
    // four characters. The argument is the native percentage (0..100).
    int (*registerSatietyPanel)(const wchar_t* (*value)(double,void*),void* data);
    // Since 1.13. Register before the game loads UI textures.
    int (*registerBuildingAction)(const TsmBuildingAction*);
    unsigned speedButtonSize; // Check the array stride before registration.
    // Since 1.16. PNG path relative to media_soviet. Call it during startup.
    // Return a handle for TsmCanvas::image, or 0.
    int (*registerTexture)(const char* path);
    // Since 1.17. Call it during startup.
    int (*registerMapLayer)(const TsmMapLayer*);
    // Since 1.18. Register during startup. The other functions can run at any time on any thread.
    int (*registerWindow)(const TsmWindow*);
    void (*setWindowOpen)(const char* id,int open); // Opening also brings the window to the front.
    // Up to eight areas, for example a window and its open list. Replaces the previous areas.
    void (*setWindowAreas)(const char* id,const TsmRect* areas,unsigned count);
    // Send keys and text to this window while it is in front. Hides them from the game.
    void (*setWindowKeyboard)(const char* id,int wanted);
    int (*isWindowOpen)(const char* id); // 0 also after a fault or for an unknown ID.
} TsmVanillaUIExtenderApi;
