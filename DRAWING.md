# Drawing, map and windows

These functions are for plugin authors. Use the version 1 service as before.
Check `structSize` up to the last field that you need, then check the pointer for null.
Do not compare `structSize` with `sizeof`. A later header can make the structure larger,
and your plugin would then reject an older extender.

```cpp
#define VUE_HAS(p, Type, field) \
    ((p)->structSize >= offsetof(Type, field) + sizeof((p)->field) && (p)->field)
```

The local tests use a simulated game. The functions were not tested in the game yet.

## Drawing tools (1.16)

The frames of building sections, building actions and tabs have a `canvas` pointer.
It is null if the extender cannot use the drawing functions of the game.

```cpp
float drawReport(const TsmBuildingFrame* f, void*) {
    if (!VUE_HAS(f, TsmBuildingFrame, canvas)) return 0;
    const TsmCanvas* c = f->canvas;
    const float x = f->x + 12 * f->scale, width = 120 * f->scale, height = 32 * f->scale;
    if (c->button(c, x, f->y, width, height, L"Install")) queueInstall();
    if (c->hover(c, x, f->y, width, height)) c->tooltip(c, L"Install the module");
    return 40 * f->scale;
}
```

- Use the canvas only during the callback. Do not copy it.
- Positions are the top left corner, in the coordinates of the frame. Multiply your sizes by `scale`.
- Colours are `0xAARRGGBB`.
- `hover` includes scroll and the visible area in building sections. In tabs it uses the mouse position.
- `press` and `button` use up the press. A second control does not get the same press.
- Use the `print` function of the frame for text.

Call `registerTexture` in `TsmPluginStart`. Supply a PNG path relative to `media_soviet`,
with forward slashes and less than 512 bytes. The result is a handle for `image`, or 0.
The limit is 64 textures for all plugins. The same path gives the same handle.

## Map layers (1.17)

Call `registerMapLayer` in `TsmPluginStart`. The limit is 32 layers.

```cpp
void drawRoute(const TsmMapFrame* f, void*) {
    const TsmMapLine line{x1, y1, z1, x2, y2, z2, 3 * f->scale, 0xffff4020};
    f->lines(f, &line, 1);
}

TsmMapLayer layer{sizeof(layer), "example.route", VUE_MAP_BELOW_UI, 100, nullptr, drawRoute, nullptr};
if (VUE_HAS(api, TsmVanillaUIExtenderApi, registerMapLayer)) api->registerMapLayer(&layer);
```

- `VUE_MAP_BELOW_UI` draws before the game interface. `VUE_MAP_ABOVE_UI` draws after it.
- In each phase, lower orders draw first. IDs break ties.
- Map positions use `y` for the height. `TsmBuildingFrame` has `mapX`, `mapY` and `mapZ`
  for its building. The extender does not supply the terrain height at other positions.
- Put many lines in one `lines` call.
- `toScreen` returns 0 for a position behind the camera.
- The canvas uses screen coordinates. Its input functions return 0 and its tooltip does nothing.
- Text from a layer below the interface can appear above the interface.
- If a layer fails, the extender disables only that layer. If the drawing pass fails, it stops all layers.

The extender patches the call at `0x4A8FC7` when the first layer registers. It chains to the
current target if that target is the game function, a loaded module or a relay to one of these.

## Windows (1.18)

Use this for windows that your plugin draws with Direct3D 11, for example with ImGui.
Link your own ImGui copy. The extender supplies the device, the window order and the input.

1. Call `registerWindow` in `TsmPluginStart`. The limit is 32 windows.
2. Call `setWindowOpen(id, 1)` to open the window. It moves to the front.
3. Call `setWindowAreas` in `draw` when the position or the size changes. A window without an
   area gets no mouse input. Use a second area for an open list.
4. Call `setWindowKeyboard(id, 1)` while a text field has the focus, and 0 after that.

All callbacks of `TsmWindow` run in the display call of the game. The extender sends the input
events first and then calls `draw`, from the back window to the front window.

| Event | ImGui call |
| --- | --- |
| `VUE_INPUT_MOVE` | `AddMousePosEvent(x, y)` |
| `VUE_INPUT_LEAVE` | `AddMousePosEvent(-FLT_MAX, -FLT_MAX)` |
| `VUE_INPUT_DOWN`, `VUE_INPUT_UP` | `AddMouseButtonEvent(button, down)` |
| `VUE_INPUT_WHEEL` | `AddMouseWheelEvent(0, wheel)` |
| `VUE_INPUT_KEY_DOWN`, `VUE_INPUT_KEY_UP` | `AddKeyEvent` after conversion of the virtual key |
| `VUE_INPUT_CHAR` | `AddInputCharacterUTF16(code)` |
| `VUE_INPUT_CANCEL` | Release all buttons and keys |

- A press goes to the front window below the mouse. The release goes to the same window.
- Escape closes the front window. Then the extender calls `close`.
- `isWindowOpen` tells you if a window is open. Use it for a button that opens and closes the window.
- The extender attaches the display hook when the first window opens. If that fails, the log gives
  the reason and `isWindowOpen` returns 0.
- Key events have no modifier state. Use `GetKeyState` for Shift, Ctrl and Alt.
- The extender restores the render targets, the viewports and the scissor rectangles.
  Your plugin must restore all other Direct3D state. The ImGui backend does this.
- Create your Direct3D resources again if `device` changes. Do not keep `target`.
- If a window covers the game cursor, the extender draws the cursor again above all windows.
  Do not draw your own cursor. In ImGui, keep `io.MouseDrawCursor` at false.
- If a callback fails, the extender closes and disables that window.
- These rules apply only to windows that use the extender. A plugin with its own window hooks
  does not take part in the window order.

Copy `VanillaUIExtender.ini` to the folder of the DLL if you want to change the setting.
`[WindowLayer] Enabled=0` disables this function. `registerWindow` then returns 0.
