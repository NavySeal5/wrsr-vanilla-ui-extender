# In-game checklist for Vanilla UI Extender 1.29.2

Start with the [limits and placement checks](DEMO.md#menu-limits-and-placement-results-for-1290).
Repeat the [road tests](DEMO.md#road-tests-for-1280) to check compatibility.
See the [1.29.2 results](../releases/TEST-RESULTS-1.29.2.md) for the tests and the player report.

## Construction tests after a reload

Both reports on 31 December 2026 used game 1.2.0.9, Steam build 26953348,
TesmioLoader 0.4.6 and extender 1.29.0. The game completed at least two
loads in each session. Use a disposable republic for these tests.

**Read-only check with Republic MCP.** In a new process with extender 1.29.0,
the five game code checks and the engine check passed. The MoveNode 0.5.0
record at DLL offset 73380 held `editpaths`. Its flag at +2B5 was zero.
Its icon was `editor/tool_edit_paths.png`. The texture at +58 had the
expected C3D method table. Ten footpath lamps were in the network list.
All ten had colour −1. This sample cannot identify the next model in the
earlier process. Module Framework 0.6.1 had changed from 9081DBB65EEF to
C54C026A5426 between sessions. Record the active version for each new test.

- [ ] With 1.29.2, open a large menu and change groups. Check the icons
      before and after a reload. Repeat the preview tests below with a mix
      of highlighted roads and footpaths. Compare frame times in the same view.

### Coal processing plant at 09:18:23

The player selected a plant for construction. The last tooltip was for
`DLC3_coal_processing` at 09:18:21.949. The log does not confirm the click.
The game had completed the second load at 09:18:02.175.

The failure was in `C3D_MATERIAL::SaveOriginalValues` at `C3DDLL64.dll+9E1B0`.
The game called it from 5B3D5E with material 3F800000B3000000.
The index was 10 and the offset was 8C0 in the network model list at 9E1030.
The log does not identify the model or the cause of the invalid address.

Since version 1.29.1, the extender checks the source list at 9E1018 before the transfer at
3360BF. It skips a model with an invalid material when the game requests
a colour change. It also removes that mesh from the shadow list for this
frame. The check cannot detect damage that occurs after the transfer.

- [ ] Check the loader log for `network model transfer chains to`.
- [ ] From a new game process, load the test world. Select the base game
      plant and the DLC 3 plant in turn. Move each preview near a road,
      a footpath and a conveyor. Check the connections and shadows. Cancel
      the preview. Select the plant again and place it.
- [ ] Load a save in the same process. Repeat the test. Then repeat after
      a return to the main menu. Record the active tool and building from
      any `skipped a network model` entry. Check for missing models.

Keep the logs and save in the private folder `build/crash-20261231-091823`.

### Edit paths at 09:10:33

The owner had fitted coal mine modules and was building residences. The owner recalls moving to the footpath tool.

- SOVIET64.exe 1.2.0.9, Steam build 26953348, SHA-256 prefix 3eb4649c01c6. Vanilla UI Extender 1.29.0 and Module Framework 0.6.1 (9081DBB65EEF) were active.
- The game called a texture method at 3A1675 with RAX BF148A9300000000. The stack included 9AFC9. In the installed extender (681870639976), RBX holds the tool on the normal draw path. RBX matched the address that MoveNode 0.5.0 logged for **Edit paths** on all three loads.
- MoveNode copies `terrain_level3` once. The game sets its flag at +2B5 to zero. This selects the tool icon at +58. MoveNode clears the icon pointer only on the first copy. A stale icon is likely. The log does not contain the flag at the time of the fault.
- The last new section labels were for Ships. The tooltip logger records each caller and string pair once. It had already recorded Footpaths at 09:04:41. These entries cannot confirm the last click.
- [ ] In a disposable world, open Pedestrians directly. Then move from Aircraft across Ships to Pedestrians. Test hover, selection and placement separately.
- [ ] After a reload, check **Edit paths** in Roads and Pedestrians. Check the icon and the click. Repeat with both coal mine modules. Record the tool, texture source and menu number from any `invalid tool texture` or `invalid panel texture` entry.

Private evidence is in the Module Framework checkout under `build/crash-20261231-091033`. Keep the save and logs private.

## Dam menu

- [ ] With Waterworks and the demo enabled, open **Electricity → Dams**.
      Check the order **2 → Dam → 3**. Click each button and check its action.
- [ ] With the demo alone on the extender, check for **2 → 3** in the same section.
- [ ] In both tests, check that **1** and **4** remain in Plumbing.

Do the game starts in the sequence A, B, C. Do the line load test in section 5 in game start A.
Write the results in the table at the end. Section 5 has its own table.

## 1. Preparation
Close the game. Use version 1.29.2 of both the extender and the demo.
If the test build is already installed, start at **Launcher settings** below.
Use `./scripts/prepare_test.ps1 -Check` for a read-only check of the installed files.
The commands below use the game folder `D:\SteamLibrary\steamapps\common\SovietRepublic`.
The loader reads both DLLs from `tesmioloader\plugins`. The demo icons come from
`media_soviet\workshop_wip\9100000042`.

```powershell
.\scripts\build.ps1
.\scripts\build_demo.ps1
.\scripts\prepare_test.ps1
.\scripts\prepare_test.ps1 -Check
```

Run the commands from the project directory. See the [SDK instructions](../../README.md#source-and-license)
if you use a different header directory.
The scripts accept `-Sdk`
and `-VS` for the builds and `-Game` for installation. Use the same build
for all tests. Keep both build manifests with the results.

### Launcher settings

Record the initial plugin switches, log setting, UI scale, display mode and frame limit.
Restore them when the tests are complete.

- For starts A, B and C, set `VerboseLogging=1` under `[Logging]` in
  `VanillaUIExtender.ini` beside the active DLL. Check for
  `Vanilla UI Extender VerboseLogging=1` in the loader log after each start.
- Enable **Vanilla UI Extender** and **Vanilla UI Extender Demo**.
- Disable **MoveNode** for starts A and B. Enable it for C.
- Enable **Vehicle Production Manager** for A9 if installed. If it is absent,
  record that part as untested. Still check A and B on the sidebar.
- For the compatibility tests, use HeatingRework, Earthworks Planning,
  Custom Fields, Custom Time and ModularFramework. Record unavailable mods.
- Keep any old BuildMenu provider off. Test the extender alone in a separate
  start if you need to check the native controls without dependent mods.

1. Check that the game folders `media_soviet\gui` and
   `media_soviet\editor` contain no old `vue_demo` icons.
2. Make a disposable republic. Do not save over a republic that you want to keep.
3. Make a second disposable republic for check A9. Include a completed building in it.
4. Put these items in the first republic.
   - One completed small or large heating plant, connected to a heating network with pipes.
   - One completed warehouse with several storage blocks (a long window that scrolls).
   - One field building with a road connection (for Custom Fields).
   - One Earthworks site with a visible wireframe.
5. Put these items near each other.

After each start, save a copy of `tesmioloader\tesmioloader.log` before the next start.
Record the loader, plugin versions, DLC and window mode in section 6.

## 2. Game start A at 100% UI scale
Keep `MoveNode` disabled. Set the UI scale to 100%.

### A1. Problem report
1. Start the game.
2. Check that no **Mod problems** dialog opens. Do not load a republic.
3. Select **UI Extender Demo** above **Quit** in the main menu.
4. Close the demo dialog.
5. Wait in the main menu.

After 60 menu frames, **Mod problems** shows **Vanilla UI Extender Demo**, `This is a test message. No mod has a problem.`
and `Found at the game function: VanillaUIExtenderDemo.dll`. The dialog is in front of the game.
Record the window mode (full screen or window) in the table.

6. Close the dialog.
7. Do steps 3 and 4 again.

The pointer and the menu must operate. **Mod problems** must stay closed.

[ ] Pass  [ ] Fail

### A2. Icons
1. Load the first republic.
2. Check the left sidebar for a teal **A** and the game icon for lines (button B).
3. Hold the pointer on each of the two icons.
4. Open the blue list category after Terrain tools.
5. Select **Vanilla UI Extender Demo**.
6. In the log, search for `Vanilla UI Extender icon`.

Check both sidebar titles. Check that icons **10**, **11** and **12** appear.
The paths for the demo PNG files in the log must contain `workshop_wip\9100000042`.
The line for `maintab_vue_demo_b.png` says `is the game file editor/maintab_lines.png`.
The log has no `Vanilla UI Extender cannot load` line.

[ ] Pass  [ ] Fail

### A3. Settings buttons
1. Open Settings in the game.
2. Find **S** and **H** after the game icons in the **Other** row.
3. Move the pointer slowly between them. Check for one highlight and one tooltip.
4. Click on each side of the common edge. Close each dialog before the next click.
5. Click the last native icon. Check that only the native action runs.
6. Open a page of Settings.

The first line of the dialog must agree with the tooltip.
Check for **S   Settings** and **H   Help** in the respective dialogs.
One click must open one dialog. Neither button must appear on the next page.
Check for `clicked vue_demo_s` and `clicked vue_demo_help` in the loader log.

[ ] Pass  [ ] Fail

### A4. Drawing tools in a building section
1. Before you open a demo section, check that the map has no yellow square.
2. Select the completed heating plant.
3. Open **Demo - Building details** if it is closed.
4. Check for a green rectangle, an orange line, an **H** image and the **Demo click** button.
5. Hold the pointer on **Demo click**.
6. Click **Demo click** two times.
7. Select the warehouse.
8. Open **Demo - Building details**.
9. Scroll until the window edge hides part of the button.
10. Click immediately outside the visible area, where the hidden part of the button is.
11. Click the visible part.
12. Select a construction tool. If the building window closes, open it again while the tool is active.
    If you cannot have both, record "not possible" and continue.
13. Click **Demo click**.
14. Click a native button in the window.

Check that no item covers text or the next section. The button label must be in the centre.
The tooltip must show `Vanilla UI Extender Demo button`.
`Button clicks` increases by one for each visible click. It does not change in step 10.
The tool does not build. The native button operates.
The two clicks in step 6 must add two log entries with `button in building section count=`.

[ ] Pass  [ ] Fail

### A5. Drawing tools in a tab
1. Open **Economy and trade**.
2. Check that **E** is directly after the last game tab.
3. Select **E**.
4. Check the rectangle, the line, the **H** image and **Demo click**.
5. Hold the pointer on **Demo click**.
6. Click **Demo click** two times.
7. Select a game tab.

Check the label and tooltip as in A4. The **Button clicks** count in the tab must increase by two.
The log must have two new entries with `button in economy tab count=`. The game tab must operate.

[ ] Pass  [ ] Fail

### A6. Map layer
1. Select the heating plant.
2. Open **Demo - Building details**. Find the yellow square and **Demo map layer**.
3. Move the camera.
4. Turn the camera.
5. Zoom in and out.
6. Put part of the square behind the camera.
7. Open a game window above the square.
8. Select the warehouse and open its demo section.

Check that the square (100 m) stays around the building. The visible part of each line stays correct.
The game window covers the square. The text shows above the interface. The square moves in step 8.
The square is flat, so a slope can hide part of it.

In start A only, do section 5 now. Then continue with A7.

[ ] Pass  [ ] Fail

### A7. Map order with other mods
Use these steps in all three starts. Check the result for the applicable start in the table.

1. Keep the square visible.
2. Open **Overlays**, then select a Heat Rework overlay in the **Heating** group.
3. Make Heat Rework lines cross the square.
4. Show the Earthworks site near the square.
5. Select the field building.
6. Press **Ctrl+T** (the draw key in the installed `CustomFields.ini`).
7. Paint a field across the square.
8. Press **Esc**.

All three mods must draw. Check that the Earthworks wireframe is above the square.
Game windows must cover the Heat Rework and Earthworks lines. **Demo map layer** must stay visible.
Check the log for `accepted map layer vue_demo.square`.

| Start | Check at the intersection | Check in the loader log |
| --- | --- | --- |
| A | The Heat Rework lines and the field outline are above the square. | `map draw call relay chains to` includes `HeatingRework.dll`. |
| B | The square is above the Heat Rework lines. Record the position of the field outline. | `Vanilla UI Extender map draw call chains to the game` and `HeatingRework overlay chains to CustomFields.dll` |
| C | Check that the square and the other layers remain visible with MoveNode active. Record the order. | Do the MoveNode checks in section 4. |

[ ] Pass  [ ] Fail

### A8. 80% UI scale
1. Set the UI scale to 80%.
2. Do A3 again.
3. Do A4 steps 2 to 14 again.
4. Do A5 again.
5. Do A6 steps 1 to 7 again.

Check for the same results. A click must not start construction or change a map filter.

[ ] Pass  [ ] Fail

### A9. Reload of a republic
Start in the first republic. Do steps 1 to 7 for each load in the table.
Then do the extra reload check below.

| Load | Action in step 3 | Result |
| --- | --- | --- |
| Direct | Open Settings. Load the second republic from the open panel. | [ ] Pass [ ] Fail |
| Through the main menu | Return to the main menu. Check for one **UI Extender Demo** entry. Load the first republic. | [ ] Pass [ ] Fail |

1. Select a completed building. Open **Demo - Building details**.
2. Click **Map lines** until it shows **Map lines: 10000**.
   Wait for the timing values. Check the square, label and cyan lines.
3. Close the building window. Do the load in the table.
4. Before you select a building, look at the old map position.
   The square, **Demo map layer**, timing label and cyan lines must all be absent.
5. Select a completed building and open **Demo - Building details**.
   The square must appear at this building. Check for **Map lines: 0** and no cyan lines.
   The timing label must first show **measuring**, then a new average for zero lines.
6. Check the icons and **Demo click**. Each demo button must appear once in the sidebar,
   panels and construction menu. The **Mod problems** dialog must stay closed.
7. After the direct load, check for **A**, **B** and the Vehicle Production Manager button if enabled.
   Check for a new `sidebar inserted` line in the log. There must be no `skipped sidebar` line.

**Extra reload check**

1. Select **E** and expand a building section. Load the second republic directly.
2. Open Economy and trade. Check for the native panel content.
3. Select a building. Check that the section is closed.
4. Save the disposable republic under a new name. Load it and check the log for write errors.

[ ] Pass  [ ] Fail

### A10. Construction, speed controls and panel edges

1. With HeatingRework active, check both heating pipe groups. Each group has
   two rows of five choices. Test both toolbar positions.
2. Choose a pipe. Check its icon on the parent. Cancel the tool and click
   the parent again. Change groups quickly. Confirm the selected tool each time.
3. Start and stop an Earthworks tool. Check its active and normal icons.
4. With Custom Time active, test the native speeds and each added speed.
   Check currency popups, weather and the population indicators.
5. Open each panel in [the demo guide](DEMO.md). Test the minimap,
   scrolling, a building with several storage sections and the **H** action.
   Check Escape, focus and window resizing while a tool is active.
6. Repeat A3 at a larger supported scale. Check the top bar at a width
   below 1900 UI units. Record any clipping.

[ ] Pass  [ ] Fail  [ ] Partly tested

## 3. Game start B with reverse load order
The loader has no load order setting. The loader source loads and starts plugins by file name.
The extender patches the map call when the demo registers its layer. Thus the demo file name sets the order.
The log of the installed loader 0.4.6 shows the same alphabetical order, also for Workshop plugins.
The loader enables a plugin that has no line in `tesmioloader.ini`. Thus the renamed file loads.

1. Close the game.
2. In `tesmioloader\plugins`, rename `VanillaUIExtenderDemo.dll` to `0VanillaUIExtenderDemo.dll`.
3. Start the game and load the first republic.
4. In the log, search for `chains`.
5. Do A6 and A7. Use row B in the A7 table.
6. Close the game.
7. Rename the file to `VanillaUIExtenderDemo.dll`. Do this step also if a check fails.

If the log does not confirm the reverse order, record "not done".

[ ] Pass  [ ] Fail

## 4. Game start C with MoveNode enabled
MoveNode (Workshop item 3845605198) changes the same map call.

1. In the launcher, enable **MoveNode**.
2. Start the game and load the first republic.
3. In the log, search for `nodemove` and `map draw`.
4. Do A6 and A7. Use row C in the A7 table.
5. Press **N** to start **Edit paths**. Check that its hint boxes show.
6. Close the game.
7. Restore the initial plugin switches.
8. Restore the initial UI scale, display mode and frame limit.

Check that the square and the hint boxes show. The log must contain neither
`hint boxes: the call at +0x4A8FC7 is not the one expected` nor `map layers unavailable`.

[ ] Pass  [ ] Fail

## 5. Frame time with 0, 1000 and 10,000 map lines
Do this check in game start A, after A6. Set the UI scale to 100%.
The demo measures the time between two frames and the time of the line call.
Vertical sync or a frame limit hides the cost. If the game has such a setting, set it to off
for this check. Set it back after the check.

1. Stay in the first republic. Record the current position in the loader log.
2. Select the heating plant and open **Demo - Building details**. Close the building window.
3. Set the camera so that the full yellow square is in view. Do not move the camera again
   until the end of this check.
4. Pause the game.
5. Select the heating plant and open **Demo - Building details**.
6. Click **Map lines** until it shows **Map lines: 1000**.
7. Close the building window immediately.
8. Wait for three new log entries for the selected count, for example `map lines=1000`.
9. Wait 10 seconds more. Then read the line below **Demo map layer** and write it in the table.
   The first log lines can include frames with the building window open.
10. Do steps 5 to 9 again for **10000**.
11. Do steps 5 to 9 again for **0**.

Check that the cyan lines fill the square at 1000 and at 10000. At 0 there must be no cyan lines.
The map text shows the selected count.
The plan gives no pass limit. You decide if the frame time is acceptable.

| Map lines | Frame time (ms) | Lines call time (ms) | Notes |
| --- | --- | --- | --- |
| 0 | | | |
| 1000 | | | |
| 10000 | | | |

[ ] Acceptable  [ ] Not acceptable

## 6. Results
Check for game version 1.2.0.9 in the main menu. Check the loader log for version 1.29.2
of **Vanilla UI Extender** and **Vanilla UI Extender Demo**. Record the actual versions.
Include the other plugin versions, DLC and window mode in the notes.

| Start | Game | Loader | Extender | Demo | UI scale | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| A | | | | | 100% | |
| A | | | | | 80% | |
| B | | | | | | |
| C | | | | | | |

## 7. Separate installation tests before publication

Use an isolated installation for each test. Keep the development folders intact.

- [ ] Run the extender alone. Check native menus and the absence of demo controls.
- [ ] Register more than 64 buttons across several construction categories.
      Keep each category below 128 items, including game buttons. Check the
      section titles, category names and sidebar labels. Click buttons from
      the first and last groups. Reload the republic and repeat.
- [ ] Register 110 choices on nine construction buttons in one test mod.
      Add 20 choices on a button in a second mod. Check the icons and click
      the first and last choices in each mod. Reload the republic and repeat.
      Reverse the plugin order and repeat the test.
- [ ] Enable the demo, set `VerboseLogging=0` and restart. Load a republic.
      Check for the setting and hook chains in the log. Check that the extender
      omits successful icon paths, registrations and general menu counts.
      Building filter counts always appear when the filter runs. Run A1 and
      check that the log still contains the problem report.
- [ ] Use a local test mod that replaces a native button. Omit a choice icon
      from its test folder. Check the log for the missing file. The native
      button must remain available. Restore the icon and restart the game.
      Check that all choices work and the native button disappears.
      Keep subscribed files and native game files unchanged.
- [ ] When a Workshop test copy is available, use it without manual DLLs or development icons.
      Verify the DLL and PNG paths under the subscribed items. Check both versions.
- [ ] Switch from a manual copy to a Workshop copy. Check which DLL loads.
      Test the change from BuildMenu with one provider enabled.
- [ ] Disable the extender. Check that the game can reload the disposable
      republic and that dependent mods give the expected warnings.
- [ ] Record enabled DLC, resolution, scale, loader options and all plugin versions.
      Record unavailable combinations as untested.

## 8. Waterworks building choices

Results for the manual installation on 2026-12-30 with game 1.2.0.9 and Vanilla UI Extender 1.27.0.
The tested DLL had SHA-256 `7C9E374DA0B1529C06ADE059A2C09316F568D67D249AE7102C1FDFC83F41B99C`.

- [x] Check the loader log for 10 hidden choices in `electric` and zero invalid groups.
- [x] Check the active menu. All 10 control houses were absent. The seven other choices and the Dam button remained.
- [x] Reload the republic. The player confirmed that reload worked.
- [x] Place a dam. The player confirmed that placement worked.
