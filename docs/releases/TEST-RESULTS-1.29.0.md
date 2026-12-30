# Vanilla UI Extender 1.29.0 test results

## In-game tests on 2026-12-30

The player reported that the [demo checks](../testing/DEMO.md#menu-limits-and-placement-results-for-1290)
passed with the manual installation. The game was Workers & Resources
1.2.0.9, Steam build 26953348. TesmioLoader 0.4.6 loaded Vanilla UI
Extender 1.29.0, Vanilla UI Extender Demo 1.29.0, HeatingRework 0.36.2
and Waterworks 0.14.27-dev.

The loader log recorded these results.

| Check | Result |
| --- | --- |
| Choice limits at startup | 128 per button. The shared limit was −1, which means no fixed total. |
| Construction menu builds | The demo reported builds 1, 2 and 3. Button 5 had status 2 (`VUE_MENU_PRESENT`) on each build. |
| Plumbing button | The demo recorded a click on `vue_demo_5` after the first build. |
| Waterworks building filter | Each build hid 10 choices in Electricity. The extender skipped no invalid groups. |

## Build and local tests

Both x64 DLLs built with Visual Studio 2022 and TesmioLoader API 4.
All 15 extender test programs, the staging checks and all 15 demo checks
passed. The tests covered older API tables, two groups of 128 choices,
missing sections, invalid positions, partial removals, conflicting IDs,
listener faults and a new load during notification.

The local demo test simulated a full category. The alternative button
appeared when the original was absent and disappeared when the original
returned. The three logged game builds all had room for button 5.
No separate test of a subscribed Workshop copy was reported.

## Manual installation

These SHA-256 values identify the DLLs used for the in-game test.

| DLL | SHA-256 |
| --- | --- |
| VanillaUIExtender.dll | `681870639976FBF6AF94DA3AE834E0C97662F7D4E438986041B0150F94EB14E6` |
| VanillaUIExtenderDemo.dll | `27B0474C56EA5B60D8F8F5326C8EB1B9D415042F34FC28E39D86E00AA80A00AB` |
