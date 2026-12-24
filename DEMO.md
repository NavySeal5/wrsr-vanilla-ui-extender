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

Close the game. Install VanillaUIExtender.dll. Copy build/VanillaUIExtenderDemo.dll to
tesmioloader/plugins and the seventeen build/gui/vue_demo_*.png files to
media_soviet/gui. Copy build/editor/bottomtab_vue_demo.png and all nine
build/editor/maintab_vue_demo_*.png files to media_soviet/editor.
Enable both DLLs and restart. No Workshop download is necessary.
Enable Dynamic Rivers to see the Dam button between 2 and 3.

Open a disposable republic. Look for a teal **A** and a purple **B** in the
left sidebar. Hover over each icon to see its title. Click **B** and
close its dialog. Click **A**. It opens the two demo windows (see
[Windows](#windows)). With an extender older than 1.18, A shows a dialog. Verify that Settings, Population
statistics and Economy and trade still open. Reload the republic and check
that each letter appears once.

Check the [six extra buttons](README.md#extra-buttons). Open each panel in turn.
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
Repeat the checks at a different UI scale. Check that a click does not
start construction or change a map filter.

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

## Windows

Use Extender 1.18 or later. The demo draws two windows with coloured
rectangles. Windows have no text. The second window has a dark mark: it
takes the keyboard.

1. Click **A** in the sidebar. Check for two windows that overlap.
2. Click each window. Check that the front window has a red title and the
   other window has a grey title.
3. Move the pointer on a window. The body is blue. Hold a mouse button.
   The body is yellow. The map does not react to this click.
   Check that the game cursor stays visible above both windows.
4. Drag a window by its title. Check that it stops at the screen edge and
   that clicks on its old position go to the game.
5. Bring the second window to the front and type. Check for `character`
   lines in the loader log. Check that the game does not react to these keys.
6. Hold a button on a window and press Alt+Tab. Return to the game. Check
   that the window does not move and that no button stays down.
7. Press Escape two times. Each press closes one window. The game menu does
   not open. The log has one `closed` line for each window.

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
and its seventeen numbered PNG files, category icon and eight action icons.
Replace the same twenty-nine files to update the demo.
