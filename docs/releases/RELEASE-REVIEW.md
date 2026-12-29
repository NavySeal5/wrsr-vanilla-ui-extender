# Release review of Vanilla UI Extender 1.26.4

> **Update for 1.26.5**. The faults below describe the previous build.
> See the [fixes and test results](TEST-RESULTS-1.26.5.md) for the installed
> test build. The in-game tests are still open.

**Hold the public release.** Both local Workshop items contain old DLLs. The staging script can accept an incomplete package. In simulated tests, the extender hid a native construction button when both replacement icons were missing. A Settings click also ran a different action from the one in the tooltip.

Review date 2026-12-29. Source revision `b700efc` on `main`. All line numbers refer to this revision.

| Priority | Work before publication |
| --- | --- |
| 1 | Correct the package checks. Prepare the extender and demo as separate items. Test the exact files for each item. |
| 1 | Keep the original construction tools when a replacement lacks icons. Make each Settings click agree with its tooltip. |
| 1 | Complete the in-game tests. Include a clean installation, a direct load of a second republic and the current dependent mods. |
| 2 | Correct callback failure handling, map drawing after a fault and duplicate demo registrations. |
| 3 | Correct icon ID use. Check state after a reload and define the result of a failed tool change. Finish the player and author instructions. |

I reviewed the extender, its public and legacy headers, the demo, the assembly code, tests, build and staging scripts, guides and screenshot sets. I used separate build and staging folders. I made no changes to the game, loader, installed mods, Workshop items or product code.

## 1. Release files

### 1.1 The Workshop folders contain version 1.25.1

**Observed on disk.** The [checklist](../testing/IN-GAME-CHECKLIST.md#1-preparation) stages only the demo. It then copies both current DLLs to the manual plugin folder. The loader can run both current DLLs while the upload folder still has an old DLL.

| Local item under `media_soviet/workshop_wip` | DLL | Item version | Manual installation |
| --- | --- | --- | --- |
| `9100000040` | `VanillaUIExtender.dll` | 1.25.1 | 1.26.4 |
| `9100000042` | `VanillaUIExtenderDemo.dll` | 1.25.1 | 1.26.4 |

Each item DLL contains one standalone version string. Both match the version in revision `505e546` and lack `1.26.4`. Both configuration files still have the local item numbers, owner 0, visibility 2 and the short default description. Neither folder has a preview image. This inspection establishes the local state only.

**Acceptance test.** Confirm the destination and metadata of each item. Build once. Stage each selected item from that build. Compare the full SHA-256 of each tested DLL with its staged copy. Check every required PNG. Keep the results with the commit ID and loader log. Repeat the comparison after any change.

### 1.2 The staging script can report success for a defective item

**Reproduced in temporary folders.** [stage.ps1](../../scripts/stage.ps1) lines 22–58 checks a string in the DLL. It then copies the DLL before it checks the demo icons. It accepts any matching PNG in each directory. It keeps existing files and metadata.

| Test input | Actual result |
| --- | --- |
| Keep only `editor/maintab_vue_demo_a.png` and `gui/vue_demo_3.png` in the test build. Stage the demo. | Success with 2 of 28 PNGs. |
| Change only the test README heading to 1.26.1. Stage the 1.26.4 demo. | The script reports 1.26.1. A compatibility message contains that number in [demo.cpp](../../demo/demo.cpp) line 293. The plugin version is on line 302. |
| Stage the demo with `-Id 9100000040` in a copy of the extender item. | Success with both DLLs under the extender title. |

**Correction.** Use one version value to build the DLL and its file list. After tests pass, record the item type, version, file names and hashes. Check the destination ID, existing item type and complete file list before the first copy. Reject a mixed folder. Preserve the owner's metadata. Exclude old files from the package.

**Acceptance test.** All three cases must fail and leave the destination unchanged. Also test a missing icon directory and a failed copy. A complete demo needs 17 numbered icons, 10 letter icons and one category icon. See [demo_icons.ps1](../../demo/demo_icons.ps1) lines 9–53. The extender needs only its own DLL at run time.

## 2. Faults in the interface

The following tests used the product code with simulated game functions. They show what the code does under the stated conditions. Each test still needs an in-game check.

### 2.1 A replacement can hide a native construction button with missing icons

**High impact.** I registered a group in `heatpipes` with two missing choice PNGs. The log identified both missing files. `registerChoices` returned 1. I then requested that the extender hide `heating_pipe_small`. With the parent in the menu, `Registry::hide` removed the native tool. The two callbacks still existed. A player can lose the familiar button and have no clear way to identify its replacements.

[icons.inl](../../src/icons.inl) lines 299–317 returns `Missing` for invalid paths and absent files. [plugin.cpp](../../src/plugin.cpp) lines 519–525 and 552–555 reject only `Unavailable`. [menu.h](../../src/construction/menu.h) lines 524–549 checks the menu entries and callbacks. It has no information about missing images. The [current policy](../api/README.md#hide-a-native-button) deliberately keeps a click action after an icon failure.

**Correction and test.** Track whether the parent and all choices have usable icons or a clear fallback. Keep native buttons in the affected category if this check fails. Report the missing file once. Test a missing parent, one missing child, all children missing and an invalid path. Restore the files and repeat the menu build. Check that the intended native buttons disappear only when all replacements are usable.

### 2.2 Settings can run a different action from the tooltip

**High impact with adjacent mod buttons.** The layout in [places.h](../../src/panels/places.h) lines 38–40 sets a width of 92 units and a distance of 85 units between centres. The two click areas overlap by 7 units. The loop in [place_hooks.inl](../../src/panels/place_hooks.inl) lines 219–235 tests both buttons. The handler in [native_rows.inl](../../src/panels/native_rows.inl) lines 109–116 writes the tooltip before it tries to take the click.

With two native icons and 100% scale, the two extra centres were at x = 310 and 395. At y = 464, clicks at x = 350 and 354 ran **First** and showed **Second**. The game input function received two requests for the same click. Both centres worked. The test used the collision rule in [place_test.cpp](../../tests/place_test.cpp) lines 104–110.

**Correction and test.** Select one button before drawing the highlight, setting the tooltip or taking the click. Use the same button for all three operations. Test the full common edge at 80%, 100% and a larger scale. Include the last native icon and the start of the next row. Verify one action per click.

### 2.3 Some controls still take clicks after a callback fails

[callbacks.h](../../src/callbacks.h) lines 17–25 clears the failed function. In the sidebar test, the next click was still consumed. In the main menu test, the next layout still showed the failed row beside two native rows. See [sidebar.h](../../src/panels/sidebar.h) lines 55–94 and [main_menu.inl](../../src/panels/main_menu.inl) lines 23–69. The speed button loop in [speed.inl](../../src/topbar/speed.inl) lines 116–125 has the same missing check. I reviewed that loop by inspection.

**Correction and test.** Omit failed actions when it is safe to rebuild a list. Until then, show a disabled control with a reason. Keep the mapping of native menu rows correct. Fail the middle of three actions. Check the next click, menu rebuild, adjacent actions and **Quit**. Make sure a click cannot start a map tool behind the control.

### 2.4 A map layer can use the previous layer's image for its lines

I used two layers in one drawing pass. Layer A drew an image. Layer B drew a line. With no fault, the line used the white texture. When the test draw function raised an exception after the image was bound, the line used the image from A. The pass still reported success.

[canvas.inl](../../src/drawing/canvas.inl) lines 149–172 restores the panel data. The exception bypasses `bindWhite()` in lines 201–210. The fast line function on lines 89–91 uses the current texture. [map_layer.inl](../../src/drawing/map_layer.inl) lines 137–142 runs all visible layers of one phase in the same pass.

**Correction and test.** Restore the white texture after a failed image or button operation. Stop the pass if the restore fails. Extend [canvas_test.cpp](../../tests/canvas_test.cpp) with the two-layer case. Check the texture, panel geometry, clip area and next frame. Keep the fast path for bulk lines.

### 2.5 A duplicate demo ID changes another mod's button

I registered a direct button before I started the actual demo DLL in the test host. The demo logged a rejected duplicate. It still added three choices to the other mod's `vue_demo_10`. A separate run added two choices to `vue_demo_6`.

[demo.cpp](../../demo/demo.cpp) lines 385–399 logs each rejection and then requests both groups. [menu.h](../../src/construction/menu.h) lines 128–150 finds a parent by ID across all mods. A group replaces the direct action.

**Correction and test.** Store the result for each parent. Call `registerChoices` only for parents that the demo registered. Add both duplicate cases to [demo_test.cpp](../../tests/demo_test.cpp). Check that the other button stays a direct action. Repeat with the registration order reversed.

### 2.6 Failed registrations use the shared icon ID table

**Stress case.** I tried 256 distinct sidebar IDs with missing files. All calls failed. The sidebar had zero actions, but all 256 ID slots were in use. A new `useIcon` call returned 0 for a PNG that the same call had accepted in an empty table.

[icons.inl](../../src/icons.inl) lines 334–365 reserves an ID before it knows the result. [plugin.cpp](../../src/plugin.cpp) lines 477–490 rolls back only the sidebar entry. This table is separate from the canvas texture table.

**Correction and test.** Look up the ID first. Commit a new ID only after success, or release a new unused slot on failure. Preserve a valid earlier `useIcon` choice. Log a full table. Repeat the stress case and confirm that a second mod can still select its icon.

## 3. Two cases that need a decision or a game test

**Republic changes.** [plugin.cpp](../../src/plugin.cpp) lines 134–144 resets construction state and calls listeners. Building sections keep state by window and building address for up to three seconds. The selected tab can survive until an icon reload or panel change. See [building_sections.inl](../../src/buildings/building_sections.inl) lines 85–104 and [place_hooks.inl](../../src/panels/place_hooks.inl) lines 13–23 and 51–55.

I reused the same addresses 100 ms after a simulated change with no texture reload. The same expansion ID and selected tab survived. A normal load can take longer or reload the icons. Verify a direct load and a return through the main menu. Clear temporary state on the change event if it can carry over. Keep registered callbacks and the unique expansion ID counter.

**Selection after a failed tool change.** With a native tool selected, I simulated a click on a mod tool that failed. The resulting selection was empty. [plugin.cpp](../../src/plugin.cpp) lines 325–344 reads the earlier selection. [menu.h](../../src/construction/menu.h) lines 430–444 clears it before `finishClick` saves the current selection on lines 267–291. [recovery_test.cpp](../../tests/recovery_test.cpp) lines 254–274 sets the prior selection again after dispatch.

Decide whether a failed switch cancels the old tool. Document the result. Test from native selection through the full draw and callback sequence without an extra assignment. Never restore an old pointer after a menu rebuild or an exit.

## 4. Verification record

### Build and local tests

| Check | Result |
| --- | --- |
| Clean x64 builds | Both DLLs built with Visual Studio 2022, C++20, `/O2 /MT /W4 /WX` and the API 4 SDK. The extender assembly built with ML64. |
| Supplied tests | All 10 programs passed. They printed 103 PASS lines. The extra failure tests in sections 1–3 are separate. |
| Public interfaces | Both DLLs export `TsmPluginApiVersion`, `TsmPluginInit` and `TsmPluginStart`. The extender still supplies `Tesmio.BuildMenu` version 1. The demo tests include an older service table. |
| Binary comparison | The installed manual DLLs and the project build DLLs matched the clean builds after exclusion of the two build timestamps. Their full hashes differ. |
| Complete test packages | Two separate items contained one DLL and one configuration file each. The demo also contained 28 PNGs. The staged DLL hashes matched the test builds exactly. |
| Map calculation | Two runs took 0.341 and 0.637 ms for projection and clipping of 10,000 lines. These runs exclude drawing. In-game frame time is unknown. |

The supplied tests cover construction menus, panels, building sections, speed controls, canvas drawing, map projection and clipping, reports, icons, callback recovery and the demo. They use simulated game functions. The category keys and title lists for all 27 categories agree with [CATEGORIES.md](../api/CATEGORIES.md).

To repeat the standard checks, run these commands from a clean copy of this revision. Set `$sdk` to the TesmioLoader source directory that contains `tesmio_api.h`. Both build scripts use a sibling Earthworks checkout by default.

```powershell
.\scripts\build.ps1 -Sdk $sdk
.\scripts\build_demo.ps1 -Sdk $sdk
.\build\map_test.exe --timing
```

### Installed game files

The local game is Workers & Resources 1.2.0.9, Steam build 26953348. The two file hashes match the checks in [plugin.cpp](../../src/plugin.cpp) lines 346–350.

| File | SHA-256 |
| --- | --- |
| `SOVIET64.exe` | `3EB4649C01C6A4E01F86ACE3BD8135D6359EC3774CF93E17AB69C0F1B65E6D28` |
| `C3DDLL64.dll` | `3CDA80AB81BA3F30ACFB972C3C71CAF460FDC618548F9F87E88D0AAB2B96FA26` |
| Build SDK `tesmio_api.h` | `5DAAF51EC1F6A5F279868BB039F01719931DFBA0BE69312A75863073CEAC04A6` |

I found no mismatch in the 71 building sites, 69 associated call checks, 13 engine import and export pairs, three additional exports or the texture load slot. I also checked the declared bytes for menu, layout, panel, tab and speed functions. These checks cover files on disk. A second plugin can change a shared call after startup.

### Existing game log

**No new game session ran for this review.** The existing log from 2026-12-29 shows TesmioLoader 0.4.6 with the manual extender 1.26.4. The demo was off. The log shows two menu builds in one session. Each added one sidebar action, one electricity button, three heating buttons and six terrain tools. Each hid two native heating buttons. See log lines 89–90, 1289, 1379–1382, 25500 and 25583–25586.

The log includes HeatingRework 0.36.1, Earthworks Planning 0.16.115-r8-5b-short-notice, Custom Time 0.2.0, MoveNode 0.5.0, ModularFramework 0.5.1, Extra Tooltips 1.25.0-dev and Custom Fields Probe 0.9.11. It confirms registration activity only. It cannot confirm what appeared on screen or which action a click ran.

The game also logged write errors under `media_soviet/saved_last` at shutdown. I found no link to this mod. Check that the test installation can save and load a disposable republic before relying on reload results.

## 5. Tests before release

Use the [in-game checklist](../testing/IN-GAME-CHECKLIST.md), [demo guide](../testing/DEMO.md) and [top bar tests](../api/TOP_BAR.md) together. The results and frame time tables are blank. Use two disposable republics. Keep a log for each start. Record the game build, loader version, DLL versions and paths, active DLC, resolution, scale and window mode.

**Correct the starting conditions.** The local loader has the demo and Vehicle Production Manager off and MoveNode on. A9 expects Vehicle Production Manager. Start A requires MoveNode off. Record the initial settings and restore them after the tests. Verify the actual load order in each log.

| Test | Required result |
| --- | --- |
| Extender alone, then extender with demo | The game menus work without a dependent mod. With the demo, each control appears once. The test report appears once. The pointer works after the dialog closes. |
| Manual install and clean Workshop install | Use a separate test profile for each path. Verify the DLL path and version in the log. Test the Workshop item without manual DLLs or development icons that can hide missing files. |
| Upgrade and removal | Start with a manual copy or the old BuildMenu provider. Complete the documented change to one provider. Check the loaded path. Disable the extender and verify the behaviour of one dependent mod. |
| Construction and heating | Test both toolbar positions, two groups of 10 choices in five columns, remembered choices, a repeat click, quick group changes and a reload. Check the active icons in Earthworks. Test the missing-icon case in a test item. |
| Panels and buildings | Test the sidebar, Settings, minimap, all five custom tabs, long scrolling windows, repeated storage sections and the building action overflow menu. Click with a construction tool active. Check focus, Escape and resizing. |
| Top bar | Test Custom Time, native speeds, currency popups and weather indicators. Include a width below 1900 UI units. [TOP_BAR.md](../api/TOP_BAR.md) line 46 identifies a clipping risk. |
| Map and other plugins | Run starts A, B and C. Verify the previous draw target in each log. Check Heat Rework, Earthworks, Custom Fields and MoveNode together. Check the lines above and below windows. |
| Reload and performance | Run A9 both ways. Check old markings, tabs and expanded sections before selecting a new building. Record frame and line times at 0, 1,000 and 10,000 lines with the same camera. |

Repeat the relevant tests at 80% and 100% scale and at a larger supported scale. Record any DLC or plugin combination that remains untested. Keep the compatibility statement within the tested range.

## 6. Public information

- **Players.** Add separate Workshop and manual steps to the [README](../../README.md) and [Workshop description](../../workshop/WORKSHOP-DESCRIPTION.txt). Explain that a manual DLL takes precedence. Give the log entry that identifies the active copy. Include update, removal and the [BuildMenu transition](../../README.md#upgrade-from-buildmenu). State that the demo is optional.
- **Compatibility.** Give the tested game build and a loader release verified to discover Workshop plugins. API 4 identifies the plugin interface. Verify Workshop discovery separately. Explain where to look for missing controls after a game update.
- **Mod authors.** Link a versioned [API header](../../include/vanilla_ui_extender_api.h), [compatibility header](../../include/buildmenu_api.h) and working [example](../../demo/demo.cpp). Record the SDK source and revision. State the reuse terms for the headers and example. Include the deferred click timing and the retired satiety panel in the release notes.
- **Workshop page.** The staging script leaves existing metadata in place. It does not apply the full Workshop text or screenshots. Prepare a preview for the extender and identify which mod supplies each example. Use a working heating overlay in [image 6](../../workshop/screenshots/originals/06-overlays.png) and an operating plant in [image 7](../../workshop/screenshots/originals/07-building-window.png). The current images show a missing heating record and several plant warnings. [Image 2](../../workshop/screenshots/originals/02-settings-and-sidebar.png) shows an achievement warning that players could attribute to the extender. The English main menu says **Quit** in [image 1](../../workshop/screenshots/originals/01-main-menu.png).

**Recommended sequence.** Fix the two high-impact interface faults and the packaging checks first. Add the failure cases to the standard tests. Build a single candidate and verify its packages. Complete the game tests on that candidate. Use the resulting log, file hashes and screenshots for the release record.
