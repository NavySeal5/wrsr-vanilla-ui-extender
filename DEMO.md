# Vanilla UI Extender Demo

Load a republic to see the satiety icon and percentage to the right of happiness.
Check the panel with and without Custom Time at 80% and 100% UI scale.

Open a completed small or large heating plant. Look for the purple **H**
after the native buttons. If necessary, open **…**. Move the pointer over
**H** and check for **Demo - Heating plant**. Expand **Demo - Heating plant**.
Click **H** twice. Check that the session count increases by two and the
game still responds. Both plant sizes share this count. Open a heat
exchanger. Check that **H** is absent.

With Extender 1.13.1 and Demo 1.13.2 active, select **UI Extender Demo** above **Exit** on the main menu.
Check that one dialog opens. Close it and check the standard menu entries.
Return to the main menu after you load a republic. Check for duplicate entries.

Run ./build_demo.ps1 with the same -Sdk and -VS options as build.ps1.
This builds and tests the demo separately from the service.

Close the game. Install VanillaUIExtender.dll (1.21.0 or later). Run ./stage.ps1 -Demo.
It copies the demo DLL and its icons to `media_soviet/workshop_wip/9100000042`. The
extender finds the icons there. The loader does not load plugins from `workshop_wip`,
so also copy build/VanillaUIExtenderDemo.dll to tesmioloader/plugins.
Enable both DLLs and restart. No Workshop download is necessary.
The demo puts no file into the folders of the game. Earlier demo instructions did.
You can remove those `vue_demo` PNG files from `media_soviet/gui` and
`media_soviet/editor`.
Enable Dynamic Rivers to see the Dam button between 2 and 3.

Open a disposable republic. Look for a teal **A** and the icon of the game for
lines (button B, selected with `useIcon`) in the left sidebar. Hover over each icon to see its title. Click **B** and
close its dialog. Click **A** and close its dialog. Verify that Settings, Population
statistics and Economy and trade still open. Reload the republic and check
that each button appears once.

Check the [seven extra buttons](README.md#extra-buttons). Open each panel in turn.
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
Open Settings. Check that S is in the **Other** row, after the icons of the game.
Hold the pointer on S and check for **Settings**. Click S. Check that one dialog
opens. Open a page of Settings and check that S is absent. These checks need
Extender and Demo 1.25.0. The user confirmed the button in the game on 2026-12-25.
Repeat the checks at a different UI scale. Check that a click does not
start construction or change a map filter.

## Icons of mods (1.21)

Use Extender and Demo 1.22.0. This test was not done in the game yet.

1. Do the installation above. Check that no `vue_demo` PNG file is in
   `media_soviet/gui` or `media_soviet/editor` of the game.
2. Start the game and load a republic. Check that all demo icons show.
3. Check that button B in the left sidebar shows the icon of the game for lines.
4. In tesmioloader.log, check for `Vanilla UI Extender icon` lines with the path
   in `workshop_wip`, and for no `cannot load` line.
5. Load a second republic. Check the icons again.

## Problem reports

Use Extender and Demo 1.20.0. This test was not done in the game yet.

1. Start the game. Check that no **Mod problems** dialog opens.
2. Select **UI Extender Demo** on the main menu. Close its dialog.
3. Wait in the main menu. Check that the **Mod problems** dialog shows
   **Vanilla UI Extender Demo**, the test message and
   **Found at the game function: VanillaUIExtenderDemo.dll**.
4. Close the dialog. Check that the pointer and the menu operate normally.
5. Do step 2 again. Check that the dialog does not open again. The extender
   shows a report one time in a session.

Do the test in the window mode that you use. In full screen mode, check that
the dialog is in front of the game.

## Building sections

Enable Vanilla UI Extender 1.7 and the demo. Select a completed building.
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

Use Extender 1.16 or later. Check each step at 80% and 100% UI scale.

1. Select a completed building. Expand **Demo - Building details**.
2. Check for a green rectangle, an orange line, the purple **H** image and
   the **Demo click** button with its label in the middle. No item covers the text or the next section.
3. Hold the pointer on the button. Check for the tooltip.
4. Click the button two times. Check that the count increases by two, and
   that the loader log has two lines with `button in building section`.
5. Scroll the window. Click the button at the edge of the visible area.
   Check that a click on a hidden part of the button does nothing.
6. Click with a construction tool active. Check that the tool does not build.
7. Open **Economy and trade**. Check that **E** is directly after the last game tab.
   Select **E**. Do steps 2 to 4 there. The log
   line contains `button in economy tab`.
8. Check that the game buttons still work.

## Map layers

Use Extender 1.17 or later.

The demo draws nothing before a building shows a demo section. Then it draws
a yellow 100 m square around the last such building, and the text
**Demo map layer** at its centre.

The square is flat, at the height of the building. On a slope, parts of it can
be below or above the terrain. With an extender older than 1.18 the height is 0.

1. Load a republic. Check that there is no square.
2. Select a building. Expand **Demo - Building details**. Find the square.
3. Move, turn and zoom the camera. Check that the square stays around
   the building. The game interface covers the square. The text is above
   the interface.
4. Select a different building and expand the section. Check that the square moves.

The position stays after you load a different republic, until a demo section draws.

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
| Dams | 2, Dam, 3 |
| Demo B | 4 |

Click each direct action or choice. A dialog identifies its position. Close it before the next click.
Each dialog action also writes the button ID to the loader log. The demo places no buildings.
It registers the buttons in reverse order to demonstrate how Vanilla UI Extender sorts them.

Disable Vanilla UI Extender Demo and restart to remove the test buttons. Keep Vanilla UI Extender enabled
for Dynamic Rivers. To uninstall the demo, close the game and remove VanillaUIExtenderDemo.dll
from tesmioloader/plugins and the folder `media_soviet/workshop_wip/9100000042`.
To update the demo, run build_demo.ps1 and stage.ps1 -Demo, then copy the DLL again.
