# Completed building windows

These addresses are relative to the base of SOVIET64.exe. The SHA-256
digest is `3eb4649c01c6a4e01f86ace3bd8135d6359ec3774cf93e17ab69c0f1b65e6d28`.
The English labels come from `media_soviet/sovietEnglish.btf`.

## Building action buttons

Static inspection of the build above identified the action row above
the warning text. The window dispatcher at `0x71F8E0` calls `0x72EDE0`
before the building-specific code. For example, the call at `0x720FDD`
precedes the factory call at `0x720FE8`. The shared section hook at
`0x72AC60` runs too late to add a button to this row.

The loop at `0x72F0E1` checks 40 action indices. The comparison at
`0x738679` limits the index. Each action has its own conditions.
For example, the heating action at `0x7367A8` requires index 0,
`[context+0x5D8] >= 1` and `[context+0x5E8] != 0`. The game reads
the building at `[window+0x240]` and its definition at `[building+0x318]`.
At least one float at definition offset `0x9BC` or `0x9B8` must be
positive. The game selects `building_heating` at `0x736863` and calls
`0x5F6760` at `0x73688D` to record the UI location for game guidance.
The texture bind uses the object at `context+0xB790`. The shared panel
draws the button after the collision test.

The game counts eligible actions in R14D before it selects a page.
With the byte at `window+0x6C4` clear, it shows actions 1 through 11.
With the byte set, it shows actions 12 and above. XMM9 holds X,
XMM10 holds Y and XMM11 holds the button size. The game selects
`building_threedots` at `0x7386D2` and saves the overflow count at
`window+0x6C0` at `0x738870`.

The hook at `0x738693` runs after the last iteration. The assembly
bridge updates EBX and the copy at `[rsp+0x50]`. It resumes at
`0x7386A4` for the overflow button or `0x738870` for the count store.
The loader trampoline cannot relocate the two conditional branches.
The bridge repeats both tests. The local assembly test uses simulated
windows. Check both pages and switch buildings in game.

## Top placement

`VUE_TOP` enables the hooks for building assignments, resource assignments,
distribution thresholds, workers, mechanisms and storage. Each window draws
the Top group once at the first available position. If the building has
none of these sections, the group goes before the shared layout.

The factory uses separate paths for storage titles. Site 35 at `0x7DBBB5`
handles import and export. Site 61 at `0x7DBC33` handles a store with
neither flag. Both paths use the same Y coordinate at `[rbp-0x80]` before
the call at `0x7DBCF5`. Sites 40 through 63 cover the plain titles for
sites 14 through 37. Sites 64 through 70 cover other storage titles.
If the caller draws a title, keep the title and contents together even
when the heading hook fails. For a call without a separate title, such
as `0x76C647`, insert the Top group at the storage renderer.

## Shared sections

The shared layout at `0x72AC60` calls these functions with the context,
X pointer, Y pointer and window, in that order. Each function can return
without a heading. The second hook runs only when the game draws the heading.

| Anchor | Function entry | Before the heading | Label ID |
| --- | --- | --- | --- |
| `distribution_offices` | 0x7AF980 | 0x7AFB40 | 0x632 |
| `maintenance` | 0x7B2820 | 0x7B28DF | 0x102D |
| `garbage` | 0x7B2580 | 0x7B26AE | 0x10A8 |
| `related_vehicles` | 0x7E0940 | 0x7E0A71 | 0x7B4 and 0xBF3 |

The garbage function keeps a copy of Y at `[rsp+0x108]`. The vehicle
function keeps Y in `xmm6`. The assembly code adds the height of the
inserted sections to these copies. The garbage loop can draw more than
one store. Only the first heading triggers placement above the group.
Placement below each group occurs when its function returns.

## Building-specific anchors

| Anchor | Function entry | Call sites |
| --- | --- | --- |
| `building_assignments` | 0x7A8970 | 0x7B7BB5, 0x7B9DD0, 0x7BEA9A, 0x7DEA7E |
| `resource_assignments` | 0x7ADFB0 | 0x78653E, 0x7B7866, 0x7BE6FB |
| `distribution_thresholds` | 0x7A6860 | 0x77BA59, 0x77FFC4, 0x7833FF |

Both assignment functions update X and Y through pointers. The source
function uses mode 0 for resource and worker sources and mode 1 for office
building management. The threshold function takes coordinates by value.
Its caller adds the returned height to Y. Keep the placement state when
the next storage block or shared layout supplies the actual Y pointer.

## Workers and mechanisms

The `workers` and `mechanisms` anchors use the heading sites in
[`section_sites.inc`](../../src/buildings/section_sites.inc). Each hook runs before the game
calculates the title position. The table gives the label references and
the list calls that identify each path.

| Section | First label reference | List call in the same path |
| --- | --- | --- |
| Workers | 0x764F22 | 0x76508F |
| Workers | 0x77710E | 0x777268 |
| Workers | 0x7786A2 | 0x7787F8 |
| Workers | 0x789083 | 0x7891ED |
| Workers | 0x7B9864 | 0x7B99CA |
| Workers | 0x7BFC05 | 0x7BFD6E |
| Workers | 0x7C5799 | 0x7C5905 |
| Workers | 0x7D44DB | 0x7D4643 |
| Workers | 0x7DA1DF | 0x7DA342 |
| Workers | 0x80B8F9 | 0x80BA5E |
| Mechanisms | 0x7B7886 | 0x7B7A0D |
| Mechanisms | 0x7B99F8 | 0x7B9B9C |
| Mechanisms | 0x7BE71D | 0x7BE8F0 |
| Mechanisms | 0x7C5949 | 0x7C5AED |

For workers, match label 0x7D3, the maximum control at 0x7A6140 and
the specific call to 0x79C040. In the factory, the branch at 0x7DA1CD
skips the worker block if the capacity is zero. The next list at
0x7DA580 is for engineers. Exclude it.

The mechanism label is 0x7E1. Other vehicle lists also use 0x7E2870.
The worker exit at 0x79E15B and the mechanism exit at 0x7E50A9 check
the return address against the saved call site plus five bytes. The
extender draws the following section only when the addresses match.

## Input and output storage

The ordinary storage renderer at `0x73CDB0` checks the import byte at
`store+0x84` before the export byte at `store+0x85` on the label path
at `0x73D0C2` and `0x73D142`. The factory loop uses a stride of 0xE0 bytes.
It checks the import byte at `0x7DBC8B` but always passes 1 for the
argument called `input` at `0x7DBCD5`. Do not use this argument alone
to select the direction.

The factory checks import at 0x7DBAF0 and jumps past the export check
when import is set. Use import first, then export at 0x7DBB50. If both
flags are clear, keep only the generic storage anchor. Apply this rule
only to verified paths. The loop skips some stores before these checks.
The garbage call at 0x7B276E belongs to a separate section.

The extender tracks `storage_input` and `storage_output` independently.
Sites 14 through 37 intercept indexed headings. The existing renderer
hook handles unindexed stores and placement below both types. A collapsed
indexed store can leave Y unchanged. If a heading hook is unavailable,
placement above that indexed store follows the missing anchor policy.

## Scrolled panel clip

The game draws the content of a scrolled window with a GPU clip offset. A raw
mouse point from `GetMouseSolid` does not match the image. Static inspection
identified these addresses:

- `C3D_PANEL2D::SetClipping` is at C3DDLL64 RVA `0xBC6B0`.
- `C3D_PANEL2D::Collision` is at C3DDLL64 RVA `0xBCB10`. It corrects the point.
- The window dispatcher sets the clip at `0x7202BD`, before the contents. It
  resets the clip at `0x7213E1` to the full screen height with offset zero.

The panel object is at executable RVA `0xA08070`. All values are floats:
zoom centre Y `+0x6734`, zoom `+0x673C`, top `+0x6740`, bottom `+0x6744`
and offset `+0x674C`. The offset is zero or negative. If zoom is more than 1,
scale top and bottom about the zoom centre and divide the offset by zoom.
Reject a point outside top to bottom. Then subtract the offset from mouse Y.
`inClickArea` reads these values and does not write them or call `Collision`.
