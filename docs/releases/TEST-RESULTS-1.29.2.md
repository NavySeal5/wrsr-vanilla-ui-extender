# Vanilla UI Extender 1.29.2 test results

## Build

The x64 build uses Visual Studio 2022 and TesmioLoader API 4. The
[Workshop item](https://steamcommunity.com/sharedfiles/filedetails/?id=3865934143)
is 3865934143. The source tag is `v1.29.2`.

The SHA-256 of the manually installed `VanillaUIExtender.dll` is
`CDDE1D132C590650BA6E31358DC00FE3A090AA9261FAB38165653D593F690B07`.

## Local tests

All 15 extender test programs, the staging checks and all 15 demo checks
passed. The tests included the following cases.

- A construction tool kept an invalid texture after a reload. The game
  could request the icon again. A missing path prevented the draw.
- Two icons shared a memory page. Changes to the texture or its drawing
  method still caused the check to fail. The next draw checked the page again.
- Two meshes alternated in one list. The next list used the same addresses
  with a different material. The extender removed invalid entries and
  matching shadows. Valid entries kept their order.

### Time for the additional checks

These are local CPU measurements with simulated draw calls and Windows
memory checks. Each value is the median of three runs. Each run compared
11 pairs of batches with the checks on and off.

| Simulated workload | 1.29.1 | 1.29.2 |
| --- | ---: | ---: |
| 40 icons on shared pages and 10 unhighlighted parts | 0.039 ms | 0.005 ms |
| 40 icons on separate pages and 10 unhighlighted parts | 0.025 ms | 0.026 ms |
| 100 highlighted parts that alternate between two meshes | 0.261 ms | 0.007 ms |

The savings depend on memory layout and mesh reuse. These tests did not
measure the frame rate in the game.

## In-game report on 2026-12-31

The player reported that the game worked correctly after the update.
The latest available loader log predates the 1.29.2 installation. It
shows 1.29.1 with MoveNode 0.5.0, Module Framework 0.6.1 and Waterworks
0.14.27-dev. The log confirms that the network transfer hook was active.

The test installation uses Workers & Resources 1.2.0.9, Steam build
26953348, and TesmioLoader 0.4.6. There is no separate log confirmation
of a 1.29.2 session or a test of the subscribed copy. The
[reload checklist](../testing/IN-GAME-CHECKLIST.md#construction-tests-after-a-reload)
lists the individual checks.
