# Add two choices to the Roads menu

Add a button after the first original button in **Roads / vehicles** >
**Roads**. Point to the new button to see a road and a railway. Each choice
writes its name to the log. This example makes no changes to the map.

Keep the [plugin code](FIRST-PLUGIN.md#plugin-code) in `Survey.cpp`.
Replace the [main menu action](FIRST-PLUGIN.md#main-menu-action) with this block.

```cpp
static void road(void*) {
    host->log("Survey: road");
}

static void railway(void*) {
    host->log("Survey: railway");
}

static bool addControls(const Ui* api) {
    TsmVanillaUIExtenderItem tool{sizeof(tool), "survey_routes", "roads",
        nullptr, nullptr, "editor/maintab_infrastructure.png", 0, 10, road, nullptr};
    if (!VUE_HAS(api, Ui, registerNative)
        || !api->registerNative(&tool, 0x105d3, 1))
        return false;

    const TsmVanillaUIExtenderChoice choices[] = {
        {"survey_road", "editor/bottomtab_roads.png", road, nullptr},
        {"survey_rail", "editor/bottomtab_railways.png", railway, nullptr}
    };
    if (!VUE_HAS(api, Ui, registerChoices)
        || !api->registerChoices(tool.id, choices, 2)) {
        host->log("Survey: choices unavailable. The button selects road.");
        return true;
    }

    if (!VUE_HAS(api, Ui, rememberChoice) || !api->rememberChoice(tool.id))
        host->log("Survey: the group keeps its original icon.");
    return true;
}
```

## Why the order matters

1. Register the parent button first. `roads` selects the category.
   `0x105d3` selects the **Roads** section. Position `1` counts only original
   buttons. The game supplies the section title.
2. Add choices only if the extender accepted your button. A different mod
   can already own the ID. Give each choice its own ID.
3. If `registerChoices` fails, the parent still calls `road`. The example
   returns `true` because that action is available.
4. Call `rememberChoice` only after the group exists. The parent then shows
   the last choice. If this call fails, both choices still work.

The extender calls the action after the game draws the menu in the same
frame. A menu rebuild cancels a pending click. Keep long operations out of
the callback.

## Check the result

[Build and install Survey.dll](FIRST-PLUGIN.md#build-and-install). Load a
disposable republic. Open **Roads** and select the railway choice. Check
for `Survey: railway` in `tesmioloader/tesmioloader.log`. Check that the parent
shows the railway icon. Select the road choice and check for `Survey: road`.
Reload the republic. The button must appear once with its original icon.

To move the group, change the [category key and section ID](../api/CATEGORIES.md)
together. To add your own heading, use `registerItem` with a section ID and
title. See [construction menu levels](../api/README.md#three-construction-menu-levels)
for the group layout and limits.
