# Mark a building on the map

Add **Mark on map** to the action row of completed buildings. Click it to
draw a yellow cross at the building's origin. The cross stays on the map
when you close the window. A click at another building moves the cross.

This example uses `registerRepublicReset` from extender 1.26.1 or later.
Keep the [plugin code](FIRST-PLUGIN.md#plugin-code) in `Survey.cpp`.
Replace the [main menu action](FIRST-PLUGIN.md#main-menu-action) with this block.

```cpp
struct Marker {
    bool active;
    float x, y, z;
};
static Marker marker{};

static void clearMarker(void*) {
    marker = {};
}

static void markBuilding(const TsmBuildingFrame* f, void*) {
    if (f->structSize < offsetof(TsmBuildingFrame, mapY) + sizeof(f->mapY))
        return;
    marker = {true, f->mapX, f->mapY, f->mapZ};
}

static int hasMarker(void*) {
    return marker.active;
}

static void drawMarker(const TsmMapFrame* f, void*) {
    if (!VUE_HAS(f, TsmMapFrame, lines)) return;
    const auto& m = marker;
    constexpr float r = 30;
    constexpr unsigned yellow = 0xffffcc00u;
    const TsmMapLine cross[] = {
        {m.x - r, m.y, m.z, m.x + r, m.y, m.z, 3, yellow},
        {m.x, m.y, m.z - r, m.x, m.y, m.z + r, 3, yellow}
    };
    f->lines(f, cross, 2);
}

static bool addControls(const Ui* api) {
    TsmMapLayer layer{sizeof(layer), "survey_cross", VUE_MAP_BELOW_UI,
                      10, hasMarker, drawMarker, nullptr};
    TsmBuildingAction button{sizeof(button), "survey_mark", L"Mark on map",
                             10, nullptr, markBuilding, nullptr};
    return VUE_HAS(api, Ui, registerRepublicReset) && VUE_HAS(api, Ui, registerMapLayer)
        && VUE_HAS(api, Ui, useIcon) && VUE_HAS(api, Ui, registerBuildingAction)
        && api->useIcon(button.id, "editor/maintab_highlight.png")
        && api->registerRepublicReset("survey_clear_marker", clearMarker, nullptr)
        && api->registerMapLayer(&layer)
        && api->registerBuildingAction(&button);
}
```

## Keep the marker in the correct republic

1. Register the reset callback before the layer. It clears the marker when
   the game rebuilds the construction menu or returns to the main menu.
   A rebuild can occur in the same republic.
2. Register the button last. The player gets the button only if the
   plugin can draw and clear the marker.
3. Copy the three numbers when the player clicks. The building frame and
   its pointers are valid only during the callback. `mapY` is the height.
   Check that the frame contains `mapY` before you read it. Zero is a valid height.

## Draw the marker

`hasMarker` keeps the layer off until the first click. The two lines use
map coordinates. Each line is 60 m long and 3 screen pixels wide.
`lines` projects both lines in one call and cuts them at the screen edges.
`VUE_MAP_BELOW_UI` keeps the cross behind the game controls.

For a text label, use `toScreen` to convert the marker position to pixels.
Skip the label if the function returns zero or the point is outside the
screen. See [map layers](../api/DRAWING.md) and the
[demo source](../../demo/demo.cpp) for text and layer order.

## Check the result

[Build and install Survey.dll](FIRST-PLUGIN.md#build-and-install). Load a
disposable republic. Open a completed building with an action row.
Look under **…** if the button is outside the first row.

1. Click **Mark on map**. Close the window. Rotate the camera and zoom in.
   Check that the cross stays at the same map position.
2. Mark another building. Check that only the second cross remains.
3. Load another republic directly. Check that the cross disappears.
   Repeat the check with a return to the main menu before the next load.
