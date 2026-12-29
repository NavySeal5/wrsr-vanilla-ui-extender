# Vanilla UI Extender 1.26.5 test results

**Ready for a local game test.** No game session ran for this build.
The game installation and both local Workshop items contain the tested files.
No upload or Git tag was made.

Test date 2026-12-29. The installed build uses the source from
[`140b24b`](https://github.com/NavySeal5/wrsr-vanilla-ui-extender/commit/140b24b585a77a08a1da63ef93c0b42c1f366325).
Use the archive hash below to identify the exact source. See the [original
review](RELEASE-REVIEW.md) and [release notes](RELEASE-NOTES.md).

## Build and regression tests

Both x64 DLLs built with Visual Studio 2022 and TesmioLoader API 4.
The compiler treated warnings as errors. All 10 test programs passed.
They reported 115 passes. The staging tests reported 4 more.

| Review section | Result |
| --- | --- |
| 1.1 and 1.2 | The two packages passed separate file checks. The tests rejected a version mismatch, modified DLL, incomplete icon set, missing directory and mixed items. A locked preview stopped the copy. The old item stayed intact. The next copy succeeded. |
| 2.1 | Native tools stayed available when a parent or choice icon was missing, invalid or failed to load. After recovery the complete group replaced the tools. |
| 2.2 | The Settings highlight, tooltip and click used one target at three scales. The last native icon kept its click area. |
| 2.3 | A failed sidebar action showed a reason until the next rebuild. The main menu and speed bar removed failed actions. Adjacent actions and **Quit** kept their targets. |
| 2.4 | After an image or button draw failed, the next map layer used the white texture. A failed restore stopped the pass. |
| 2.5 | A duplicate demo ID left the first mod's button intact in both registration orders. |
| 2.6 | Rejected icon requests left ID slots available. A previous valid icon choice survived a failed request. |
| 3 | A republic change cleared the tab, hover and building state. A failed tool change restored the previous native tool within the same menu. A rebuild or exit cancelled the pending click. |

The tests use simulated game functions. The map timing run took 0.546 ms for
projection and clipping of 10,000 lines. It excluded rendering.

## File checks

The game matches Workers & Resources 1.2.0.9, Steam build 26953348.
The game and engine file hashes match the [review](RELEASE-REVIEW.md).
The checks found no differences at the tested game and engine locations.
This includes 71 building sites and 69 associated calls.

| File | SHA-256 |
| --- | --- |
| `VanillaUIExtender.dll` | `85EF56D60D9A31494FD4E23CB4278B92A571E9274DD9F6691B603B25218DA0E8` |
| `VanillaUIExtenderDemo.dll` | `E413A73B0E1FF32B10DDDCD004156D56FE8D2392C8841923D06510929E249D36` |
| `source.zip` in both items | `55704A73A7FC0230CD15D81DC4D1BB6CAA8864B14B7297E6521E6C23AE2BC5F5` |

- The build, manual plugin folder and local items have identical DLLs.
  Item 9100000040 contains the extender. Item 9100000042 contains the demo
  and all 28 PNGs. Both items contain the license, installation guide and source.
- The loader configuration and both Workshop configuration files have the
  same hashes as before installation.
- All 58 files in the source archive matched their inputs. A clean rebuild
  from the archive passed the same 119 checks. Only the two build timestamps
  in each DLL differed from the installed build.
- The local build logs and file lists are in `build/checks-1.26.5`.
  Run `./scripts/prepare_test.ps1 -Check` to check the installation again.

## Checks after the repository change

The file hashes above apply to the original installation. The reorganized
source archive contains 59 files, including the separate API guide.
A clean checkout and the extracted archive each passed all 119 checks.
Both rebuilt DLLs matched the installed DLLs after exclusion of the build
timestamps. The two public headers kept their original contents.

The installation script passed in a separate test directory. Both dependent
mods found the headers in `include/` with new and existing CMake settings.
Four Heating Rework integration tests and three Modular Building Framework
integration tests passed.

## Open game tests

Start at [Launcher settings](../testing/IN-GAME-CHECKLIST.md#launcher-settings).
The extender is on. The demo and Vehicle Production Manager are off.
MoveNode is on. The old BuildMenu DLLs are absent.

Use two disposable republics. Check that the game saves and loads them.
Keep the log for each start. Test different load orders, the top bar below
1900 UI units, direct loads and frame times. Record the active DLC.
Complete the separate installation tests before publication. Replace the
[three gallery captures](../../workshop/README.md) during a game session.
