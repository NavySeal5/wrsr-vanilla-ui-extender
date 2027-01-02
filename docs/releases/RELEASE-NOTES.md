# Vanilla UI Extender 1.29.3

The construction menu can share the selection function with another mod
under GRML 2.2.0 or TesmioLoader API 4. If a menu check fails, the log
shows the location. The public API stays the same.

The Workshop item includes a link to the tagged source in INSTALL.txt.
The repository includes the TesmioLoader SDK header.

# Vanilla UI Extender 1.29.2

This update helps prevent crashes when you open construction menus after
a reload or preview a building near roads and footpaths.

- If a construction icon has an invalid texture, the extender lets the game
  load the icon again. If it cannot do this safely, it skips the button for
  that draw. The check applies to game buttons and mod buttons.
- If a highlighted network model has an invalid material, the extender
  skips the model and its shadow for that frame. Saved connections stay intact.
- Icons can share a memory check during one menu draw. The extender also
  reuses material checks for repeated meshes in one network list. Each new
  draw or list starts with an empty cache.

Version 1.29.2 includes the checks from the local 1.29.1 build. The loader
log records the first problem of each type after each menu build. The
plugin API and settings have not changed. See the [test results](TEST-RESULTS-1.29.2.md).

## Version 1.29.0

Plugins can check [features and limits](../api/CAPABILITIES.md) during
startup. The extender now reports [construction menu results](../api/MENU-RESULTS.md)
after each build. A plugin can show an alternative control when a full
category prevents insertion and remove it when the button returns.

The [demo](../testing/DEMO.md) shows the choice limits, build count and
placement of button 5 on **Economy and trade → E**. The service stays at
version 1. Check the table size before use.

### Verification of 1.29.0

The x64 builds use Visual Studio 2022 and TesmioLoader API 4. All 15
extender test programs, the staging checks and all 15 demo checks passed.
The tests include a 1.28 table, two groups of 128 choices, a category that
fills and later recovers, partial removals and a load during notification.
The player confirmed that the manual installation worked. The loader log
showed button 5 on all three menu builds. See the [1.29.0 test results](TEST-RESULTS-1.29.0.md).

## Version 1.28.0

Mods can add choices to a game dropdown, hide individual choices and check
the result after a menu build. They can identify the selected game tool,
change its icon and select five road tools from construction menu actions.

See [Native construction tools](../api/NATIVE-TOOLS.md) for limits and
conflict handling. The service stays at version 1. Check the table size
before you use each new function.

The [demo](../testing/DEMO.md) adds road shortcuts 18 to 20, dropdown
choices 21 and 22, and a test panel. Buttons 2 and 3 now use the Waterworks
section **Electricity → Dams**. Buttons 1 and 4 stay in Plumbing.

The player confirmed that the road tests passed and that **Electricity → Dams**
shows **2 → Dam → 3** after the correction. The local tests checked both
plugin load orders. See the [1.28.0 test results](TEST-RESULTS-1.28.0.md).

## Version 1.27.0

For Workers & Resources 1.2.0.9, Steam build 26953348.
The development installation uses TesmioLoader 0.4.6 with API 4.
Use a disposable republic for the [in-game tests](../testing/IN-GAME-CHECKLIST.md).

## Changes for players

Mods can hide individual Workshop buildings in the construction menu.
For example, Waterworks can hide its control houses and still use them when you place a dam.
The other choices in the group stay available.

## Changes for mod authors

Use [`hideBuildingChoice`](../api/README.md#hide-a-workshop-building-choice) with the category and full asset ID.
An accepted filter also applies when the replacement button is absent.
The new function is at the end of the API structure. Check its size before use.
The service stays at `Tesmio.BuildMenu` version 1.

## Verification of 1.27.0

- The DLL build, nine local test programs and staging tests passed. The tests included read-only choice storage.
- The manual installation hid all 10 Waterworks control houses. All seven other choices in the group remained available.
- The player confirmed that republic reload and dam placement worked.
- A separate test of the subscribed Workshop copy is pending.

## Changes in 1.26.6

- Mods can now add more than 64 construction buttons and more than 128
  choices across the construction menu.

The extender allocates space for construction buttons, choices and icon paths
as mods register them. Each category can have up to 128 items, including
game buttons. Each button can have up to 128 choices.
The service stays at `Tesmio.BuildMenu` version 1. Existing plugins need
no changes. See [choice groups](../api/README.md#three-construction-menu-levels).

## Changes in 1.26.5

- Native construction buttons stay available if a replacement icon is missing.
- Adjacent Settings buttons use the same target for the tooltip, highlight and click.
- If a construction click fails, the previous native tool can remain selected.
  The extender discards the old selection when the menu changes.
- A failed sidebar button shows a reason until the next rebuild. Failed main menu
  entries and speed buttons disappear when the game draws the next layout.
- A change of republic clears selected mod tabs and open building sections.
- A failed image draw no longer changes the texture of the next layer's map lines.
- The optional demo has **S** and **H** buttons in Settings. It leaves another
  mod's button intact if both mods request the same ID.

### Changes for mod authors

The service stays at `Tesmio.BuildMenu` version 1. Existing API slots and
structure sizes have not changed. Failed icon searches leave room for other mods.

Since 1.26.4 the extender runs construction callbacks after the full menu draw
in the same frame. A menu rebuild cancels a queued click. Direct buttons can
show active icons. Use `registerRepublicReset` to clear temporary data.
The old satiety panel registration returns 0.

Each local item contains the [GPL version 3 license](../../LICENSE), [installation
instructions](../INSTALL.txt) and a source archive. See the [build instructions](../../README.md#source-and-license).
The build scripts verify the packages against the tested files.

## Checks in the game

Confirm the active DLL paths in the loader log. Run the normal and reverse
load orders, then test with MoveNode enabled. Record the DLC and frame times.
At widths below 1900 UI units, check the outer edges of the top bar.
A manual plugin copy takes priority over a Workshop copy.
