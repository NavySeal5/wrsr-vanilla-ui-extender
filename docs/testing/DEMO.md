# Vanilla UI Extender Demo

Use the [in-game checklist](IN-GAME-CHECKLIST.md) for the installation and the test sequence.
From the project root, run `./scripts/build_demo.ps1` with the same `-Sdk` and `-VS` options as `./scripts/build.ps1`.
This builds and tests the demo separately from the extender.

The loader reads both DLLs from `tesmioloader/plugins`. Use `./scripts/stage.ps1 -Demo` to put
the icons in `media_soviet/workshop_wip/9100000042`. No Workshop download is necessary.
The optional Dam button between 2 and 3 requires a mod that uses the shared
`dynamic_rivers.dams` section in Plumbing. Without it, expect 2 and 3 together.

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

The demo draws nothing before a building shows a demo section. Then it draws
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
Select **Vanilla UI Extender Demo** and check both sections.

| Section | Buttons |
| --- | --- |
| Planning | 10, 11 |
| Inspection | 12 |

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
Then check these custom sections after Sewage in Plumbing.

| Section | Buttons from left to right |
| --- | --- |
| Demo A | 1 |
| Dams | 2, optional Dam, 3 |
| Demo B | 4 |

Click each direct action or choice. A dialog identifies its position. Close it before the next click.
Each dialog action also writes the button ID to the loader log. The demo places no buildings.
It registers the buttons in reverse order to demonstrate how Vanilla UI Extender sorts them.

Disable Vanilla UI Extender Demo and restart to remove the test buttons.
Keep the extender enabled for mods that use it. To uninstall the demo, close
the game and unsubscribe or remove the manual DLL from `tesmioloader/plugins`.
Keep the development item with its icons and metadata. To update the local test
installation, build both DLLs and run `./scripts/prepare_test.ps1`.
