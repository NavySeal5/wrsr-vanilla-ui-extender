# Vanilla UI Extender 1.26.5

Vanilla UI Extender lets mods add [buttons](docs/api/README.md#extra-buttons), [sidebar actions](docs/api/SIDEBAR.md),
construction menus, building sections and [map layers](docs/api/DRAWING.md). The visible controls
depend on the installed mods. The demo is optional.

Use the 64-bit game 1.2.0.9, Steam build 26953348. The extender checks the game
and engine files. A game update can disable controls. The development installation
uses TesmioLoader 0.4.6 with API 4. Its log shows that it loads other plugins
from the Workshop. This build still needs a separate Workshop installation test.
See the [release notes](docs/releases/RELEASE-NOTES.md).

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

## Upgrade from BuildMenu

Close the game. Move BuildMenu.dll and BuildMenuDemo.dll out of the plugins
folder before you install VanillaUIExtender.dll and the optional
VanillaUIExtenderDemo.dll. Enable the new names in the launcher. Stage
the demo icons as described in [the demo instructions](docs/testing/DEMO.md).
Keep only one provider active. The service identifier stays `Tesmio.BuildMenu`
at version 1 for existing plugins. Older source code can include the
compatibility header `buildmenu_api.h` alongside `vanilla_ui_extender_api.h`.

## Repository structure

| Folder | Contents |
| --- | --- |
| [include](include/) | Public API and the compatibility header for BuildMenu |
| [src](src/) | [Plugin entry point](src/plugin.cpp), shared services, construction menus, panels, buildings, drawing and the top bar |
| [demo](demo/) | [Example plugin](demo/demo.cpp), load test and icon generator |
| [tests](tests/) | C++ regression tests, assembly test and package checks |
| [scripts](scripts/) | Build, test, stage and install the two plugins |
| [docs](docs/) | [API guide](docs/api/README.md), [demo guide](docs/testing/DEMO.md) and [in-game checklist](docs/testing/IN-GAME-CHECKLIST.md) |
| [workshop](https://github.com/NavySeal5/wrsr-vanilla-ui-extender/tree/main/workshop) | Workshop description, cover draft and screenshots |

The build scripts put generated files in `build/`. The source archive omits
Workshop artwork, design notes and historical test records.

## Use the API

Add [include/](include/) to your compiler's include path. Include
[`vanilla_ui_extender_api.h`](include/vanilla_ui_extender_api.h) in your plugin.
The [author guide](docs/api/README.md) explains how to register controls,
handle clicks and reset temporary state. See the [demo](demo/demo.cpp) for
a working example.

## Source and license

The extender, its API headers and the demo use the [GNU General Public License,
version 3 only](LICENSE) (`GPL-3.0-only`). Each local package contains
`LICENSE`, [installation instructions](docs/INSTALL.txt) and `source.zip`.
The 1.26.5 archive includes the [API header](include/vanilla_ui_extender_api.h),
[legacy header](include/buildmenu_api.h), [demo source](demo/demo.cpp) and regression tests.

Use Visual Studio 2022 with the x64 C++ tools and PowerShell. The reference SDK
is [TesmioLoader revision 7d6bb89](https://github.com/MaxLegend/TesmioLoader/tree/7d6bb8943ca5f6af817d8e7e6cf5be2c7faa818a/src).
The source archive includes the unmodified header in `sdk/tesmio_api.h`.
Run these commands from the project root or the extracted archive.

```powershell
.\scripts\build.ps1
.\scripts\build_demo.ps1
```

Both scripts run tests. They look for `tesmio_api.h` in `sdk/`, then in
`../earthworks-mod/external/TesmioLoader/src`. To use another directory,
pass `-Sdk` to each script. For example, use `-Sdk C:\dev\TesmioLoader\src`.
`./build/map_test.exe --timing` measures projection and clipping of 10,000 lines.
Use the [in-game checklist](docs/testing/IN-GAME-CHECKLIST.md) to measure frame time with drawing.

## Workshop folder

After both builds, close the game and run `./scripts/prepare_test.ps1`. It stages both
local items and installs the tested DLLs in `tesmioloader/plugins`. The loader
does not load DLLs from `workshop_wip`. The script leaves the launcher settings
unchanged. Run `./scripts/prepare_test.ps1 -Check` to verify both items and manual copies.

To stage only one item, use `./scripts/stage.ps1` for the extender (local ID 9100000040)
or `./scripts/stage.ps1 -Demo` for the demo (9100000042). Both scripts accept `-Game`.
The staging script also accepts `-Id` and `-Check`. It checks the SHA-256
manifest, keeps existing metadata and rejects unexpected files. It prepares
the whole item before it replaces the previous folder. No script uploads files.
