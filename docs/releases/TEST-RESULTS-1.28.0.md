# Vanilla UI Extender 1.28.0 test results

## In-game tests on 2026-12-30

The player used the manual installation on Workers & Resources 1.2.0.9,
Steam build 26953348. The loader log shows TesmioLoader 0.4.6, Vanilla UI
Extender 1.28.0, Vanilla UI Extender Demo 1.28.0, Waterworks 0.14.27-dev
and HeatingRework 0.36.2.

| Test | Result |
| --- | --- |
| Active tool ID and construction draw counters | The player reported success. |
| Road shortcuts and gravel icon states | The player reported success. |
| Choices 21 and 22 and the panel road filter | The player reported success. |
| Waterworks Dam button order | The first test found buttons 2 and 3 in Plumbing. The player confirmed **2 → Dam → 3** in **Electricity → Dams** after the fix. |

The demo now uses the Waterworks category `electric` and section
`waterworks.dams`. The extender did not need a change for this correction.
The [demo guide](../testing/DEMO.md) gives the steps to repeat the tests.
The player did not report a separate test of a subscribed Workshop copy.

## Build and local tests

Both x64 DLLs built with Visual Studio 2022 and TesmioLoader API 4.
All 12 extender test programs, the staging checks and all 14 demo checks
passed. Local tests covered both Dam registration orders, conflicting tool
IDs, road restrictions, icon restoration, choice storage and menu resets.

## Manual installation

These SHA-256 values identify the DLLs installed for the final in-game check.

| DLL | SHA-256 |
| --- | --- |
| VanillaUIExtender.dll | `CF6CE1A519BB1F5A2ACC8D0CBFBBC4E7A300FBA76D72966BD0C44ADC3B7A1D52` |
| VanillaUIExtenderDemo.dll | `142DB409F2D66444F947CE560F82D7819596F6FD76F431D290EC172A34AD85F4` |
