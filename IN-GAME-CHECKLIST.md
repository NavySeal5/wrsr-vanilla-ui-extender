# In-game checklist: Vanilla UI Extender 1.25.1

Do the game starts in the sequence A, B, C. Do the line load test in section 5 in game start A.
Write the results in the table at the end. Section 5 has its own table.

## 1. Preparation
Paths:

- Game: `D:\SteamLibrary\steamapps\common\SovietRepublic`
- Loader log: `<game>\tesmioloader\tesmioloader.log`. Make a copy after each game start.

The commands are necessary for version 1.25.1. They put the new `VanillaUIExtender.dll` and
`VanillaUIExtenderDemo.dll` in `tesmioloader\plugins`, `workshop_wip\9100000040` and `9100000042`.
These files include the line load test in section 5.

```powershell
cd D:\dev\wrsr-vanilla-ui-extender
.\build.ps1          # builds and tests the extender
.\build_demo.ps1     # builds and tests the demo and its icons
.\stage.ps1          # to workshop_wip\9100000040
.\stage.ps1 -Demo    # to workshop_wip\9100000042 (demo DLL and icons)
$plugins = 'D:\SteamLibrary\steamapps\common\SovietRepublic\tesmioloader\plugins'
Copy-Item .\build\VanillaUIExtender.dll, .\build\VanillaUIExtenderDemo.dll $plugins -Force
```

The scripts accept `-Sdk` and `-VS` (build) or `-Game` and `-Id` (stage).

1. Close the game before you copy a DLL.
2. Make a disposable republic. Do not save over a republic that you want to keep.
3. Make a second disposable republic for check A9.
4. In the first republic, supply these items:
   - One completed small or large heating plant, connected to a heating network with pipes.
   - One completed warehouse with several storage blocks (a long window that scrolls).
   - One field building with a road connection (for Custom Fields).
   - One Earthworks site with a visible wireframe.
5. Put these items near each other.

## 2. Game start A: installed setup, 100% UI scale
Keep `MoveNode` disabled. Set the UI scale to 100%.

### A1. Problem report
1. Start the game.
2. Check that no **Mod problems** dialog opens. Do not load a republic.
3. Select **UI Extender Demo** above **Exit** in the main menu.
4. Close the demo dialog.
5. Wait in the main menu.

Expected: after approximately one second, **Mod problems** shows **Vanilla UI Extender Demo**, `This is a test message. No mod has a problem.`
and `Found at the game function: VanillaUIExtenderDemo.dll`. The dialog is in front of the game.
Record the window mode (full screen or window) in the table.

6. Close the dialog.
7. Do steps 3 and 4 again.

Expected: the pointer and the menu operate. **Mod problems** does not open again.

[ ] Pass  [ ] Fail

### A2. Icons
1. Load the first republic.
2. Check the left sidebar for a teal **A** and the game icon for lines (button B).
3. Hold the pointer on each of the two icons.
4. Open the blue list category after Terrain tools.
5. Select **Vanilla UI Extender Demo**.
6. In the log, search for `Vanilla UI Extender icon`.

Expected: all demo icons show. The titles show. The log paths contain `workshop_wip\9100000042`.
The line for `maintab_vue_demo_b.png` says `is the game file editor/maintab_lines.png`.
The log has no `Vanilla UI Extender cannot load` line.

[ ] Pass  [ ] Fail

### A3. Settings button
1. Open Settings in the game.
2. Find **S** in the **Other** row.
3. Hold the pointer on **S**.
4. Click **S**.
5. Close the dialog.
6. Open a page of Settings.

Expected: the tooltip is **Settings**. One dialog opens. **S** is absent on the page.

[ ] Pass  [ ] Fail

### A4. Drawing tools in a building section
1. Before you open a demo section, look at the map. Expected: no yellow square.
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

Expected: no item covers text. The tooltip is `Vanilla UI Extender Demo button`.
`Button clicks` increases by one for each visible click. It does not change in step 10.
The tool does not build. The native button operates.
The log has `Vanilla UI Extender Demo button in building section count=`.

[ ] Pass  [ ] Fail

### A5. Drawing tools in a tab
1. Open **Economy and trade**.
2. Check that **E** is directly after the last game tab.
3. Select **E**.
4. Check the rectangle, the line, the **H** image and **Demo click**.
5. Hold the pointer on **Demo click**.
6. Click **Demo click** two times.
7. Select a game tab.

Expected: the results are the same as in A4. The log has `button in economy tab count=`.
The game tab operates.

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

Expected: the square (100 m) stays around the building. The visible part of each line stays correct.
The game window covers the square. The text shows above the interface. The square moves in step 8.
The square is flat, so a slope can hide part of it.

[ ] Pass  [ ] Fail

### A7. Map order with other mods
The log of 2026-12-25 shows this call chain: extender, then Heat Rework, then Custom Fields.

1. Keep the square visible.
2. Open **Overlays**, then select a Heat Rework overlay in the **Heating** group.
3. Make Heat Rework lines cross the square. Expected: the Heat Rework lines are above the square.
4. Show the Earthworks site near the square. Expected: the wireframe is above the square.
5. Select the field building.
6. Press **Ctrl+T** (the draw key in the installed `CustomFields.ini`).
7. Paint a field across the square.
8. Press **Esc**.

Expected: the field outline is above the square. All three mods draw. Game windows cover the lines
of Heat Rework and Earthworks. **Demo map layer** stays visible.
The log has `map draw call relay chains to` with `HeatingRework.dll`, and `accepted map layer vue_demo.square`.

[ ] Pass  [ ] Fail

### A8. 80% UI scale
1. Set the UI scale to 80%.
2. Do A3 again.
3. Do A4 steps 2 to 14 again.
4. Do A5 again.
5. Do A6 steps 1 to 7 again.

Expected: the same results. A click does not start construction or change a map filter.

[ ] Pass  [ ] Fail

### A9. Reload of a republic
1. Load the second republic.
2. Check each demo button in the left sidebar, the panels and the construction menu.
3. Before you open a demo section, look at the old map position.
4. Select a building and open **Demo - Building details**.
5. Check the icons and **Demo click**.
6. Open Settings in the game.
7. With the Settings panel open, load the second republic from there.
8. Check the left sidebar for button A, button B and the Vehicle Production Manager button.
9. In the log, search for `Vanilla UI Extender sidebar`.

Expected: each button shows one time. In step 3, the square can show at the old position. This is normal.
In step 4, the square moves to the new building. No **Mod problems** dialog opens.
In step 8, the three buttons show. The log has a new `sidebar inserted` line after the load in step 7.
It has no `skipped sidebar` line.

[ ] Pass  [ ] Fail

## 3. Game start B: reverse load order
The loader has no load order setting. The loader source loads and starts plugins by file name.
The extender patches the map call when the demo registers its layer. Thus the demo file name sets the order.
The log of the installed loader 0.4.6 shows the same alphabetical order, also for Workshop plugins.
The loader enables a plugin that has no line in `tesmioloader.ini`. Thus the renamed file loads.

1. Close the game.
2. In `tesmioloader\plugins`, rename `VanillaUIExtenderDemo.dll` to `0VanillaUIExtenderDemo.dll`.
3. Start the game and load the first republic.
4. In the log, search for `chains`.
5. Do A6 and A7 again.
6. Close the game.
7. Rename the file to `VanillaUIExtenderDemo.dll`. Do this step also if a check fails.

Expected log: `Vanilla UI Extender map draw call chains to the game`, and
`HeatingRework overlay chains to CustomFields.dll`. All three mods draw.
The square is now above the Heat Rework lines. The Earthworks wireframe stays above the square.
If the first log line is different, the order did not change. Then record "not done".

[ ] Pass  [ ] Fail

## 4. Game start C: MoveNode enabled
MoveNode is installed (Workshop item 3845605198). It is disabled. It patches the same map call.

1. In the launcher, enable **MoveNode**.
2. Start the game and load the first republic.
3. In the log, search for `nodemove` and `map draw`.
4. Do A6 and A7 again.
5. Press **N** to start **Edit paths**. Check that its hint boxes show.
6. Close the game.
7. Disable **MoveNode** again.
8. Set the UI scale to your usual value.

Expected: no `hint boxes: the call at +0x4A8FC7 is not the one expected` line.
No `map layers unavailable` line. The square and the hint boxes show.

[ ] Pass  [ ] Fail

## 5. Line load test: frame time with 0, 1000 and 10,000 map lines
Do this check in game start A, after A6. Set the UI scale to 100%.
The demo measures the time between two frames and the time of the line call.
Vertical sync or a frame limit hides the cost. If the game has such a setting, set it to off
for this check. Set it back after the check.

1. Load the first republic.
2. Select the heating plant and open **Demo - Building details**. Close the building window.
3. Set the camera so that the full yellow square is in view. Do not move the camera again
   until the end of this check.
4. Pause the game.
5. Select the heating plant and open **Demo - Building details**.
6. Click **Map lines** until it shows **Map lines: 1000**.
7. Close the building window immediately.
8. Wait until the log has 3 lines with `map lines=1000`.
9. Wait 10 seconds more. Then read the line below **Demo map layer** and write it in the table.
   The first log lines can include frames with the building window open.
10. Do steps 5 to 9 again for **10000**.
11. Do steps 5 to 9 again for **0**.

Expected: the cyan lines fill the square at 1000 and at 10000. At 0 there are no cyan lines.
The map text shows the selected count.
The plan gives no pass limit. You decide if the frame time is acceptable.

| Map lines | Frame time (ms) | Lines call time (ms) | Notes |
| --- | --- | --- | --- |
| 0 | | | |
| 1000 | | | |
| 10000 | | | |

Section 5: [ ] Acceptable  [ ] Not acceptable

## 6. Results
Game version: the main menu shows it (expected 1.2.0.9). Extender version: the log line
`plugin   Vanilla UI Extender` (expected 1.25.1).

| Game start | Game version | Extender version | UI scale | Notes |
| --- | --- | --- | --- | --- |
| A | | | 100% | |
| A | | | 80% | |
| B | | | | |
| C | | | | |
