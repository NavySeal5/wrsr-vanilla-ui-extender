# Top bar

## Speed buttons in 1.11

In TsmPluginStart, consume the existing version 1 service. Check that structSize
covers registerSpeedButtons and that the function pointer is valid. Pass an array
of TsmSpeedButton and its count. A return value of 1 accepts the full array.
A return value of 0 rejects the full array. Custom Time uses its separate overlay
if the service is missing, too old or rejects the array.

The row has two extra positions in registration order. Each button needs a unique
ID of 1 to 63 bytes, a multiplier from 1 to 99 and an onClick callback. The service
copies the ID and makes the label from the multiplier. It calls isActive, if
present, to select the red text color. Keep callbacks and userData valid until
exit. Queue the speed request in onClick. The plugin that owns the button must
control the simulation speed. Register before the first top bar draw.
If an action fails, the next frame removes its button and updates the spacing.
The native layout returns when no extra action remains.

The alternate display with the native fourth speed button keeps its original
layout. It does not show the two custom buttons.

For custom icons, set the optional `icon` field on `TsmSpeedButton`. The icon path is relative to
`media_soviet`, for example `editor/speed_fast.png` (an icon of the game). For your
own icon, supply `<item>/media_soviet/editor/<name>.png` in the `workshop_wip` folder of
your mod. See [Icons for mods](README.md#icons-for-mods) for the search order. PNGs are
loaded with the game interface textures. A loaded icon uses the height of the native
speed button. If the icon is missing or the load fails, the button shows the multiplier.

## Layout for game 1.2.0.9

Coordinates below are horizontal offsets from the screen center in game UI units.
Multiply by the UI scale to get pixels. Button coordinates refer to centers.
Panel coordinates refer to the first icon center.

| Item | Original | Two buttons, full width | Two buttons, compact |
|---|---:|---:|---:|
| Pause, normal, fast | 140, 185, 230 | 140, 185, 230 | 140, 185, 230 |
| Extra speeds | — | 275, 320 | 270.5, 306.5 |
| Weather | 280 | 370 | 352 |
| Population | 430 | 520 | 502 |
| Unemployment | 610 | 700 | 657 |
| Health | 720 | 810 | 757 |
| Happiness | 830 | 920 | 857 |

For two buttons the compact layout applies below 2080 UI units of screen width.
At 1920 pixels and 80% scale the width is 2400 units. At 100% it is 1920 units.
Below 1900 units the outer edges can clip. The game uses one background for the
whole bar. The extender stretches only the plain area on the right.

## Weather text and hover areas in 1.12.1

The weather panel and its text use separate horizontal origins. The game adds
the value at the load at RVA 0x33B1CA twice. The extender adds half the panel
displacement to this value. This moves the temperature and expanded weather
values by the same distance as the icon.

The game repeats the population layout for mouse input. The loads at 0x3452BA,
0x345363 and 0x345373 use the same start, spacing and extra population width as
the drawing pass. This applies to population, unemployment, health and happiness.

## Right side of the bar in 1.13.3

The extender divides the background at texture columns 1280, 1408, 1536
and 1920. The native draw call at RVA 0x3389AC draws five adjacent sections.
The currency panels and center logo keep their original position and size.
The divider at column 1459 moves to the center of the gap between the
temperature field and the population icon. Only the plain areas on each
side of the divider change width. The right corner keeps its original size.
The game then checks the mouse against one rectangle for the complete bar.

The extender leaves the currency positions and popup instructions unchanged.
At 1920 pixels and 80% scale with both speed buttons, the bar
extends from x = 200 to x = 1792. The currency icons stay at x = 248 and
440. Check the divider, the logo and both currency popups in game.

## Verification

The local tests use simulated game calls. They check registration, drawing,
selection color, input consumption, blocked clicks, resizing and the alternate
display. The executable and engine hashes, the relevant imports and exports, draw sites
and layout references were checked against the installed files.

For an in-game test use a disposable republic. Test both plugin load orders.
Check the native buttons, the extra speeds, pause, a second click on an active
speed and a change of republic. Check the weather tooltip and all four indicators
at 80% and 100% scale. Test a click with a construction tool active. Check that
a modal window blocks the click. Disable the extender and check the fallback.
