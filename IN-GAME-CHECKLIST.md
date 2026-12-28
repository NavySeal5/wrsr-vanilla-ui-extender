# In-game checklist for Vanilla UI Extender 1.26.4

Do the game starts in the sequence A, B, C. Do the line load test in section 5 in game start A.
Write the results in the table at the end. Section 5 has its own table.

## 1. Preparation
Close the game. Use version 1.26.4 of both the extender and the demo.
The commands below use the game folder `D:\SteamLibrary\steamapps\common\SovietRepublic`.
The loader reads both DLLs from `tesmioloader\plugins`. The demo icons come from
`media_soviet\workshop_wip\9100000042`.

```powershell
Set-Location D:\dev\wrsr-vanilla-ui-extender
.\build.ps1          # builds and tests the extender
.\build_demo.ps1     # builds and tests the demo and its icons
.\stage.ps1 -Demo    # to workshop_wip\9100000042 (demo DLL and icons)
$plugins = 'D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader\plugins'
Copy-Item .\build\VanillaUIExtender.dll, .\build\VanillaUIExtenderDemo.dll $plugins -Force
```

The scripts accept `-Sdk` and `-VS` (build) or `-Game` and `-Id` (stage).

1. Enable both plugins. Check that the game folders `media_soviet\gui` and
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
3. Select **UI Extender Demo** above **Exit** in the main menu.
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

### A3. Settings button
1. Open Settings in the game.
2. Find **S** after the game icons in the **Other** row.
3. Hold the pointer on **S**.
4. Click **S**.
5. Close the dialog.
6. Open a page of Settings.

The tooltip must show **Settings**. One dialog must open. **S** must be absent on the page.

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
Do steps 1 to 7 for each load in the table. Use the first republic for the initial test.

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
7. After the direct load, check for **A**, **B** and the Vehicle Production Manager button.
   Check for a new `sidebar inserted` line in the log. There must be no `skipped sidebar` line.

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
MoveNode is installed (Workshop item 3845605198). It is disabled. It patches the same map call.

1. In the launcher, enable **MoveNode**.
2. Start the game and load the first republic.
3. In the log, search for `nodemove` and `map draw`.
4. Do A6 and A7. Use row C in the A7 table.
5. Press **N** to start **Edit paths**. Check that its hint boxes show.
6. Close the game.
7. Disable **MoveNode** again.
8. Set the UI scale to your usual value.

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
Check for game version 1.2.0.9 in the main menu. Check the loader log for version 1.26.4
of **Vanilla UI Extender** and **Vanilla UI Extender Demo**. Record the actual versions.
Include the other plugin versions, DLC and window mode in the notes.

| Start | Game | Loader | Extender | Demo | UI scale | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| A | | | | | 100% | |
| A | | | | | 80% | |
| B | | | | | | |
| C | | | | | | |
