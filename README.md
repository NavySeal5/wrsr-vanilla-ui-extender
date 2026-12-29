# Vanilla UI Extender 1.26.5

Vanilla UI Extender lets mods add [buttons](#extra-buttons), [sidebar actions](SIDEBAR.md),
construction menus, building sections and [map layers](DRAWING.md). The visible controls
depend on the installed mods. The demo is optional.

Use the 64-bit game 1.2.0.9, Steam build 26953348. The extender checks the game
and engine files. A game update can disable controls. The development installation
uses TesmioLoader 0.4.6 with API 4. Its log shows that it loads other plugins
from the Workshop. This build still needs a separate Workshop installation test.
See the [release notes](RELEASE-NOTES.md).

## Installation and updates

- **Workshop.** Use a loader that reads Workshop plugins. Subscribe to the extender
  and the mods that use it. Enable them in the launcher. Restart the game.
  You do not need to copy DLLs. Steam updates the subscribed files.
- **Manual.** Close the game. Copy `VanillaUIExtender.dll` into
  `tesmioloader/plugins`. Enable the plugin in the launcher and restart.
  Replace that DLL to update. See [Upgrade from BuildMenu](#upgrade-from-buildmenu).
- **Change installation method.** A manual DLL has priority. Move it out of
  `tesmioloader/plugins` before you use the Workshop copy. Check
  `plugin Vanilla UI Extender 1.26.5 from <path>` in `tesmioloader/tesmioloader.log`.
- **Removal.** Disable dependent mods first. Close the game. Unsubscribe or
  remove the manual DLL. Restart the game.

## Source and license

The extender, its API headers and the demo use the [GNU General Public License,
version 3 only](LICENSE) (`GPL-3.0-only`). Each local package contains
`LICENSE`, [installation instructions](INSTALL.txt) and `source.zip`.
The 1.26.5 archive includes the [API header](vanilla_ui_extender_api.h),
[legacy header](buildmenu_api.h), [demo source](demo.cpp) and regression tests.

Use Visual Studio 2022 with the x64 C++ tools and PowerShell. The reference SDK
is [TesmioLoader revision 7d6bb89](https://github.com/MaxLegend/TesmioLoader/tree/7d6bb8943ca5f6af817d8e7e6cf5be2c7faa818a/src).
The reference source archive includes its unmodified `sdk/tesmio_api.h`.
To rebuild from that archive, extract it and run these commands in its root folder.

```powershell
$sdk = (Resolve-Path .\sdk).Path
.\build.ps1 -Sdk $sdk
.\build_demo.ps1 -Sdk $sdk
```

In a repository checkout, use the SDK source directory for `-Sdk`. The default
is `../earthworks-mod/external/TesmioLoader/src`. Both build scripts run tests.
`./build/map_test.exe --timing` measures projection and clipping of 10,000 lines.
Use the [in-game checklist](IN-GAME-CHECKLIST.md) to measure frame time with drawing.

## Workshop folder

After both builds, close the game and run `./prepare_test.ps1`. It stages both
local items and installs the tested DLLs in `tesmioloader/plugins`. The loader
does not load DLLs from `workshop_wip`. The script leaves the launcher settings
unchanged. Run `./prepare_test.ps1 -Check` to verify both items and manual copies.

To stage only one item, use `./stage.ps1` for the extender (local ID 9100000040)
or `./stage.ps1 -Demo` for the demo (9100000042). Both scripts accept `-Game`.
The staging script also accepts `-Id` and `-Check`. It checks the SHA-256
manifest, keeps existing metadata and rejects unexpected files. It prepares
the whole item before it replaces the previous folder. No script uploads files.

## Icons for mods

A mod puts no file into the folders of the game. It has its PNG files in its own
Workshop item. The published item is a copy of the folder that you upload from
`media_soviet/workshop_wip`. Thus put each file here:

```
media_soviet/workshop_wip/<item>/
  workshopconfig.ini
  plugins/MyMod.dll
  media_soviet/editor/maintab_my_mod_report.png
```

Players get the file with the subscription. During development, keep the test copy
of the DLL in `tesmioloader/plugins` and the icon in `workshop_wip`.

Give each path relative to `media_soviet`, for example `editor/maintab_my_mod_report.png`
or `gui/my_mod.png`. Use forward slashes, `.png` and at most 127 bytes. Since 1.21 the
extender searches in this order:

1. The subscribed items: `steamapps/workshop/content/784150/<item>/media_soviet/<path>`,
   or `<item>/media_soviet/<path>` in the folder of `workshop_path` in `tesmioloader.ini`.
2. `<game>/media_soviet/workshop_wip/<item>/media_soviet/<path>`.
3. `<game>/media_soviet/<path>`. These are the icons of the game.

The items of each place are searched in numeric order. If two items have the same
path, the first one is used and the loader log has a warning. Thus use file names with
the name of your mod. A file in an item with the path of a game icon replaces that
icon where the extender loads it. An author who is also subscribed to the own item
gets the subscribed file.

### Use a game icon

A button can show an icon that the game already has. A mod needs no copy of the file.
For an item, a choice, a speed button or `registerTexture`, give the game path directly.
Sidebar, panel and building buttons and new categories take their file name from the ID.
For these, call `useIcon` before the registration of that ID:

```cpp
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, useIcon)
        + sizeof(api->useIcon) && api->useIcon) {
    // A missing file, full table, invalid request or late call returns 0.
    if (!api->useIcon("my_mod_report", "editor/maintab_lines.png"))
        host->log("My Mod: the icon is missing");
    api->registerSidebarAction(&action); // action.id is "my_mod_report"
}
```

`useIcon` also works with a PNG of your mod. It uses the same search order. A second
call before the registration replaces the file. A return value of 1 means that the
file exists. All mods share 256 icon IDs. A failed file lookup uses no new ID.

The extender changes one function of the engine, the texture file load, only when an
icon must come from a different file. If it cannot do that, the registration of such an
icon fails and the player gets a problem report. The log of a game session on
2026-12-24 shows that the icons came from `workshop_wip`.

On an interface reload, the extender clears the old button and canvas textures.
If a mod texture fails to load, the extender logs its path and continues with the
next texture. It tries the file again on the next reload.

## Upgrade from BuildMenu

Close the game. Move BuildMenu.dll and BuildMenuDemo.dll out of the plugins
folder before you install VanillaUIExtender.dll and the optional
VanillaUIExtenderDemo.dll. Enable the new names in the launcher. Stage
the demo icons as described in [the demo instructions](DEMO.md).
Keep only one provider active. The service identifier stays `Tesmio.BuildMenu`
at version 1 for existing plugins. Older source code can include the
compatibility header `buildmenu_api.h` alongside `vanilla_ui_extender_api.h`.

## Shared drawing and map services

Versions 1.16 and 1.17 add drawing tools and map layers for plugin authors.
See [Drawing and map](DRAWING.md). These functions were not tested in the game yet.

Version 1.26.1 adds `registerRepublicReset(id, reset, data)`. Check the table size and the
function pointer before use. Register during startup with a unique ID of 1 to 63 bytes.
The limit is 32 registrations. The function returns 1 for an accepted registration.
The extender calls `reset(data)` on each construction menu rebuild and once on return
to the main menu. Clear temporary map data in this callback. A direct load can reuse
the same world address. A menu rebuild can also reset data in the same republic.

The version 1 service keeps the old `registerSatietyPanel` entry. Since 1.26, the
function returns 0. The extender does not install the satiety panel.

The extender does not supply windows. It supplies the buttons that are the entry points.
Each mod opens and draws its own window from the callback of its button.
Version 1.19 removed the window functions of version 1.18. Version 1.18 was never published.

## Problem reports

Since 1.20, a mod that cannot start can tell the player. A usual cause is a game
function that a different mod changed. The extender writes the report to the loader
log and shows one dialog, **Mod problems**, after the main menu appears.
Call `reportProblem` from TsmPluginStart or later, on any thread. The extender
copies the strings. Thus the mod can return an error and be unloaded.

```cpp
void report(const wchar_t* reason,const void* site){
    auto api=static_cast<const TsmVanillaUIExtenderApi*>(
        host->consume(TSM_SERVICE_VANILLA_UI_EXTENDER,TSM_VANILLA_UI_EXTENDER_VERSION));
    if(api&&api->structSize>=offsetof(TsmVanillaUIExtenderApi,reportProblem)
            +sizeof(api->reportProblem)&&api->reportProblem){
        TsmProblem problem{sizeof(problem),L"My Mod",reason,site,nullptr};
        if(api->reportProblem(&problem))return;
    }
    // No extender, an old version or no main menu. Only the log has the information.
    host->log("My Mod: %ls",reason);
}

// In TsmPluginStart, when a hook cannot be installed.
report(L"The mod is off. Another mod uses a game function that it needs.",host->exeBase+hookRva);
```

| Field | Use |
| --- | --- |
| `mod` | Mod name for the player. Maximum 63 characters. |
| `reason` | Text for the player. Maximum 255 characters. |
| `site` | Optional. The changed game code. |
| `target` | Optional. A function of the other mod, if known. Used before `site`. |

The extender follows the jump at `site` or `target` to find the DLL.
It shows the DLL name as **Found at the game function**. A return value of 1
means that the player will see the report in the main menu. The loader log gets
each valid report. It shows characters outside basic ASCII as `?`.
The dialog shows each pair of mod and reason one time in a session, with a
maximum of 8 reports and a count of the others. The limit is 32 reports.
The extender also reports its own parts that cannot start.

Limits:

- The dialog shows only the mods that call this function.
- The DLL is the newest one at the function. It is not necessarily the cause.
- Without the extender, only the log has the information.
- This function was not checked in the game yet.

## Speed buttons

Custom Time 0.2.0 can add 5x and 10x to the right of the fast button.
Install both DLLs and restart the game. The weather and population panels move
to the right. At large UI scales, the extender reduces the space between indicators.
See [Top bar](TOP_BAR.md) for the API, layout limits and tests.
Set the optional `icon` field on `TsmSpeedButton` to provide a PNG path
relative to `media_soviet`; see [Icons for mods](#icons-for-mods) and [Top bar](TOP_BAR.md).

## Plugin authors

Include vanilla_ui_extender_api.h. In TsmPluginStart check that TsmHost covers consume.
Request TSM_SERVICE_VANILLA_UI_EXTENDER with TSM_VANILLA_UI_EXTENDER_VERSION. Check the returned
pointer, structSize and registerItem. Pass a TsmVanillaUIExtenderItem with its size.
A return value of 1 means accepted. Check the loader log for menu construction errors.

Choose a category from [the category list](CATEGORIES.md). Supply unique ASCII item and section IDs (63 bytes maximum),
a section title (127 UTF-16 units maximum) and an icon path (127 bytes maximum, see [Icons for mods](#icons-for-mods)).
Use the same section ID, title and sectionOrder to share a custom section.
Lower orders come first. IDs break ties. The service copies all strings.
From version 1.26.4, the extender runs construction button and choice callbacks
after the game draws the full menu in the same frame. If the game rebuilds
the menu or the player leaves the republic first, the extender cancels the click.
If the action fails, the extender restores the previous native tool in the same
menu. A new menu, another open group or a newer selection takes priority.
Keep the callback and context valid until exit. Queue work and return immediately.
Register only during startup. The limit is 64 custom buttons and 128 total items per category.

Test in a disposable republic. Check Water and Sewage, click each custom button,
then reload and check for duplicates. Test both plugin load orders. Other plugins
that patch the same native functions directly can prevent registration.

### Active construction button icons

Version 1.26 adds `setActiveIcon(id, path, isActive)`. Call it once after the extender
accepts a construction button and before the menu is built. Use a button without choices.
Give the path to a second PNG relative to `media_soviet`. Use the same dimensions as the first PNG.
Check that the API table includes `setActiveIcon` before you call it.

The function returns 1 on success. A rejected request leaves the original button available.
The extender calls `isActive(userData)` when it draws the button. Return a nonzero value
to show the second PNG. Read a flag in the callback. Do not block or change the menu.
The button keeps the same click action in both states. The game loads each texture on first use.
If the callback fails, the extender restores the normal icon, logs the button ID and
stops calling that callback. The click action stays available.

## Main menu

Use this code in TsmPluginStart after you get the service pointer.
Supply a callback of type `void openSettings(void*)`. Queue the work and return.

```cpp
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerMainMenuAction)
                             + sizeof(api->registerMainMenuAction)
        && api->registerMainMenuAction) {
    TsmMainMenuAction item{sizeof(item), "my_mod_settings", L"Mod settings",
                           VUE_MAIN_BEFORE_EXIT, 10, openSettings, nullptr};
    if (!api->registerMainMenuAction(&item))
        host->log("Cannot add Mod settings to the main menu");
}
```

The example puts Mod settings just above **Quit** on the title screen.
The game can add an optional first row. The **Quit** position follows this change.
The next layout omits failed actions and keeps the native row targets.

| Position | Result |
| --- | --- |
| `VUE_MAIN_TOP` or 0 | Before the first standard entry |
| 1 to 30 | After this many standard entries, or at the end if the list is shorter |
| `VUE_MAIN_BEFORE_EXIT` | Before the last standard entry (Quit) |
| `VUE_MAIN_END` | After all standard entries |

Entries at the same position use the order and ID rules below.
Rebuild 1.9 main menu plugins with the new position field.
Main menu entries call actions directly. The API does not support nested main menus.

No icon is necessary. Use a unique ID with lowercase ASCII letters, digits
and underscores. The ID and title limits are 63 bytes and 63 UTF-16 code
units respectively. Keep titles short. Lower orders come first. IDs break ties.
All plugins share a limit of 16 extra entries. If the total exceeds 30 rows,
the extender skips all extra entries and writes a message to the log.

## Existing game sections

The version 1 service keeps its original registerItem function. Vanilla UI Extender 1.1
adds registerNative at the end of the function table. Check the size before use.
The installed Dynamic Rivers consumer can keep its original API header.

```cpp
// api is the service pointer. onClick is a void(void*) callback.
TsmVanillaUIExtenderItem item{sizeof(item), "example.roads", "roads", nullptr, nullptr,
                      "gui/example.png", 0, 10, onClick, nullptr};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerNative)
                            + sizeof(api->registerNative) && api->registerNative) {
    int accepted = api->registerNative(&item, 0x105d3, 1);
    // Check accepted before you report success.
}
```

The position counts original buttons from the start of the section. Use 0 for
the first position, 1 after the first original button, or -1 for the end.
The service sorts requests for the same position by itemOrder, then by item ID.
It ignores section, sectionTitle and sectionOrder for native insertions.
An absent or empty section or a position beyond its end skips that insertion.
The loader log shows the number of applied requests. Custom sections follow
the original sections. See [the demo](DEMO.md) for a working consumer.

### Hide a native button

Version 1.23 adds `hideNative`. It removes one native button, with its choices,
from a native category when the game builds the menu.

```cpp
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, hideNative)
                            + sizeof(api->hideNative) && api->hideNative) {
    // The first argument is the category. The second argument is the native tool name.
    int accepted = api->hideNative("heatpipes", "heating_pipe_small");
}
```

Call it during TsmPluginStart. All plugins share a limit of 32 requests. A second
request for the same button returns 1. The extender applies these requests after
`registerNative`, so positions still refer to the original section. A section
without buttons is removed. A category always keeps at least one button. Buttons
of plugins are not removed. A button that does not exist only changes the count
in the loader log. If a button is missing or a click action fails, the next menu
build keeps all native buttons in that category. This includes failed group choices.
If the game rebuilds the menu during a replacement callback, that build also
keeps the native buttons. The next build checks the replacement again.
If the extender removed a native button in that category, a failed click shows
a warning in the current republic. Reload the republic to restore the native buttons.
The extender checks the parent icon and every choice icon before it hides tools.
If an image is missing, the native buttons stay available. Restore the images
and restart the game. An icon failure alone leaves the click action enabled.
The extender also keeps
native buttons if it cannot verify the game function that releases the choices
of a removed button.

## Native integration

For Steam build 26953348 the category builder runs from RVA 0x550B0 to
0x90FC5. The call at 0x90FA7 follows the final section boundary. Vanilla UI Extender
extends the category list there and forwards to the current call target.
The game owns all vectors. The service uses the game functions to append,
moves whole item records and adjusts the cumulative section ends.
The section catalog uses title IDs from the builder and labels from the
English language file. Other interface languages use the same IDs.

## New construction categories

Vanilla UI Extender 1.2 adds registerCategoryItem to the version 1 service. Each call declares
a category and one button together. Register during TsmPluginStart. This example
uses the demo artwork. Replace the keys and paths for a separate mod.

```cpp
TsmVanillaUIExtenderItem item{sizeof(item), "example_plan", "vue_demo",
                      "demo.plan", L"Planning", "gui/vue_demo_10.png",
                      10, 10, onClick, nullptr};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerCategoryItem)
                             + sizeof(api->registerCategoryItem)
        && api->registerCategoryItem) {
    int accepted = api->registerCategoryItem(&item, L"Vanilla UI Extender Demo");
    // Check the return value and the loader log.
}
```

Use a new category key with 1 to 63 lowercase ASCII letters, digits or underscores.
Supply a 96 × 96 PNG as `<item>/media_soviet/editor/bottomtab_<key>.png` in the
`workshop_wip` folder of your mod, or select a file with `useIcon(<key>, path)`.
Use a title of 1 to 127 UTF-16 units. Plugins can share the same category
if the key and title agree. Each plugin must use registerCategoryItem for its
buttons in that category. New categories follow the standard construction
categories in key order. The editor entry stays last. The service accepts
up to 16 new categories within the limit of 64 plugin buttons. Test the toolbar
at the intended resolution and interface scale.

The native category builder uses 0x90FD0, 0xA6160 and 0x91010 to create, append
and release the temporary record. It initializes the new slot at 0x54F20.
The draw loop at 0x99D84 and 0x9A260 subtracts the final slot in normal play.
If the last key differs from editor_civ or a category pointer is active, the
service skips new categories. See [the sidebar investigation](SIDEBAR.md)
for the separate main tab system.

## Three construction menu levels

1. The bottom toolbar contains categories.
2. The middle panel contains buttons. Sections are headings in that panel.
3. An optional hover panel contains choices for one button.

For a direct action, register the level 2 button as usual. To make it a group,
call registerChoices once after the parent registration succeeds, during
TsmPluginStart. This works for a plugin button in an existing section, a
custom section or a new category. It does not change stock buttons.

```cpp
// parentId is the ID of an accepted level 2 button.
TsmVanillaUIExtenderChoice options[] = {
    {"example_small", "gui/example_small.png", onSmall, nullptr},
    {"example_large", "gui/example_large.png", onLarge, nullptr}
};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerChoices)
                            + sizeof(api->registerChoices)
        && api->registerChoices) {
    int accepted = api->registerChoices(parentId, options, 2);
    // If registration fails, the original direct action stays available.
}
```

Supply at least two choices in display order. The game opens the hover panel
only for lists with more than one choice. The parent stays at level 2.
Only its choices run callbacks when the group registration succeeds.
Use unique IDs across all buttons and choices. The service copies IDs and
icon paths. Keep callbacks and contexts available until exit. The limit
is 128 choices across all groups. No further nesting is available.
Call `registerChoices` only if your own parent registration succeeded.

The game binds the first choice at RVA 0x54DF0. The native builder adds
tool pointers with 0x20C00. The draw loop checks the list length at 0x9BB01.
Both paths at 0x9BF50 and 0x9BFDD use the existing selection hook.
The game sets the choice count once and reads the open group for each choice.
The extender waits for the call at 0x33A5C2 to return before it runs a click
callback. The callback can then close the panel or change the group.

### Columns of a choice group

Version 1.23 adds `setChoiceColumns`. Without a call, the game selects the layout.
Call it after `registerChoices` and before the game builds the menu.

```cpp
// Ten choices: two rows of five. The first five choices are the top row.
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, setChoiceColumns)
                            + sizeof(api->setChoiceColumns)
        && api->setChoiceColumns) {
    int accepted = api->setChoiceColumns(parentId, 5);
}
```

Use 2 to 12 columns. The number of choices must be a multiple of the number of
columns, with at most 12 rows. A second call replaces the value. The first row
of the array is always the top row. This applies to groups that open up and to
groups that open down. If the function returns 0, the game layout stays.

The group builder calls the square root function at 0x9BB74. The first
`setChoiceColumns` call redirects this call and keeps its previous target.

### Last used choice on the button

Version 1.24 adds `rememberChoice`. The button then behaves as a native group.
Call it after `registerChoices` and before the game builds the menu.

```cpp
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, rememberChoice)
                            + sizeof(api->rememberChoice)
        && api->rememberChoice) {
    int accepted = api->rememberChoice(parentId);
}
```

- At the start, the button shows its own icon. A click opens the group.
- After the player uses a choice, the button shows the icon of this choice.
- A click on the button then uses this choice again. The extender closes the group
  only if the callback succeeds and the same group is still open in the same menu.
- If the panel closes during a successful click, the button keeps the choice
  and its tool. The button shows the choice icon when the panel opens again.
- If that callback fails, the group returns to its original icon. The other
  choices stay available. This also applies if the group closed before the callback.
- A second click while the tool of this choice is active clears the tool and
  opens the group.
- A new world load shows the button icon again.

If the function returns 0, the button keeps its own icon. It uses the same
call at 0x9BB74 as `setChoiceColumns`.

## Extra buttons

Use `registerPlaceTab` in plugin Start for Economy and trade, List of vehicles
and buildings, List of lines (since 1.10.1), Automatic vehicle replacement and Overlays. Version 1.8 adds
this function. The game keeps its previous filter. When the player selects
your tab, the game keeps the full tab row in place. Your content replaces
only the section below the row. Select any game tab to see its controls.

```cpp
void drawReport(const TsmPlaceFrame* f,void* data){
    f->print(f->manager,f->font,f->x,f->y,0xff222222u,L"%ls",
             static_cast<const wchar_t*>(data));
}

// In TsmPluginStart
static wchar_t report[]=L"Vehicle report";
TsmPlaceTab tab{sizeof(tab),"example_report",L"Report",10,drawReport,report};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi,registerPlaceTab)
        + sizeof(api->registerPlaceTab) && api->registerPlaceTab) {
    int accepted = api->registerPlaceTab(VUE_VEHICLES,&tab);
}
```

The extender calls `draw` each frame while the tab is active. Use the frame
only during that call. Keep `userData` valid for the life of the plugin.
Draw inside the rectangle at `x, y` with the supplied `width` and `height`.
These values are in pixels. Multiply your own offsets by `scale`. The
extender does not clip or scroll your content. Tabs and actions share the
same icon files, ID rules and slot limits.

Use `registerPlaceAction` for a single click, including Minimap.
This function remains available to plugins that use version 1.5 or later.

| Location | Value | Demo icon |
| --- | --- | --- |
| Economy and trade | VUE_ECONOMY | E |
| List of vehicles and buildings | VUE_VEHICLES | V |
| List of lines | VUE_LINES | L |
| Overlays | VUE_OVERLAYS | O |
| Automatic vehicle replacement | VUE_REPLACEMENT | R |
| Minimap resource column | VUE_MINIMAP | M |
| Settings, "Other" row (since 1.25) | VUE_SETTINGS | S and H |

```cpp
TsmSidebarAction action{sizeof(action), "example_report", L"Report", 10, openReport, nullptr};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerPlaceAction)
        + sizeof(api->registerPlaceAction) && api->registerPlaceAction) {
    int accepted = api->registerPlaceAction(VUE_ECONOMY, &action);
}
```

For this example, supply `<item>/media_soviet/editor/maintab_example_report.png`
in the `workshop_wip` folder of your mod, or select a file with `useIcon`.
Use a unique ID per location. Use lowercase ASCII letters, digits and underscores.
Use 1 to 63 characters for each ID and title. Keep callbacks and contexts
available until exit. A return value of zero indicates rejection.
The lowest order comes first. The ID determines the order for equal values.

The minimap has two slots. Lines has three. Settings has eight. Other locations accept four buttons.
Economy buttons follow the last visible game tab. If the row is full, the
other buttons use the title strip. Vehicles, Lines, Overlays and Replacement use the
[game's icon rows](SIDEBAR.md#panel-controls). Vehicle modes that show
only the first six tabs also hide the extra buttons.
If a panel callback fails, the extender removes its control from the row.
The other controls keep their order and actions. If the overlay count changes
unexpectedly, only the native controls remain active. If the extender cannot
verify the table or its limits, it skips the unsafe draw.
The extra controls return automatically when the table and count are valid again
and the same set of textures is still loaded. After a reload, the extender waits
for a successful table update.
Older plugins that request location 6 or 7 get a return value of zero.

Since 1.25, `VUE_SETTINGS` adds icon buttons to the "Other" row on the first page
of the Settings panel. It accepts buttons only, not tabs. The buttons show only
in a game, not in the settings of the title screen. For the title screen, use
`registerMainMenuAction`. The icons follow the icons of the game. The row has five
places in total. More icons go in rows below the page content. An icon that does
not fit on the screen does not show. Versions before 1.25 return zero.
Controller navigation does not work with these buttons.
Where two mod icons overlap, the nearer centre determines the tooltip and the click.
The native icon retains its full click area.

Test with your UI scale before release.

## Building action buttons

Version 1.13 adds `registerBuildingAction` at the end of the service table.
Check the table size and the function pointer before use. See [demo.cpp](demo.cpp).
Register up to eight actions across all mods before the game loads UI textures.
Supply a unique ID of 1 to 63 lowercase ASCII letters, digits or underscores.
Supply the icon as `<item>/media_soviet/editor/maintab_<id>.png` in the
`workshop_wip` folder of your mod, or select a file with `useIcon`.
Supply a tooltip of 1 to 95 wide characters and a click callback.

The extender copies the ID and tooltip. Keep the callbacks and user data
valid while the mod is active. Use the frame only during the callback.
Return a nonzero value from `visible` to show the action. A null filter
accepts all completed buildings that use the standard action row.
Buttons follow the native actions in ascending order, then by ID.
Open **…** for actions after the first eleven.

## Native building sections

Vanilla UI Extender 1.6 appends collapsible sections to the normal window of a
completed building. The game draws its sections first. Each mod supplies its
own content. Register during TesmioLoader Start. Check the service size before
reading the new field. The version 1 service name and older fields stay the same.

```cpp
int matchesFactory(const TsmBuildingFrame* f, void*) {
    return strcmp(f->asset, "example_factory") == 0;
}
float drawReport(const TsmBuildingFrame* f, void*) {
    f->print(f->manager, f->font, f->x + 12 * f->scale, f->y,
             0xff222222U, L"%ls", L"Factory report");
    return 25 * f->scale;
}
bool addReport(const TsmVanillaUIExtenderApi* api) {
    TsmBuildingSection s{sizeof(s), "example.report", L"Report", 200,
                         matchesFactory, drawReport, nullptr};
    return api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerBuildingSection)
            + sizeof(api->registerBuildingSection) && api->registerBuildingSection
            && api->registerBuildingSection(&s);
}
```

The service copies the ID and title. Keep callbacks and user data valid until
exit. IDs must be unique and contain 1 to 63 bytes. Titles use 1 to 95 wide
characters. Up to 32 sections can register. Lower order values come first.
Equal values use the ID in byte order. Registration closes at the first layout.

The optional visibility callback runs before the heading. Return zero to
skip the section. The draw callback runs only when expanded. Its origin
already includes the heading. Return the body height in scaled pixels.
Use the frame and native pointers only during the call. Use expansionId to
identify one open section in one window. The ID changes after collapse and
reopen. State expires after three seconds away or on building change.
Do not pass exceptions across the DLL boundary. A negative or nonfinite
height disables that section. The service updates the native scroll area.

Since 1.15, use `inClickArea` in the frame to test the mouse. Do not compare a
raw mouse position with your drawing coordinates. That is wrong in a scrolled
panel, because the game draws the content with an offset. Give the rectangle in
the same coordinates as the drawing. The result includes scroll, the visible
area and the window input state. It does not consume the press. Your mod must
still handle the press. The pointer is null if the extender cannot read the mouse.

```cpp
bool overButton(const TsmBuildingFrame* f) {
    return f->inClickArea && f->inClickArea(f, f->x + 12 * f->scale, f->y,
                                            80 * f->scale, 25 * f->scale);
}
```

## Building section placement

Use the existing TsmBuildingSection descriptor. Register each ID once.
The original registerBuildingSection function still selects the bottom group.

```cpp
bool afterStorage(const TsmVanillaUIExtenderApi* api, const TsmBuildingSection* s) {
    if (!api || api->structSize < offsetof(TsmVanillaUIExtenderApi, registerBuildingSectionAt)
            + sizeof(api->registerBuildingSectionAt) || !api->registerBuildingSectionAt)
        return false;
    return api->registerBuildingSectionAt(s, VUE_AFTER, "storage", VUE_FALLBACK_BOTTOM) != 0;
}
```

| Placement | Anchor | Position |
| --- | --- | --- |
| VUE_TOP | nullptr | Before the first supported section, including Storage |
| VUE_BEFORE | Name or section ID | Immediately before the anchor |
| VUE_AFTER | Name or section ID | Immediately after the anchor |
| VUE_BOTTOM | nullptr | After the shared native layout |

The building title and building-specific controls can precede `VUE_TOP`.
Use `VUE_TOP` alone to put a section above Workers, Mechanisms, assignments,
thresholds and Storage. The extender checks the first heading even when
no mod names that section as an anchor.
The generic `storage` anchor uses the missing anchor policy for
`VUE_BEFORE` on indexed stores. Use `storage_input` or `storage_output`
to insert a section above a supported indexed heading.

Use these native names with `registerBuildingSectionAt`. The table shows
the usual order in a completed building window. The available sections
and their order depend on the building type.

| Anchor | Native section |
| --- | --- |
| `workers` | Current worker count, limit controls and worker list |
| `mechanisms` | Mechanism count and list |
| `resource_assignments` | Resource and worker sources, including the office building management variant |
| `distribution_thresholds` | Source and destination thresholds together in distribution and forklift offices |
| `storage` | First ordinary storage block |
| `storage_input` | First ordinary store marked for import |
| `storage_output` | First ordinary store marked for export only |
| `building_assignments` | Assigned buildings, construction sites, demolition sites or fields |
| `distribution_offices` | Assigned distribution offices |
| `maintenance` | Building maintenance |
| `garbage` | Internal garbage container stand, including all its stores |
| `electricity` | Power |
| `water_sewage` | Water and sewage |
| `related_vehicles` | All related vehicles and related lines together |

Each direction has an independent position. A store with both flags
uses `storage_input`. A store with neither flag has no direction.
The internal garbage stand has its own anchor. The worker anchor excludes
engineers. The mechanism anchor excludes other vehicle lists.

Use `VUE_BEFORE` or `VUE_AFTER` for the complete block. For example,
`VUE_AFTER` with `related_vehicles` puts the section below both lists.
Use `distribution_thresholds` in the office window. Use `distribution_offices`
in a building window to select the list of offices that serve that building.
The [building layout notes](BUILDING-LAYOUT.md) give the verified addresses.

The names `water` and `sewage` select the same block. Use the exact ID of a
mod section, such as `mbf.modules`, to place a section next to it.
The service accepts forward references and rejects cycles. Sections at
the same position use order, then ID. If an anchor is missing or hidden,
VUE_SKIP omits the section. VUE_FALLBACK_BOTTOM uses the bottom group.

The verified SOVIET64.exe layout at RVA 0x72AC60 calls the power block
at 0x7388E0 and the water block at 0x72AED0. Building-specific functions
can call 0x73CDB0 several times before this layout. A separate call inside
the shared layout draws the internal garbage stand. It is excluded from
the storage anchor. Each additional hook checks the original instructions.
An unavailable hook uses the missing anchor policy.
