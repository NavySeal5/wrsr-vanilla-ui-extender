# BuildMenu Demo

Run ./build_demo.ps1 with the same -Sdk and -VS options as build.ps1.
This builds and tests the demo separately from the service.

Close the game. Install BuildMenu.dll. Copy build/BuildMenuDemo.dll to
tesmioloader/plugins and the four build/gui/buildmenu_demo_*.png files to
media_soviet/gui. Enable both DLLs and restart. No Workshop download is necessary.
Enable Dynamic Rivers to see the Dam button between 2 and 3.

Open Plumbing in a disposable republic. Water and Sewage stay in their original positions.
The following sections show the order with these plugins enabled.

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
and its four numbered PNG files. Replace the same five files to update the demo.
