# Drawing and map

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
with forward slashes and less than 128 bytes. Put your own file in
`<item>/media_soviet` in the `workshop_wip` folder of your mod, or give the path of a game
icon. See [Icons for mods](README.md#icons-for-mods). The result is a handle for `image`, or 0.
The limit is 256 textures for all plugins (64 before 1.22). The same path gives the same handle.

A plugin that loads its images itself through the game can also use this function. After the
registration, `Load2DFromFile` with the same path loads the file that the extender found.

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
- After an image or button draw fails, the extender restores the white texture for lines.
  If the restore fails, the extender stops the pass.

The extender patches the call at `0x4A8FC7` when the first layer registers. It chains to the
current target if that target is the game function, a loaded module or a relay to one of these.
