# Vanilla UI Extender Demo

Run ./build_demo.ps1 with the same -Sdk and -VS options as build.ps1.
This builds and tests the demo separately from the service.

Close the game. Install VanillaUIExtender.dll. Copy build/VanillaUIExtenderDemo.dll to
tesmioloader/plugins and the seventeen build/gui/vue_demo_*.png files to
media_soviet/gui. Copy build/editor/bottomtab_vue_demo.png and all ten
build/editor/maintab_vue_demo_*.png files to media_soviet/editor.
Enable both DLLs and restart. No Workshop download is necessary.
Enable Dynamic Rivers to see the Dam button between 2 and 3.

Open a disposable republic. Look for a teal **A** and a purple **B** in the
left sidebar. Hover over each icon to see its title. Click each icon and
close its dialog before the next click. Verify that Settings, Population
statistics and Economy and trade still open. Reload the republic and check
that each letter appears once.

Check the [eight extra buttons](README.md#extra-buttons). Open each panel in turn.
Check that only its letter appears. Click it and close the dialog.
Check that the selected tab stays active. Check the vehicle filters.
Expand the minimap and check M below the resource icons.
Check G beside the grid controls. Check S with the settings open and closed.
Repeat the checks at a different UI scale. Check that a click does not
start construction or change a map filter.

## Building sections

Enable Vanilla UI Extender 1.6 or later. Select a completed building.
Expand **Demo - Building details** to see its type and asset name.
Long names use extra rows. Select a completed vanilla small or large heating
plant to see **Demo - Heating plant** and its map coordinates.
Expand and collapse each section separately. If Modules is available,
it appears between the two demo sections. Other buildings show only the
first demo section.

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
Each click also writes the button ID to the loader log. The demo places no buildings.
It registers the buttons in reverse order to demonstrate how Vanilla UI Extender sorts them.

Disable Vanilla UI Extender Demo and restart to remove the test buttons. Keep Vanilla UI Extender enabled
for Dynamic Rivers. To uninstall the demo, close the game and remove VanillaUIExtenderDemo.dll
and its seventeen numbered PNG files, category icon and ten action icons.
Replace the same twenty-nine files to update the demo.
