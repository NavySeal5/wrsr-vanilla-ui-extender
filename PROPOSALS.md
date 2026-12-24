# Proposals for shared UI services

Status on 2026-12-24: proposals 1, 2 and 3 are in version 1.18.0. They were not tested in the game.
Proposal 4 is a draft. The code samples show the draft API. See [Drawing, map and windows](DRAWING.md)
and `vanilla_ui_extender_api.h` for the final API.

These proposals come from a review of the source code of the other mods in `D:\dev`.
The review was static. The mods were not tested together in the game.
See the [implementation plan](IMPLEMENTATION-PLAN.md) for the work order.

| Proposal | Purpose | Mods that can use it | Risk |
| --- | --- | --- | --- |
| [1. Drawing tools](#proposal-1-drawing-tools) | Draw controls in sections and tabs | Heat Rework, Modular Framework | Low |
| [2. Map layer](#proposal-2-map-layer) | Draw marks on the map | Heat Rework, Custom Fields, Earthworks | Medium |
| [3. Window layer](#proposal-3-window-layer) | Let mod windows share the display and the input | Six mods | High |
| [4. Game style panels](#proposal-4-game-style-panels) | Let mods open their own panels in the game style | New mods, then simple windows in current mods | Medium to high |

## Rules for all proposals

- Keep the service name and version 1. Add new functions at the end of the service table.
- Add new frame fields at the end of each frame.
- Do not add fields to the existing registration structures. The extender rejects a
  structure that is smaller than its own version. An added field would thus reject
  plugins that were built with an older header.
- Keep the API in plain C. Do not put ImGui or C++ types in the header.
- Check each native binding before use. If a check fails, disable only that function
  and write the reason to the log.
- Chain to the current target of a shared call. Do not call the original address directly.
- Stop a callback that fails. Keep the other mods active.

## Proposal 1: Drawing tools

### Problem

The extender gives a mod a frame to draw in. The frame has few functions:

| Function | Building section | Tab |
| --- | --- | --- |
| Write text | Yes | Yes |
| Test the mouse against an area | Yes, since 1.15 | No |
| Use up a mouse press | No | No |
| Draw a rectangle, line or image | No | No |
| Load an image | No | No |
| Show a tooltip | No | No |

Two mods add the missing functions with their own game bindings:

| Mod | Files | Content |
| --- | --- | --- |
| Modular Framework | `src/native_canvas.hpp` | Rectangles, textures, mouse test, buttons |
| Heat Rework | `src/plugin/panel2d.cpp` | Lines and images |
| Heat Rework | `src/plugin/overlay_control.cpp` | Mouse, presses, texture load, text |
| Heat Rework | `src/plugin/native_buildings.cpp` | Presses and centred text |

The extender already does most of this work for its own building action buttons in
`building_actions.inl`.

### Proposal

Add one canvas structure. Add a pointer to it at the end of `TsmBuildingFrame` and
`TsmPlaceFrame`. The map frame in proposal 2 uses the same structure.

```cpp
typedef struct TsmCanvas {
    unsigned structSize;
    float scale;
    void (*fillRect)(const struct TsmCanvas*, float x, float y, float width, float height, unsigned argb);
    void (*line)(const struct TsmCanvas*, float x1, float y1, float x2, float y2, float thickness, unsigned argb);
    void (*image)(const struct TsmCanvas*, int texture, float x, float y, float width, float height, unsigned argb);
    int (*hover)(const struct TsmCanvas*, float x, float y, float width, float height);
    int (*press)(const struct TsmCanvas*, float x, float y, float width, float height);
    int (*button)(const struct TsmCanvas*, float x, float y, float width, float height, const wchar_t* label);
    void (*tooltip)(const struct TsmCanvas*, const wchar_t* text);
} TsmCanvas;

// At the end of the service table. Returns 0 if the texture is not available.
int (*registerTexture)(const char* path); // PNG path relative to media_soviet
```

- `hover` includes scroll, the visible area and the window input state.
- `press` returns 1 for a new press in the area. It uses up the press.
- `button` draws the game style and returns 1 when the player clicks it.
- Each function restores the texture, colour, size and position of the game panel.

### Benefits

- The bindings for this work are in one place.
- Buttons look and respond the same in all mods.
- One press cannot operate two controls in the same panel.
- A new mod can add a section with controls and no game hooks.

### Limits

- Special content stays in the mod, for example the Modular Framework grid.
- Heat Rework draws its map lines with `panel2d.cpp`. That use must stay until proposal 2 is complete.
- Text input, lists and scroll areas are not included.

## Proposal 2: Map layer

### Problem

Three mods draw on the map near the draw function of the game interface (`0x3367F0`):

| Mod | Hook | Draws |
| --- | --- | --- |
| Heat Rework | Call at `0x4A8FC7` | Pipe and network lines, before the interface |
| Custom Fields | Call at `0x4A8FC7` | Field shape while the player draws a field, after the interface |
| Earthworks | Start of `0x3367F0` | Site wireframe, below the interface |

Heat Rework and Custom Fields can chain. No fault is known. There are weak points:

- Each mod has its own rules for the patches that it accepts. If a check fails,
  the map drawing of that mod does not start.
- The load order can control which mod draws on top.
- Heat Rework, Custom Fields, Earthworks and Water each have code that converts map
  positions to screen positions.

### Proposal

The extender patches the call one time. It runs the registered layers in a fixed order.

```cpp
enum VueMapPhase { VUE_MAP_BELOW_UI, VUE_MAP_ABOVE_UI };

typedef struct TsmMapFrame {
    unsigned structSize;
    float width, height, scale;
    const TsmCanvas* canvas;
    int (*toScreen)(const struct TsmMapFrame*, float x, float y, float z, float* screenX, float* screenY);
    void (*lines)(const struct TsmMapFrame*, const TsmMapLine* lines, unsigned count);
} TsmMapFrame;

typedef struct TsmMapLayer {
    unsigned structSize;
    const char* id;
    int phase, order;
    int (*visible)(void*);
    void (*draw)(const TsmMapFrame*, void*);
    void* userData;
} TsmMapLayer;

int (*registerMapLayer)(const TsmMapLayer*);
```

- Two phases are necessary, because Custom Fields draws after the interface.
- Lower orders draw first. IDs break ties.
- `lines` accepts many lines in one call. It cuts a line when one end is behind the camera.
  Heat Rework (`overlay_view.cpp`) and Custom Fields (`ProjectSegment`) already do this.
- `toScreen` returns 0 for a position behind the camera.

### Benefits

- After a game update, there is one patch to check.
- The draw order does not depend on the load order.
- A fault in one layer does not stop the others.

### Limits

- Each mod still selects what to draw and handles its own map tools.
- Other mods can patch the same call. The Custom Fields code names MoveNode.
  The extender must chain to them.
- Water and Modular Framework draw their map marks with ImGui. They stay as they are.
- This code runs on each frame. Measure its cost.

## Proposal 3: Window layer

### Problem

Six mods show their own ImGui windows:

| Mod | Display | Input |
| --- | --- | --- |
| Heat Rework, Modular Framework, Water | Hooks the engine `Display` function | Hooks the game input refresh |
| Vehicle Production Manager | Hooks `Display` | Hooks the input refresh and the window procedure |
| Advanced Map Generator | Hooks `Display` | Subclasses the game window |
| Earthworks | Hooks `Present` | Hooks the game input functions and the window procedure |

No mod knows about the windows of the others. If two windows are open, these faults are possible:

- One press operates two windows that overlap.
- Escape closes two windows or the wrong window.
- The last window that the player clicked does not come to the front.

These faults come from the code review. They were not seen in the game.

### Proposal

The extender hooks the display and the input one time. It controls the window order.
Each mod keeps its own ImGui copy and draws its own window.

```cpp
typedef struct TsmWindow {
    unsigned structSize;
    const char* id;
    void (*draw)(const TsmWindowFrame*, void*);  // Device, context, target, size and scale
    void (*input)(const TsmWindowInput*, void*); // Pointer, buttons, wheel, keys and text
    void (*close)(void*);                        // Escape
    void* userData;
} TsmWindow;

int (*registerWindow)(const TsmWindow*);
void (*setWindowOpen)(const char* id, int open);
void (*setWindowAreas)(const char* id, const TsmRect* areas, unsigned count);
```

- Draw the windows from back to front. A click brings a window to the front.
- Send a press to the front window below the mouse. Send it to the game if there is no window.
- Send the release to the window that received the press.
- Send Escape to the front window only.
- Accept more than one area per window, because an open list can extend past its window.
- Restore the render targets and viewports of the game after each window.

### Why ImGui stays in the mods

A shared ImGui copy would require the same ImGui version in all mods. One update could break
all of them. This design shares only simple data.

### Benefits

- Windows from different mods work together.
- Each converted mod has two or three fewer hooks.

### Limits

- A fault here can block the mouse for the full game. Supply a setting that disables the layer.
- The code reduction is moderate. The window contents, the styles and the ImGui setup stay in the mods.
- Advanced Map Generator supports an older game build than the extender. It must keep its own
  code for that build.
- Earthworks also edits sites on the map with the mouse. It is the most difficult mod to convert.

### Condition to start

First test two windows together in the game. If the faults do not occur, the ImGui part of this
proposal is not urgent. Proposal 4 still needs the window order and the input rules.

## Proposal 4: Game style panels

### Problem

A mod can add a section or a tab to an existing game panel. It cannot open its own panel with the
game style. Mods that need a separate window must use ImGui and copy the style.

### What the code already shows

| Item | Evidence |
| --- | --- |
| Panel backgrounds | The game imports stretchable panel functions, for example `DrawFrom9Patch`. Extended Tooltips uses them to draw a second panel in the tooltip style. |
| Panel art | Earthworks uses the game file `menu/strip.png` for its ImGui panel. |
| Text, images, mouse and buttons | Proposal 1 supplies them. |
| Expand control | The extender already calls the function of the game for building sections. |
| Real game windows | Modular Framework opens an existing reconstruction window through `0x7242F0`. |

Still unknown: the exact art, sizes and colours of the title bar, close button, scroll bar and lists,
and the texture state that each draw needs.

### Options

| Option | Description | Risk |
| --- | --- | --- |
| A | The extender owns the panel. It draws the panel with the draw functions, art and fonts of the game. | Medium to high |
| B | The extender adds a new type to the window system of the game. | Very high |

Use option A. Do not use option B. The game windows contain links to buildings and vehicles, and many
functions read them. A wrong field could cause a crash or have an effect on a save.

### Proposal

```cpp
typedef struct TsmPanel {
    unsigned structSize;
    const char* id;
    const wchar_t* title;
    float width, height;                          // Before UI scale
    float (*draw)(const TsmPanelFrame*, void*);   // Return the content height
    void (*closed)(void*);
    void* userData;
} TsmPanel;

int (*registerPanel)(const TsmPanel*);
void (*setPanelOpen)(const char* id, int open);
```

- The extender draws the background, title and close button. It handles drag, scroll and Escape.
- The mod draws the contents with the canvas from proposal 1.
- Version 1 has text, images, buttons, check boxes, expandable sections and scroll.
- Text fields, lists and tables can follow later.
- Mods can still use ImGui. Use it for complex windows, for example the production manager.

### Dependencies

- Proposal 1 supplies the canvas.
- Proposal 2 supplies the position in the frame after the game interface.
- Proposal 3 supplies the window order and the input rules. The game handles its own clicks before
  the panel draws. Without these rules, a click on the panel can also operate a game window below it.

### Limits

- The game draws first, then these panels, then the ImGui windows. An ImGui window is thus always
  above a game style panel. The input order must agree with this.
- The panels are not game windows. The game does not save them or include them in its window order.
- A game update can move the art or the functions. If a check fails, `registerPanel` returns 0.
  The mod must then use a different window or disable the feature.

## Not included

- **Menu buttons:** Vehicle Production Manager and Earthworks can use `registerSidebarAction` now.
  This is separate work in those repositories.
- **Game tooltips:** only Extended Tooltips extends the building and vehicle tooltips.
- **Settings screen for new maps:** only Advanced Map Generator uses it.
