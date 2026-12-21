# Vanilla UI Extender 1.7.0

Vanilla UI Extender adds [extra buttons](#extra-buttons), [left sidebar actions](SIDEBAR.md), construction categories, sections and buttons in Workers & Resources 1.2.0.9.
It uses TesmioLoader API 4. Build with Visual Studio 2022 and PowerShell.
Run ./build.ps1 -Sdk PATH with the loader src directory. The script runs the local tests.

Close the game. Copy build/VanillaUIExtender.dll to tesmioloader/plugins in the game folder.
Enable Vanilla UI Extender in the launcher. Restart the game. Replace this DLL to update.
Remove it to uninstall. Dependent mods lose their menu buttons. A Workshop
subscription to a dependent mod does not install this DLL.

## Upgrade from BuildMenu

Close the game. Move BuildMenu.dll and BuildMenuDemo.dll out of the plugins
folder before you install VanillaUIExtender.dll and the optional
VanillaUIExtenderDemo.dll. Enable the new names in the launcher. Install
the renamed demo icons as described in [the demo instructions](DEMO.md).
Keep only one provider active. The service identifier stays `Tesmio.BuildMenu`
at version 1 for existing plugins. Older source code can include the
compatibility header `buildmenu_api.h` alongside `vanilla_ui_extender_api.h`.

## Plugin authors

Include vanilla_ui_extender_api.h. In TsmPluginStart check that TsmHost covers consume.
Request TSM_SERVICE_VANILLA_UI_EXTENDER with TSM_VANILLA_UI_EXTENDER_VERSION. Check the returned
pointer, structSize and registerItem. Pass a TsmVanillaUIExtenderItem with its size.
A return value of 1 means accepted. Check the loader log for menu construction errors.

Choose a category from [the category list](CATEGORIES.md). Supply unique ASCII item and section IDs (63 bytes maximum),
a section title (127 UTF-16 units maximum) and a game icon path (511 bytes maximum).
Use the same section ID, title and sectionOrder to share a custom section.
Lower orders come first. IDs break ties. The service copies all strings.
Keep the callback and context valid until exit. Queue work and return immediately.
Register only during startup. The limit is 64 custom buttons and 128 total items per category.

Test in a disposable republic. Check Water and Sewage, click each custom button,
then reload and check for duplicates. Test both plugin load orders. Other plugins
that patch the same native functions directly can prevent registration.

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
Install a 96 × 96 PNG at `media_soviet/editor/bottomtab_<key>.png` before startup.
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

The game binds the first choice at RVA 0x54DF0. The native builder adds
tool pointers with 0x20C00. The draw loop checks the list length at 0x9BB01.
Both paths at 0x9BF50 and 0x9BFDD use the existing selection hook.

## Extra buttons

Use `registerPlaceAction` in plugin Start. Version 1.5 adds this function
at the end of the service table. Check the table size before use.
The active game tab stays selected. Your callback supplies the action or window.

| Location | Value | Demo icon |
| --- | --- | --- |
| Economy and trade | VUE_ECONOMY | E |
| List of vehicles and buildings | VUE_VEHICLES | V |
| List of lines | VUE_LINES | L |
| Overlays | VUE_OVERLAYS | O |
| Automatic vehicle replacement | VUE_REPLACEMENT | R |
| Minimap resource column | VUE_MINIMAP | M |
| Grid and view controls | VUE_VIEW | G |
| Construction settings, open or closed | VUE_BUILD_SETTINGS | S |

```cpp
TsmSidebarAction action{sizeof(action), "example_report", L"Report", 10, openReport, nullptr};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerPlaceAction)
        + sizeof(api->registerPlaceAction) && api->registerPlaceAction) {
    int accepted = api->registerPlaceAction(VUE_ECONOMY, &action);
}
```

Install `media_soviet/editor/maintab_example_report.png` for this example.
Use a unique ID per location. Use lowercase ASCII letters, digits and underscores.
Use 1 to 63 characters for each ID and title. Keep callbacks and contexts
available until exit. A return value of zero indicates rejection.
The lowest order comes first. The ID determines the order for equal values.

The minimap has two slots. Each other location accepts four buttons.
The first two Economy buttons use the space after the tabs. Other panel
buttons extend the row past the right edge to clear the game controls.
Buttons outside the screen width are hidden. The two toolbars extend to the left.
Test with your UI scale before release.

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

## Building section placement in 1.7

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
| VUE_TOP | nullptr | Before the first ordinary storage block or the start of the shared section list |
| VUE_BEFORE | Name or section ID | Immediately before the anchor |
| VUE_AFTER | Name or section ID | Immediately after the anchor |
| VUE_BOTTOM | nullptr | After the shared native layout |

The building title and building-specific controls can precede VUE_TOP.
Use `storage` for the first ordinary storage block, `electricity` for the
power block and `water_sewage` for the combined water and sewage block.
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
