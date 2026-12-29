# Add a main menu entry

Build a small TesmioLoader plugin called **Survey**. It adds **Survey check**
above **Quit**. Each click writes one line to the loader log. You can test
the connection before you load a republic. You need no icon or demo files.

## Plugin code

In the project folder, create `build/` if necessary. Create `build/Survey.cpp`.
Copy the next two code blocks into this file in order.

The first block connects the plugin to the loader and the extender.
Keep this block for all the examples.

```cpp
#include <cstddef>
#include "tesmio_api.h"
#include "vanilla_ui_extender_api.h"

using Ui = TsmVanillaUIExtenderApi;
static const TsmHost* host;
static bool addControls(const Ui* api);

// Use this check for pointer fields. Pass a pointer variable as p.
#define VUE_HAS(p, Type, field) \
    ((p) && (p)->structSize >= offsetof(Type, field) + sizeof((p)->field) \
         && (p)->field)

extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion() {
    return TSM_API_VERSION;
}

extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* h, TsmPluginInfo* info) {
    if (!info || !VUE_HAS(h, TsmHost, consume) || h->apiVersion != 4 || !h->log)
        return 1;
    host = h;
    info->name = "Survey";
    info->version = "1.0";
    return 0;
}

extern "C" __declspec(dllexport) int TsmPluginStart() {
    const auto* api = static_cast<const Ui*>(host->consume(
        TSM_SERVICE_VANILLA_UI_EXTENDER, TSM_VANILLA_UI_EXTENDER_VERSION));
    if (!api) {
        host->log("Survey: Enable Vanilla UI Extender and restart the game.");
    } else if (!addControls(api)) {
        const TsmProblem problem{sizeof(problem), L"Survey",
            L"Survey controls are off. Check tesmioloader.log.", nullptr, nullptr};
        if (!VUE_HAS(api, Ui, reportProblem) || !api->reportProblem(&problem))
            host->log("Survey: Could not add the controls.");
    }
    return 0;
}
```

The loader calls each plugin's `TsmPluginInit` before it calls any
`TsmPluginStart`. Request the service in `TsmPluginStart` so that either
plugin can load first. Loader API 4 and extender service version 1 have
separate version numbers.

`VUE_HAS` checks that the table contains the field before it reads the
pointer. An older extender can supply a shorter table with the same service
version. Check each function that you use.

## Main menu action

The second block defines the controls. Replace only this block when you try
another example. Keep the declaration of `addControls` in the first block.

```cpp
static void checkSurvey(void*) {
    host->log("Survey: main menu click");
}

static bool addControls(const Ui* api) {
    TsmMainMenuAction entry{sizeof(entry), "survey_check", L"Survey check",
                            VUE_MAIN_BEFORE_EXIT, 10, checkSurvey, nullptr};
    return VUE_HAS(api, Ui, registerMainMenuAction)
        && api->registerMainMenuAction(&entry);
}
```

- `VUE_MAIN_BEFORE_EXIT` sets the position. The order value `10` sorts
  entries at that position. Lower values come first.
- The extender returns `1` when it accepts a registration. The loader keeps
  the DLL in memory when `TsmPluginStart` returns `0`. Keep the DLL loaded
  if a later request fails after the extender accepts a callback.
- The extender copies the entry text. Keep the callback and any data that
  `userData` points to valid until exit. Here, `nullptr` means that the
  callback needs no data. Return promptly from each callback.

## Build and install

1. Install the [extender](../../README.md#installation-and-updates).
2. Open the **x64 Native Tools Command Prompt for VS 2022** in the project
   folder. Use the [API 4 SDK](../../README.md#source-and-license).
   If `tesmio_api.h` is outside `sdk/`, replace `/Isdk` with the path to its
   folder, for example `/I"C:\dev\TesmioLoader\src"`.
3. Build the DLL.

   ```bat
   cl.exe /nologo /std:c++20 /EHsc /MT /W4 /WX /LD /Iinclude /Isdk /Fobuild\Survey.obj /Febuild\Survey.dll build\Survey.cpp
   ```

4. Close the game. Copy `build/Survey.dll` to `tesmioloader/plugins/` in
   the game folder. Restart the launcher and enable **Survey** and
   **Vanilla UI Extender**.
5. Start the game. If you used another example, go to **Check the result**
   in that guide.

## Check the result

Click **Survey check** once in the main menu. Find `Survey: main menu click`
in `tesmioloader/tesmioloader.log`.

If the entry is missing, check **Mod problems** and the log. Check that the
log shows the expected paths for both DLLs. Look for the ID
`survey_check` and any registration errors.

## Try another control

Use one example at a time. Replace the [second block](#main-menu-action).
[Build and install](#build-and-install) the DLL again. Use a disposable
republic for the checks.

- [Add two choices to the Roads menu](CONSTRUCTION.md).
- [Put a load calculator in Economy and trade](PANEL-TAB.md).
- [Show coordinates in a building window](BUILDING-SECTION.md).
- [Mark a building on the map](MAP-LAYER.md).

To remove the example, close the game and remove `Survey.dll` from
`tesmioloader/plugins/`. Leave the extender enabled for other mods that use it.
