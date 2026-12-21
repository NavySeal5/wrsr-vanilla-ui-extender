# BuildMenu Demo

Run ./build_demo.ps1 with the same -Sdk and -VS options as build.ps1.
This builds and tests the demo separately from the service.

Close the game. Install BuildMenu.dll. Copy build/BuildMenuDemo.dll to
tesmioloader/plugins and the nine build/gui/buildmenu_demo_*.png files to
media_soviet/gui. Enable both DLLs and restart. No Workshop download is necessary.
Enable Dynamic Rivers to see the Dam button between 2 and 3.

Open Plumbing in a disposable republic. Check these five existing sections first.

| Category | Original section | Demo button | Position |
| --- | --- | --- | --- |
| Plumbing | Water | 5 | Last, before Sewage |
| Roads / vehicles | Roads | 6 | After the first original button |
| Trains | Signals | 7 | Last |
| Electricity | Power plants | 8 | First |
| Heating | Heating plants | 9 | Last |

Check the adjacent original buttons and the first button of the next section.
Then check these custom sections after Sewage in Plumbing.

| Section | Buttons from left to right |
| --- | --- |
| Demo A | 1 |
| Dams | 2, Dam, 3 |
| Demo B | 4 |

Click each number. A dialog identifies its position. Close it before the next click.
Each click also writes the button ID to the loader log. The demo places no buildings.
It registers the buttons in reverse order to demonstrate how BuildMenu sorts them.

Disable BuildMenuDemo and restart to remove the test buttons. Keep BuildMenu enabled
for Dynamic Rivers. To uninstall the demo, close the game and remove BuildMenuDemo.dll
and its nine numbered PNG files. Replace the same ten files to update the demo.
