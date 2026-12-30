# Construction menu results

Since 1.29, a plugin can check the final menu after every build. These calls
use the game thread. They cover construction controls. They do not report
which panel is open or whether the player can use a locked tool.

## When to check

1. Register during startup. Store the return value of each request. If
   registration fails, another plugin can own that ID. Do not query it as
   your own button.
2. Call `registerMenuRebuilt(id, callback, data)` during startup. It returns 1
   on success. Use a unique listener ID of 1 to 63 bytes. Up to 32 listeners
   can register. The listener list is separate from the reset listener list.
3. The extender clears the results before the republic reset callbacks.
   After the game builds the menu, the extender finishes the filters, dropdown
   changes and tool index. It then calls each listener with its data in
   registration order. This also applies if the build fails.
4. Read the results in the callback or later. They stay valid until the
   next build or exit. Opening a dropdown does not cause a notification.
   A return to the main menu sends a reset only.

Keep the callback short. Do not start a load or change the construction
menu in the callback. A new menu cancels the previous notification pass.
The extender permits one repeat for a nested build. A callback fault
disables that listener. Check the [feature key](CAPABILITIES.md) and
the table size before use.

## Which function to call

| Accepted request | Query |
| --- | --- |
| `registerItem`, `registerNative`, `registerCategoryItem` | `getItemStatus(buttonId)` |
| `registerChoices` | `getItemStatus(choiceId)` for each child |
| `hideNative` | `getHiddenStatus(category, buttonName)` |
| `hideBuildingChoice` | `getBuildingChoiceStatus(category, fullAssetId)` |
| `addNativeChoice`, `hideNativeChoice` | Use the separate [1.28 handle results](NATIVE-TOOLS.md#edit-a-native-dropdown) |

Use the same case and spelling as the request. The first three query
functions return a `TsmMenuStatus` value. A child inherits the result
of an absent parent. A present parent does not guarantee all its children
are present. Check each child that you need.

| Value | Meaning |
| --- | --- |
| `VUE_MENU_UNKNOWN` | No matching registration |
| `VUE_MENU_PENDING` | No completed menu for this registration |
| `VUE_MENU_PRESENT` | The button or choice is in the final list |
| `VUE_MENU_CATEGORY_MISSING` | The game did not supply this category |
| `VUE_MENU_CATEGORY_FULL` | Too many items or no slot for a new category |
| `VUE_MENU_SECTION_MISSING` | The original section is missing or empty |
| `VUE_MENU_POSITION_INVALID` | The requested position exceeds the original section length |
| `VUE_MENU_BUILD_FAILED` | The extender could not build or verify the result |
| `VUE_MENU_CONFLICT` | A duplicate category or conflicting custom category key prevents verification |
| `VUE_MENU_HIDDEN` | The requested removal succeeded |
| `VUE_MENU_TARGET_MISSING` | The removal did not find the requested target |
| `VUE_MENU_KEPT` | The extender kept a native button, for example to protect the last button |

An invalid building group can conceal a matching asset. The extender reports
a failed check for filters in that category even if it removed some matches.

## Example for an existing panel

Use the [first plugin](../examples/FIRST-PLUGIN.md) definition of `Ui` and
`VUE_HAS`. Call `watchSurvey` only if the plugin registered `survey`.
Make the existing panel show its alternative control only while
`showAlternative` is true. Both controls must use the same action.

```cpp
static const Ui* service;
static bool showAlternative;

static void clearSurvey(void*) {
    showAlternative = false;
}

static void checkSurvey(void*) {
    int result = service->getItemStatus("survey");
    showAlternative = result == VUE_MENU_CATEGORY_MISSING ||
                      result == VUE_MENU_CATEGORY_FULL ||
                      result == VUE_MENU_SECTION_MISSING ||
                      result == VUE_MENU_POSITION_INVALID;
}

static bool watchSurvey(const Ui* api) {
    if (!VUE_HAS(api, Ui, getCapability) ||
        api->getCapability(VUE_FEATURE_MENU_RESULTS) != 1 ||
        !VUE_HAS(api, Ui, getItemStatus) ||
        !VUE_HAS(api, Ui, registerRepublicReset) ||
        !VUE_HAS(api, Ui, registerMenuRebuilt)) return false;
    service = api;
    return api->registerRepublicReset("survey.menu", clearSurvey, nullptr) &&
           api->registerMenuRebuilt("survey.menu", checkSurvey, nullptr);
}
```

This example keeps the alternative hidden if the result is uncertain.
The [demo](../testing/DEMO.md#menu-limits-and-placement-results-for-1290)
uses this rule for button 5.
