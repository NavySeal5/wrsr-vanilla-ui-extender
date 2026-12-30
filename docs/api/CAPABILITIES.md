# Check features and limits

Version 1.29 adds `getCapability(int key)` to the version 1 service. Give
one key from [TsmVueCapability](../../include/vanilla_ui_extender_api.h).
You can call this function before registration. It reads no game data,
installs no hooks and reserves no space.

| Result | Meaning |
| --- | --- |
| 0 | Unknown key or unsupported feature |
| 1 for a feature | This service implements the feature |
| Positive value for a limit | Maximum count |
| `VUE_NO_FIXED_LIMIT` (−1) | No fixed limit for this count. Other limits still apply. |

Use signed integers for results. A negative result can become a large
positive number if you convert it to an unsigned type.

Check the size of the table before you read the function pointer. Always
check each registration result. A game update or another mod can prevent a
hook from loading. Other mods also use the shared space. The maximum stays
the same after registration. Use [menu results](MENU-RESULTS.md) to check
which items appeared after each build.

## Example

The following plugin needs two groups of 100 choices. It uses its smaller
menu if it cannot confirm support. The caller must still check that the
extender accepts each parent and its choices.

```cpp
#include <cstddef>
#include "vanilla_ui_extender_api.h"

static bool canRequestBothGroups(const TsmVanillaUIExtenderApi* api) {
    using Ui = TsmVanillaUIExtenderApi;
    if (!api || api->structSize < offsetof(Ui, getCapability) + sizeof(api->getCapability)
             || !api->getCapability || !api->registerChoices) return false;
    auto query = api->getCapability;
    if (query(VUE_FEATURE_CHOICES) != 1 ||
        query(VUE_LIMIT_CHOICES_PER_BUTTON) < 100) return false;
    int shared = query(VUE_LIMIT_SHARED_CHOICES);
    return shared == VUE_NO_FIXED_LIMIT || shared >= 200;
}
```

Before 1.26.6 all groups shared 128 choices. From 1.26.6 each button
accepts 2 to 128 choices with no shared choice limit. The table size did
not change at that release. A provider without `getCapability` cannot
confirm which rule it uses. Keep a direct action available if the group
registration fails. See [Add two choices to Roads](../examples/CONSTRUCTION.md).

## Feature keys

Add the prefix `VUE_FEATURE_` to each name below. Use these keys to check
the service implementation. For example, `VUE_FEATURE_MENU_RESULTS` covers
the rebuild listener and the three result queries for registered items,
hidden buttons and hidden building choices.

| Area | Key names |
| --- | --- |
| Construction | `CONSTRUCTION_ITEMS`, `NATIVE_SECTIONS`, `CUSTOM_CATEGORIES`, `CHOICES`, `CHOICE_COLUMNS`, `REMEMBER_CHOICE`, `ACTIVE_ICON` |
| Construction actions | `DEFERRED_CLICKS` for clicks after the full menu draw, `HIDE_NATIVE`, `HIDE_BUILDING_CHOICE` |
| Events and results | `REPUBLIC_RESET`, `CONSTRUCTION_DRAW`, `MENU_RESULTS` |
| [Native tools](NATIVE-TOOLS.md) | `NATIVE_TOOL_QUERIES`, `ROAD_SELECTION` for the five supported roads, `NATIVE_TOOL_ICONS`, `NATIVE_CHOICE_EDITS` for additions, removals and edit status |
| Interface | `SIDEBAR_ACTIONS`, `PLACE_ACTIONS`, `PLACE_TABS`, `MAIN_MENU_ACTIONS`, `SPEED_BUTTONS` |
| Buildings | `BUILDING_SECTIONS`, `BUILDING_PLACEMENT` for section positions, `BUILDING_ACTIONS` |
| Drawing and reports | `TEXTURES`, `MAP_LAYERS`, `PROBLEM_REPORTS`, `ICON_PATHS` |
| Retired | `SATIETY_PANEL` returns 0 even though the old function pointer is still in the table |

## Limits in 1.29

Add the prefix `VUE_LIMIT_` to each name below. Limits apply to all plugins
together unless the table specifies a smaller scope.

| Key names | Maximum |
| --- | --- |
| `CATEGORY_ITEMS` | 128 per category. Count game buttons before removals. |
| `CUSTOM_CATEGORIES` | 16 extra categories |
| `SHARED_BUTTONS`, `SHARED_CHOICES` | No fixed total across construction categories or groups |
| `CHOICES_PER_BUTTON` | 128 per plugin button |
| `CHOICE_COLUMNS`, `CHOICE_ROWS` | 12 each for an explicit layout. Use complete rows. |
| `NATIVE_GROUP_CHOICES` | 128 per edited game group, including original choices |
| `HIDDEN_BUTTONS` | 32 requests to hide native buttons |
| `RESET_LISTENERS`, `DRAW_LISTENERS`, `MENU_LISTENERS` | 32 each for republic resets, construction draws and menu rebuilds |
| `TEXTURES`, `ICON_IDS` | 256 each for distinct canvas paths and `useIcon` IDs |
| `MAP_LAYERS`, `PROBLEM_REPORTS`, `BUILDING_SECTIONS` | 32 each |
| `BUILDING_ACTIONS` | 8 |
| `SIDEBAR_ACTIONS`, `MAIN_MENU_ACTIONS` | 16 each |
| `SPEED_BUTTONS` | 2 |
| `PANEL_ENTRIES` | 4 per panel for Economy, Vehicles, Overlays and Replacement. Actions and tabs share space. |
| `LINES_ENTRIES`, `MINIMAP_ENTRIES`, `SETTINGS_ENTRIES` | 3, 2 and 8 respectively |
