# Vanilla UI Extender 1.29.3

Vanilla UI Extender lets TesmioLoader plugins add controls to the game
interface of **Workers & Resources: Soviet Republic**. For example, a transport
mod can add a tool to **Roads**, show a report in **List of lines** and draw
a route on the map.

**Players** can [install the extender](#installation-and-updates) and the mods
that use it. Those mods determine which controls appear. The
[demo](docs/testing/DEMO.md) is optional.

**Mod authors** can [build a first plugin](docs/examples/FIRST-PLUGIN.md),
try the [short examples](#short-examples-for-plugin-authors) or open the
[API reference](docs/api/README.md). The extender places controls, loads
icons and sends clicks to your code. Your plugin supplies the data and
actions. It also creates any separate windows that it needs.
Check [features and limits](docs/api/CAPABILITIES.md) at startup and
[menu results](docs/api/MENU-RESULTS.md) after each construction menu build.

## What mods can add

| Location | Capabilities | Guide |
| --- | --- | --- |
| Main menu and left sidebar | Insert a menu entry or add a [sidebar button](#add-a-sidebar-button) that runs an action. | [Add an entry above Quit](docs/examples/FIRST-PLUGIN.md) |
| Construction menu | Add categories, sections and tools. Insert or replace a game button. Group choices and remember the last selection. Hide individual Workshop buildings. | [Add two choices to Roads](docs/examples/CONSTRUCTION.md) |
| Native tools | Identify the active tool, observe menu draws, select road tools, change icons and edit game dropdowns. | [Native construction tools](docs/api/NATIVE-TOOLS.md) |
| Game panels | Add buttons or tabs to [five panels](docs/api/README.md#extra-buttons), including Economy and trade. The minimap and in-game Settings accept buttons only. | [Make a load calculator](docs/examples/PANEL-TAB.md) |
| Building windows | Filter actions by building type. Put a collapsible section next to an existing section. | [Show coordinates after Storage](docs/examples/BUILDING-SECTION.md) |
| Map | Draw lines, images and text above or below the interface. Convert map positions to screen positions as the camera moves. | [Mark a building on the map](docs/examples/MAP-LAYER.md) |
| Top bar | Add up to two speed buttons. Your plugin changes the simulation speed. | [Add a speed button](docs/api/TOP_BAR.md) |

Use the [drawing tools](docs/api/DRAWING.md) for buttons, tooltips, images
and graphs in tabs and building sections. Use [game icons or your own PNGs](docs/api/README.md#icons-for-mods).
If a feature cannot start, your plugin can show a [problem report](docs/api/README.md#problem-reports)
in the main menu.

## Installation and updates

Use the 64-bit game **1.2.0.9** (Steam build **26953348**) and **TesmioLoader
API 4**. The development installation uses TesmioLoader 0.4.6.
Version 1.29.3 supports shared menu selection hooks under GRML 2.2.0.
Version 1.29.2 checks construction icons after a reload and the materials
of highlighted network models. See the [release notes](docs/releases/RELEASE-NOTES.md)
and [test results](docs/releases/TEST-RESULTS-1.29.2.md).

1. Close the game. Choose one installation method.
   - For **Steam Workshop**, use a loader that reads Workshop plugins.
     Subscribe to [Vanilla UI Extender](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143)
     and the mods that use it. Steam installs
     and updates the files. No manual DLL copy is necessary.
   - For a **manual installation**, copy `VanillaUIExtender.dll` and
     [VanillaUIExtender.ini](VanillaUIExtender.ini) to `tesmioloader/plugins/`
     in the game folder. To update, close the game and replace only the DLL.
2. Enable the extender and the dependent mods in the launcher.
3. Restart the game. Check `tesmioloader/tesmioloader.log` for
   `plugin Vanilla UI Extender 1.29.3 from <path>`.

A manual DLL has priority. To use the Workshop copy, close the game and move
the manual DLL out of `tesmioloader/plugins/`.

If a control is missing, check **Mod problems** in the main menu and the
loader log. The extender checks the game and engine files. A game update
or another UI mod can disable a control.

To remove the extender, disable dependent mods first. Close the game.
Unsubscribe or remove the manual DLL and its INI file. Restart the game.

### Logging

The extender always logs the setting, warnings, errors, problem reports
and hook chains. It also logs how many Workshop building choices it hides.
To include icon paths, successful registrations and other menu
changes, set `VerboseLogging=1` under `[Logging]` in `VanillaUIExtender.ini`
beside the active DLL. Restart the game. The default is `0`. A missing
file, a missing key or an invalid value also gives `0`.

Keep a copy of your changes. A Workshop update can replace the INI file.
The optional demo writes its own test messages.

## Upgrade from BuildMenu

Close the game. Move `BuildMenu.dll` and `BuildMenuDemo.dll` out of the
plugins folder before you install the extender. Enable `VanillaUIExtender.dll`
in the launcher. For `VanillaUIExtenderDemo.dll` and its icons, see the
[demo instructions](docs/testing/DEMO.md). The service name remains
`Tesmio.BuildMenu`, version 1. Existing plugins can use the
[compatibility header](include/buildmenu_api.h).

## Short examples for plugin authors

Start with the [first block of Survey.cpp](docs/examples/FIRST-PLUGIN.md#plugin-code).
It requests the extender service in `TsmPluginStart`. Use either example
below as the second block. `Ui` names the
[service table](include/vanilla_ui_extender_api.h). `VUE_HAS` checks its size
and the function pointer. Each click writes one line to the loader log.

### Add a sidebar button

Call `useIcon` before you register the button. This example uses the game's
Lines icon. Point to the button to see **Survey check**.

```cpp
static bool addControls(const Ui* api) {
    TsmSidebarAction button{sizeof(button), "survey_sidebar", L"Survey check", 10,
        [](void*) { host->log("Survey: sidebar click"); }, nullptr};
    return VUE_HAS(api, Ui, useIcon) && VUE_HAS(api, Ui, registerSidebarAction)
        && api->useIcon(button.id, "editor/maintab_lines.png")
        && api->registerSidebarAction(&button);
}
```

### Insert a tool in Roads

The [category list](docs/api/CATEGORIES.md) gives the key `roads` and the
section ID `0x105d3`. Position `1` puts the tool after the first original
button. Use `0` for the start or `-1` for the end.

```cpp
static bool addControls(const Ui* api) {
    TsmVanillaUIExtenderItem tool{sizeof(tool), "survey_routes", "roads",
        nullptr, nullptr, "editor/maintab_infrastructure.png", 0, 10,
        [](void*) { host->log("Survey: road tool click"); }, nullptr};
    return VUE_HAS(api, Ui, registerNative)
        && api->registerNative(&tool, 0x105d3, 1);
}
```

[Build and install Survey.dll](docs/examples/FIRST-PLUGIN.md#build-and-install).
Load a disposable republic and click the new button. Check
`tesmioloader/tesmioloader.log` for the message in the example.
For several controls in one DLL, see the [demo source](demo/demo.cpp).

## Source and license

The [extender](src/plugin.cpp), [headers](include/) and [demo](demo/) use the
[GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`).
Each local package includes the license, [installation guide](docs/INSTALL.txt)
and a link to the tagged source. The repository includes the examples, [tests](tests/) and
[build scripts](scripts/). The [Workshop gallery](https://github.com/NavySeal5/wrsr-vanilla-ui-extender/tree/main/workshop)
is in the repository.

Use Visual Studio 2022 with the x64 C++ tools and PowerShell. Use
[tesmio_api.h from TesmioLoader revision 7d6bb89](https://github.com/MaxLegend/TesmioLoader/tree/7d6bb8943ca5f6af817d8e7e6cf5be2c7faa818a/src).
The repository includes this unmodified API 4 header in `sdk/`.
TesmioLoader uses the [GNU GPL version 3](https://github.com/MaxLegend/TesmioLoader/blob/7d6bb8943ca5f6af817d8e7e6cf5be2c7faa818a/LICENSE).
The scripts check `sdk/`
first, then `../earthworks-mod/external/TesmioLoader/src`. For another folder,
pass `-Sdk C:\dev\TesmioLoader\src` to each script.

Run the commands from the project root or the extracted archive.
Each script builds one DLL, runs local tests and writes the results to `build/`.

```powershell
.\scripts\build.ps1
.\scripts\build_demo.ps1
```

Use `.\build\map_test.exe --timing` to measure projection and clipping of
10,000 lines. Use the [in-game checklist](docs/testing/IN-GAME-CHECKLIST.md)
to check the controls and measure frame time with drawing.

### Workshop folder

For a local test, close the game after both builds. Run
`.\scripts\prepare_test.ps1` to prepare both local items and replace both
DLLs in `tesmioloader/plugins/`. The loader does not load DLLs from
`workshop_wip`. Use `-Check` to verify the files without changing them.

To prepare only the extender, use `.\scripts\stage.ps1` (Workshop ID `3865934143`).
For the demo, use `.\scripts\stage.ps1 -Demo` (`9100000042`). Both scripts
accept `-Game`. The staging script also accepts `-Id` and `-Check`.
It checks the SHA-256 manifest and keeps the existing Workshop metadata.
The scripts leave the launcher settings unchanged and upload no files.
