# Add a load calculator to Economy and trade

Add a **Load plan** tab. Click **Add 10 t** to plan one truckload at a time.
A bar shows progress toward a target of 100 t. The calculator does not
read or change the cargo in the republic.

Keep the [plugin code](FIRST-PLUGIN.md#plugin-code) in `Survey.cpp`.
Replace the [main menu action](FIRST-PLUGIN.md#main-menu-action) with this block.

```cpp
#include <cwchar>

static void clearPlan(void* data) {
    *static_cast<unsigned*>(data) = 0;
}

static void drawPlan(const TsmPlaceFrame* f, void* data) {
    if (!VUE_HAS(f, TsmPlaceFrame, print)) return;
    const float s = f->scale;
    const float x = f->x + 12 * s;
    const float y = f->y + 8 * s;
    const auto* c = VUE_HAS(f, TsmPlaceFrame, canvas) ? f->canvas : nullptr;
    if (!VUE_HAS(c, TsmCanvas, button)) {
        f->print(f->manager, f->font, x, y, 0xff222222u, L"%ls", L"Buttons unavailable");
        return;
    }

    auto& tonnes = *static_cast<unsigned*>(data);
    if (tonnes < 100 && c->button(c, x, y, 120 * s, 32 * s, L"Add 10 t"))
        tonnes += 10;
    if (c->button(c, x + 132 * s, y, 120 * s, 32 * s, L"Clear"))
        clearPlan(data);

    wchar_t text[48]{};
    swprintf_s(text, L"Load plan   %u / 100 t", tonnes);
    f->print(f->manager, f->font, x, y + 40 * s, 0xff222222u, L"%ls", text);
    if (VUE_HAS(c, TsmCanvas, fillRect)) {
        c->fillRect(c, x, y + 68 * s, 200 * s, 12 * s, 0xffccccccu);
        if (tonnes) c->fillRect(c, x, y + 68 * s, 2 * tonnes * s, 12 * s, 0xff17655fu);
    }
}

static bool addControls(const Ui* api) {
    static unsigned tonnes = 0;
    TsmPlaceTab tab{sizeof(tab), "survey_loads", L"Load plan", 10, drawPlan, &tonnes};
    return VUE_HAS(api, Ui, useIcon) && VUE_HAS(api, Ui, registerPlaceTab)
        && VUE_HAS(api, Ui, registerRepublicReset)
        && api->useIcon(tab.id, "editor/maintab_list.png")
        && api->registerRepublicReset("survey_clear_loads", clearPlan, &tonnes)
        && api->registerPlaceTab(VUE_ECONOMY, &tab);
}
```

## How the tab works

- `registerPlaceTab` keeps the row of icons. The extender calls `drawPlan`
  each frame while the tab is active. Use `registerPlaceAction` for a
  single click that leaves the current tab open.
- `f->x` and `f->y` are already in pixels. Multiply only your offsets and
  sizes by `scale`. Keep the controls inside `f->width` and `f->height`.
  Use the frame and canvas only during this call.
- `button` draws the control and consumes the click. A second call to
  `press` for that click is unnecessary.
- The two callbacks share `tonnes` through `userData`. The variable is
  `static` so it stays valid after registration. The reset callback clears
  it on a construction menu rebuild or a return to the main menu.

## Use your own icon

The example uses a game icon. To try your own icon, put a 96 × 96 PNG
with a transparent background in your local Workshop item.

```text
media_soviet/workshop_wip/<item>/media_soviet/editor/maintab_survey_loads.png
```

Change the path in `useIcon` to `"editor/maintab_survey_loads.png"`.
Keep the DLL in `tesmioloader/plugins/` for local tests. Keep the PNG in
your item. See [icon search order](../api/README.md#icons-for-mods) if a
subscription supplies an older copy.

## Check the result

[Build and install Survey.dll](FIRST-PLUGIN.md#build-and-install). Load a
disposable republic and open **Economy and trade**. Select **Load plan**.
Click **Add 10 t** five times. Check for **50 / 100 t** and a half-full bar.
Switch to a game tab and back. The total must stay at 50 t. At 100 t,
**Add 10 t** disappears. Click **Clear** to start again.

See [panel locations](../api/README.md#extra-buttons) and
[canvas controls](../api/DRAWING.md) for other options.
