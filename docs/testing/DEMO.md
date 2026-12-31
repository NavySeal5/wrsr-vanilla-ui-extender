# Vanilla UI Extender Demo

## Menu limits and placement results for 1.29.0

1. Enable the extender and the demo. Check that the loader log shows the
   version under test for both plugins. Load a disposable republic.
2. Open **Economy and trade → E**. Below the click counter, check for
   **Choices per button 128** and **Shared choices    No fixed limit**.
   The shared limit applies to all plugins together.
3. Check the **Menu builds** count. It must be at least 1. Check for
   **Button 5    Present**. The tab must have no **Open demo button 5**
   control. Open **Plumbing → Water**. Click **5** and close its dialog.
4. Open and close the construction menu. The count must stay the same
   until the game builds the menu again. Reload the save directly. Check
   that the count increases and button 5 appears only once.
5. If the category is full, check for **Category full** on the E tab.
   Click **Open demo button 5**. It must open the same dialog. The control
   must disappear when a later menu build adds button 5.

The local demo test simulates a full category and recovery. You do not
need to install extra mods to fill the menu. A rejected registration can
mean that another plugin owns button 5. The demo hides the extra control
in this case and when it cannot confirm the result. Extenders before 1.29
omit the new report.

## Road tests for 1.28.0

Use a disposable republic. The demo changes the Roads menu. Shortcuts
activate real road tools. A click on the map can start construction.

### Start and check the tool display

1. Enable Vanilla UI Extender and Vanilla UI Extender Demo in TesmioLoader.
   For the first test use only these two plugins. Keep all required save dependencies.
   Start the game. Check for version 1.28.0 or later of both plugins in the loader log.
2. Load the republic. Look near the top centre of the map. The dark demo
   panel must show **Tool none** when no game tool is selected.
3. Open **Roads / vehicles → Roads**. Check that **Before** and **After**
   increase together and **Errors** stays at 0. Check for **21 Applied**,
   **22 Applied**, **Hide panel Applied** and **Panel road absent**.
4. Open the original asphalt dropdown. Select asphalt, gravel and mud in turn.
   Check for `road_asphalt`, `road_gravel` and `road_mud` in the panel.
   Press Escape to cancel each tool. Check for **Tool none**.

### Check shortcuts and icons

5. Open **Vanilla UI Extender Demo → Road shortcuts**. Click each blue button.
   Check the tool ID and **Last** number. Expect **OK** for an available tool.

   | Button | Tool | Expected ID |
   | --- | --- | --- |
   | 18 | Asphalt | `road_asphalt` |
   | 19 | Gravel | `road_gravel` |
   | 20 | Mud | `road_mud` |

6. Compare the preview and cost for the same route with each original tool.
   Cancel the preview with Escape. Place a short test road. Check that only
   the intended road appears. If a road is locked, check for **Blocked**
   and confirm that the shortcut cannot start that road.
7. Check the original gravel choice in Roads. Its **19** icon must be orange
   when inactive and green when gravel is active. The blue shortcut stays blue.

### Check the native dropdown and reload

8. Open the original asphalt dropdown. Check that panel road is absent and
   that the two purple choices **21** and **22** are last, once each.
   Select each choice. Expect **Last 21 OK** and **Last 22 OK**.
   **Clicks** increases once per click on 18 to 22. Choices 21 and 22 only
   record the click. Check that the other original roads still work.
9. Hover over the separate **6** button. Check that **16** and **17** still
   open their own dialogs. Close each dialog before the next click.
10. Reload directly. Repeat from the main menu. The last click must clear,
    **Errors** must stay at 0, and all three edits must show **Applied**.
    Check for duplicate buttons. The draw counters restart and can already
    have increased when the map appears.
11. Repeat with Heat Rework, Waterworks and then both. Check that their
    controls still work. Record the mod versions and plugin order.
12. Exit. Disable only the demo and restart. Check that the panel, shortcuts
    and choices 21 and 22 disappear. Check that the original gravel icon
    and panel road return in the same republic.

For a failure, record the step, a screenshot and the matching lines from
`tesmioloader/tesmioloader.log`. Search for `Vanilla UI Extender Demo`.

## Other demo tests

Use the [in-game checklist](IN-GAME-CHECKLIST.md) for the installation and the test sequence.
From the project root, run `./scripts/build_demo.ps1` with the same `-Sdk` and `-VS` options as `./scripts/build.ps1`.
This builds and tests the demo separately from the extender.

The loader reads both DLLs from `tesmioloader/plugins`. Use `./scripts/stage.ps1 -Demo` to put
the icons in `media_soviet/workshop_wip/9100000042`. No Workshop download is necessary.
Open **Electricity → Dams**. Waterworks uses the shared `waterworks.dams`
section. Check for **2 → Dam → 3**. Without Waterworks, expect **2 → 3**.

## Buttons and panels

Use [A1](IN-GAME-CHECKLIST.md#a1-problem-report) for the main menu dialog and the problem report.
Use [A2](IN-GAME-CHECKLIST.md#a2-icons) to check the icons and their source.

In a disposable republic, click **B** in the left sidebar and close its dialog.
Click **A** and close its dialog. Check that Settings, Population statistics and Economy and trade still open.

Check the [seven locations](../api/README.md#extra-buttons). Open each panel in turn.
Select E, V, L, O and R in their respective panels.
Check that the demo text replaces the game controls below the icons.
Check that every game tab and demo icon stays in the same position.
Select the previous game tab. Select the demo again, then a different
game tab. Check that each selection changes only the content below the row.
Select M. Check that one dialog opens.
Expand the minimap and check M below the resource icons.
Check V, L, O and R at the end of each panel's icon row. Close and open
each panel again. Check the last game tab and the small tool next to R.
Check that both toolbars above the minimap show only game controls.
Use [A3](IN-GAME-CHECKLIST.md#a3-settings-buttons) for the adjacent **S** and **H** buttons.
Repeat the panel checks at 80% and 100% UI scale. Check that a click does not
start construction or change a map filter.

## Building sections

Open a completed small or large heating plant. Look for the purple **H**
after the native buttons. If necessary, open **…**. Move the pointer over
**H** and check for **Demo - Heating plant**. Expand **Demo - Heating plant**.
Click **H** twice. Check that the session count increases by two and the
game still responds. Both plant sizes share this count. Open a heat
exchanger. Check that **H** is absent.

Select a completed building.
Expand **Demo - Top** before **Demo - Building details**. Check that the
text reads “Start of the section list”. Expand **Demo - Building details**. Long asset
names use extra rows. Check **Demo - Bottom** at the end of the list.

Select a warehouse with several storage blocks. Check that **Demo - Top**
and **Demo - Building details** are above the first Storage heading.
Expand and collapse both demo sections. Check that the Storage heading
stays with its contents. Check for one **Demo - After storage** below
the first block. On buildings with utilities, check **Demo -
After electricity** and **Demo - Before water**. Each marker requires its
native block. Expand and collapse the headings and check the scroll range.

Select a vanilla small or large heating plant. **Demo - Heating plant** follows
**Modules** if available. Otherwise it moves to the bottom group. Other
buildings omit this marker. Version 1.6 shows the two original demo sections
at the bottom without the extra placement markers.

## Drawing tools

Use [A4 and A5](IN-GAME-CHECKLIST.md#a4-drawing-tools-in-a-building-section) for the building section
and the Economy tab. Repeat the checks at 80% scale as specified in A8.

## Map layers

Use Extender 1.26.1 or later. If the extender cannot report republic changes,
the demo disables the map layers and the line test.

The road panel is independent of buildings. When a building shows a demo section, the demo draws
a yellow 100 m square around the last such building, and the text
**Demo map layer** at its centre.

The square is flat, at the height of the building. On a slope, parts of it can
be below or above the terrain.

Use [A6 and A7](IN-GAME-CHECKLIST.md#a6-map-layer) to check the camera and the layer order.
Use [A9](IN-GAME-CHECKLIST.md#a9-reload-of-a-republic) to check that both load methods
clear the old square, label, lines and timing data.

### Line load test

The **Map lines** button in **Demo - Building details** selects 0, 1000 or 10,000
extra lines. Each click selects the next value. The start value is 0. The button
is not in the **Economy and trade** tab. The layer `vue_demo.load` draws the lines
in one call. Each line is 0.8 m long, and all lines are in the square.

The demo measures the time between two frames and the time of the line call.
It shows the average of 120 frames below **Demo map layer**, or **measuring**
before the first average. After a change of the count, it does not use the first
30 frames. It does not use an interval that is longer than 1 s. It writes a maximum
of three `Vanilla UI Extender Demo map lines=` lines to the loader log after each
change. The check is in section 5 of [IN-GAME-CHECKLIST.md](IN-GAME-CHECKLIST.md).
This test was not done in the game yet.

## Construction menu

Find the blue list icon after Terrain tools.
Select **Vanilla UI Extender Demo** and check all three sections.

| Section | Buttons |
| --- | --- |
| Planning | 10, 11 |
| Inspection | 12 |
| Road shortcuts | 18, 19, 20 |

Hover over **10**. The third panel should contain **13, 14 and 15**.
Click each choice and close its dialog. Check that 10 stays in the middle panel.
Click **11** and **12** directly. Neither should open a third panel. Close and reopen
the menu, then reload the republic. Check that the category appears only once.
Check both toolbar positions and verify that the CIV entry still appears in the editor.
Check these five existing sections.

| Category | Original section | Demo button | Position |
| --- | --- | --- | --- |
| Plumbing | Water | 5 | Last, before Sewage |
| Roads / vehicles | Roads | 6 | After the first original button |
| Trains | Signals | 7 | Last |
| Electricity | Power plants | 8 | First |
| Heating | Heating plants | 9 | Last |

Hover over **6** in Roads. Check that the third panel contains **16 and 17**.
Click each choice. Check the adjacent original buttons and the first button of the next section.
Then check the custom sections in Plumbing and Electricity.

| Section | Buttons from left to right |
| --- | --- |
| Plumbing → Demo A | 1 |
| Plumbing → Demo B | 4 |
| Electricity → Dams | 2, optional Dam, 3 |

For buttons 1 to 17, click each direct action or choice. A dialog identifies its position. Close it before the next click.
For buttons 18 to 22, check the [road test panel](#road-tests-for-1280).
Each dialog action also writes the button ID to the loader log. The demo places no buildings.
It registers the buttons in reverse order to demonstrate how Vanilla UI Extender sorts them.

Disable Vanilla UI Extender Demo and restart to remove the test buttons.
Keep the extender enabled for mods that use it. To uninstall the demo, close
the game and unsubscribe or remove the manual DLL from `tesmioloader/plugins`.
Keep the development item with its icons and metadata. To update the local test
installation, build both DLLs and run `./scripts/prepare_test.ps1`.
