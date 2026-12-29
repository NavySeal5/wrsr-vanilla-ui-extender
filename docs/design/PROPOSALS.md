# Proposals for shared UI services

Status on 2026-12-24: proposals 1 and 2 are in version 1.19.0. They were not tested in the game.
The code samples show the draft API. See [Drawing and map](../api/DRAWING.md)
and `vanilla_ui_extender_api.h` for the final API.

These proposals come from a review of the source code of the other mods in `D:\dev`.
The review was static. The mods were not tested together in the game.
See the [implementation plan](IMPLEMENTATION-PLAN.md) for the work order.

| Proposal | Purpose | Mods that can use it | Risk |
| --- | --- | --- | --- |
| [1. Drawing tools](#proposal-1-drawing-tools) | Draw controls in sections and tabs | Heat Rework, Modular Framework | Low |
| [2. Map layer](#proposal-2-map-layer) | Draw marks on the map | Heat Rework, Custom Fields, Earthworks | Medium |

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

## Not included

- **Menu buttons:** Vehicle Production Manager and Earthworks can use `registerSidebarAction` now.
  This is separate work in those repositories.
- **Game tooltips:** only Extended Tooltips extends the building and vehicle tooltips.
- **Settings screen for new maps:** only Advanced Map Generator uses it.
- **Shared windows and game style panels:** removed by decision of the user on 2026-12-24.
  An entry point button is sufficient. Each mod opens its own UI.
