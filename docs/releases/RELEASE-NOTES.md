# Vanilla UI Extender 1.27.0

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
