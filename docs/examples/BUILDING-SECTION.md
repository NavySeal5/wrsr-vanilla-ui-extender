# Show map coordinates in a building window

Add a collapsible **Site coordinates** section after the first **Storage**
block of a completed building. If the building has no such block, the
section goes at the bottom of the window. No icon is necessary.

Keep the [plugin code](FIRST-PLUGIN.md#plugin-code) in `Survey.cpp`.
Replace the [main menu action](FIRST-PLUGIN.md#main-menu-action) with this block.

```cpp
#include <cwchar>

static float drawCoordinates(const TsmBuildingFrame* f, void*) {
    if (!VUE_HAS(f, TsmBuildingFrame, print)) return 0;
    const float x = f->x + 12 * f->scale;
    const float row = 25 * f->scale;
    wchar_t text[64]{};

    swprintf_s(text, L"Map X   %.1f", double(f->mapX));
    f->print(f->manager, f->font, x, f->y, 0xff222222u, L"%ls", text);
    swprintf_s(text, L"Map Z   %.1f", double(f->mapZ));
    f->print(f->manager, f->font, x, f->y + row, 0xff222222u, L"%ls", text);
    return 2 * row;
}

static bool addControls(const Ui* api) {
    TsmBuildingSection section{sizeof(section), "survey_coordinates",
        L"Site coordinates", 10, nullptr, drawCoordinates, nullptr};
    return VUE_HAS(api, Ui, registerBuildingSectionAt)
        && api->registerBuildingSectionAt(&section, VUE_AFTER, "storage",
                                          VUE_FALLBACK_BOTTOM);
}
```

## Place the section

The extender uses `"storage"` as an anchor. An anchor identifies the section
that determines the position of your section. Use its ID in all game languages.

| To change the position | Arguments after `&section` |
| --- | --- |
| Show the section only if Storage is available | `VUE_AFTER, "storage", VUE_SKIP` |
| Put it above Workers, or at the bottom if Workers is absent | `VUE_BEFORE, "workers", VUE_FALLBACK_BOTTOM` |
| Put it before the first supported section | `VUE_TOP, nullptr, VUE_SKIP` |

Use one placement per ID. See the [anchor list](../api/README.md#building-section-placement)
for other positions. The first `nullptr` in `TsmBuildingSection` allows all
completed buildings. To select a building type, supply a [visibility callback](../api/README.md#native-building-sections)
there.

## Draw the body

The extender draws the heading and handles expansion. It calls
`drawCoordinates` only when the section is open. The frame gives two
sets of coordinates.

- `mapX` and `mapZ` give the position of the building on the map.
- `x` and `y` give the start of the body in the window. Use these values
  only during the callback.

Return the height of the body in scaled pixels. Two rows of 25 units need
`50 * f->scale` pixels. The extender adds the heading height separately.
An incorrect body height can hide the next section or leave a gap.

## Check the result

[Build and install Survey.dll](FIRST-PLUGIN.md#build-and-install). In a disposable
republic, open a completed warehouse. Expand **Site coordinates**. Check
for two rows below the first storage block. Scroll down and collapse the
section. Check that the next heading moves up. Open a building without
Storage and check for the section at the bottom.

To use these coordinates outside the window, [copy them to a map marker](MAP-LAYER.md).
