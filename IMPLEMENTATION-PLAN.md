# Implementation plan for shared UI services

Status on 2026-12-24: the extender code for proposals 1, 2 and 3 exists as version 1.18.0, with local
tests and a demo. The in-game checks are open. No other mod is converted.

The user approved proposals 1 to 3 together. The extender part of stage 8 was thus done with stage 6,
before the test in stage 5. The demo windows use Direct3D and not the canvas.
This plan implements the [proposals](PROPOSALS.md).

## Order

| Stage | Result | Depends on | Extender version |
| --- | --- | --- | --- |
| [0](#stage-0-prepare) | Known start state | None | 1.15.0 |
| [1](#stage-1-drawing-tools) | Drawing tools in the extender and the demo | 0 | 1.16.0 |
| [2](#stage-2-convert-the-section-and-tab-code) | Modular Framework and Heat Rework use the drawing tools | 1 | 1.16.0 |
| [3](#stage-3-map-layer) | Map layer in the extender and the demo | 1 | 1.17.0 |
| [4](#stage-4-convert-the-map-code) | Heat Rework, Custom Fields and Earthworks use the map layer | 3 | 1.17.0 |
| [5](#stage-5-test-windows-together) | Decision on the ImGui part of the window layer | 0 | None |
| [6](#stage-6-window-core) | Window order and input rules | 3 | 1.18.0 |
| [7](#stage-7-game-style-panels) | Game style panels in the extender and the demo | 6 and a short study | 1.19.0 |
| [8](#stage-8-imgui-windows) | ImGui windows use the window core | 5 and 6, if approved | 1.20.0 |

Stages 2 and 3 can run in parallel. Stage 5 can run at any time after stage 0.
Stages 7 and 8 do not depend on each other. Start stages 6 to 8 only after the user approves them.
Finish the in-game check of each stage before a stage that depends on it starts.

## Rules for each stage

- Keep the extender change and each mod change separate. Each repository gets its own commit.
- Keep the old code in a mod until the new code passes the in-game check. Then remove the old code.
- Report the build, the local tests and the in-game results separately.
- Do the in-game checks in a disposable republic. The user starts the game and does the checks.
- Copy development builds to `tesmioloader\plugins` only. Do not publish to the Workshop in this plan.
- Update the README, the demo and the version number in the same change as the API.

## Stage 0: Prepare

1. Review and commit the current work in this repository. It has many uncommitted changes,
   and they include the version 1.15 API.
2. Do the same in Heat Rework, Modular Framework, Custom Time and each other mod before its
   conversion. Do not mix the old work with the conversion.
3. Repair the project instructions. `CLAUDE.md` imports `AGENTS.md`, but that file does not exist here.
4. Correct the frame size checks in Heat Rework, in `native_buildings.cpp:166` and `native_summary.cpp:335`.
   They compare `structSize` with `sizeof(Frame)`. Heat Rework builds with the header in this
   repository. After the frame grows, a new Heat Rework build would refuse to draw with an older
   extender. Compare with the end of the last field that the code needs.
5. Run `./build.ps1` and `./build_demo.ps1`. Record the results as the start state.

**Complete when:** the work trees are clean, the tests pass and Heat Rework accepts a 1.15 frame
after a build with a larger frame.

## Stage 1: Drawing tools

1. Add `TsmCanvas` to `vanilla_ui_extender_api.h`. Add the canvas pointer at the end of both frames.
   Add `registerTexture` at the end of the service table.
2. Create `canvas.inl`. Move the panel state, tint, mouse, press and tooltip code from
   `building_actions.inl` into it. Building actions must then use the same code.
3. Use the scroll correction in `building::inClickArea` for `hover` and `press` in building sections.
4. Add the mouse test for tabs. Find how the game blocks the mouse in tabs. Heat Rework has a
   working check in `overlay_control.cpp`.
5. Add rectangles, lines and images. Use `panel2d.cpp` in Heat Rework as the base.
6. Add `registerTexture`. Find when the game can load textures and if they stay valid after a
   change of republic.
7. Add a button to the demo section and to a demo tab.

**Local tests:** add `canvas_test.cpp` to `build.ps1`. Test these conditions:

- Each function restores the panel state, also after a fault.
- One press operates only one control.
- `hover` and `press` are correct in a scrolled section and outside the visible area.
- Invalid sizes, a missing texture and a missing binding cause no fault.
- The old frame fields keep their offsets.
- A plugin with the 1.15 structures can still register.

**In-game check:** use the demo at 80% and 100% UI scale. Scroll the section. Click the button at the
edge of the visible area. Click with a construction tool active. Check that the native buttons still work.

**Complete when:** the demo button works in a section and in a tab, and the building actions work as before.

## Stage 2: Convert the section and tab code

Convert Modular Framework first, because its canvas file has only 83 lines.

1. **Modular Framework:** replace the drawing, mouse and button code in `native_canvas.hpp`. Keep the grid
   and the part icons. If the canvas is missing, write a log message that names the necessary extender version.
2. **Heat Rework:** replace the drawing and input code in the sections and the Overlays tab.
   Keep `panel2d.cpp` for the map lines until stage 4.
3. Compare screenshots from before and after the change.

**Complete when:** both mods look and respond as before, and their own bindings for this work are removed.
The map lines are the exception.

## Stage 3: Map layer

1. Add `TsmMapFrame`, `TsmMapLine`, `TsmMapLayer` and `registerMapLayer` to the header.
2. Create `map_layer.inl`. Patch the call at `0x4A8FC7`. Use the chain rules in `call_patch.cpp`
   in Heat Rework. Accept a target only in the game, in a loaded module or behind a known relay.
3. Install the patch only after the first accepted layer. Without a layer, the extender must change nothing.
4. Add the camera, the position conversion and the line clip. Compare the results with the
   Heat Rework and Custom Fields code.
5. Add the two phases. Run the "below" layers, then the interface, then the "above" layers.
6. Add a fault guard for each layer.
7. Add a demo layer with a square on the map.

**Local tests:** add `map_test.cpp`. Test the order, both phases, a line that crosses the camera plane,
a layer that fails, and each accepted and rejected call target.

**In-game check:** move, turn and zoom the camera. Open game windows above the demo square.
Test with the current versions of Heat Rework, Custom Fields and Earthworks. Test both load orders.
Measure the frame time with 0, 1000 and 10,000 lines.

**Complete when:** the demo square stays at its map position below the game windows, and the unconverted
mods still draw correctly.

## Stage 4: Convert the map code

Convert the mods in this order. Finish one mod before the next one.

1. **Heat Rework:** use the "below" phase. Remove its call patch and the remaining `panel2d.cpp` code.
   `link_indicator.cpp` also uses the call patch code. Keep that code if it is still necessary.
2. **Custom Fields:** use the "above" phase. Keep the placement hook at `0x3313C8`, the brush and the draft logic.
   This makes the extender a requirement for drawing fields. Tell the user before this step.
3. **Earthworks:** use the "below" phase for the wireframe. Its hook at `0x3367F0` also starts the record
   of native UI areas that blocks clicks. That part must stay until stage 8 or a separate solution.

**In-game check:** use all three mods together. Draw a field above visible pipe lines and an
Earthworks site. Save, load and change the republic.

**Complete when:** all three mods draw in the specified order in both load orders.

## Stage 5: Test windows together

1. Open a Heat Rework window and a Modular Framework window at the same time.
2. Move them so that they overlap. Click the area that they share.
3. Press Escape one time. Record which windows close.
4. Use the mouse wheel, and release a drag outside the window.
5. Do the same with Vehicle Production Manager and one of the first two mods.

| Result | Decision |
| --- | --- |
| No faults | Do not do stage 8. Stages 6 and 7 are still possible. |
| Faults that a small change in one mod can correct | Correct that mod. |
| Faults between several mods | Ask the user to approve stages 6 and 8. |

## Stage 6: Window core

1. Move the ownership rules from `window_input.hpp` in Heat Rework into the extender. Extend them from
   one window to an ordered list. Keep this code free of game calls, so that local tests can cover it.
2. Add the input hook. Use the checks in `gui.cpp` in Heat Rework.
3. Find which threads call the display and input hooks. Protect the shared data accordingly.
4. Add a setting to `VanillaUIExtender.ini` that disables the layer. If a fault occurs, release all input to the game.
5. Add two simple demo windows that can overlap. Draw them with the canvas after the game interface.

**Local tests:** add `window_test.cpp`. Test overlap, drag, release outside, Escape, a window that closes during
a press, focus loss and a callback that fails.

**In-game check:** do the stage 5 test with the demo windows. Also change the resolution and minimize the game.
Put a demo window above a game window, and check that a click does not reach the game window.

**Complete when:** each press and each Escape reaches only one window, and the game input works after all windows close.

## Stage 7: Game style panels

1. Do a short study first. Find the art, sizes, colours and texture state for the panel background, title bar,
   close button, check box and scroll bar. Record the addresses and the evidence in a new document.
2. Stop and report to the user if the study cannot confirm the background, title bar and close button.
   Do not guess a binding.
3. Add `TsmPanel`, `TsmPanelFrame`, `registerPanel` and `setPanelOpen`. Use the window core from stage 6.
4. Build the panel in small steps: background and title, close and drag, scroll, then controls.
5. Clip the contents to the panel. Restore the clip area of the game after each panel.
6. Add a demo panel that opens from the left sidebar.
7. Move one simple window from a current mod. Select it with the user after the demo works.

**Local tests:** add `panel_test.cpp`. Test the size limits, scroll, drag to the screen edge, a content callback
that fails, an unavailable binding and the restored clip area.

**In-game check:** compare the demo panel with a game window at 80% and 100% UI scale. Scroll, drag and close it.
Change the republic while it is open.

**Complete when:** the demo panel has the game style, and a missing binding disables only this function.

## Stage 8: ImGui windows

Do this stage only if stage 5 shows faults between several mods.

1. Add the display hook, `TsmWindow` and the related functions from proposal 3.
2. Keep ImGui windows above the game style panels, for drawing and for input.
3. Add keyboard and text input. Vehicle Production Manager needs it for its text fields.
4. Convert Modular Framework, then Heat Rework, then Vehicle Production Manager.
5. Make separate decisions for Water, Earthworks and Advanced Map Generator.

**In-game check:** repeat the stage 5 test with the converted mods. Type in a text field, and check that the
game does not react to the keys.

**Complete when:** the converted mods have no display or input hooks of their own, and the stage 5 faults do not occur.

## Risks

| Risk | Control |
| --- | --- |
| Old plugins stop working after an API change | Add fields only to frames and the service table. Test with the 1.15 structures. |
| A mod is newer than the installed extender | Check `structSize` to the last necessary field. Log the necessary version. |
| Drawing changes the state of the game panel | Save and restore the state in each function. Test after a fault. |
| Two mods patch the same call during the conversion | Keep the chain code. Test both load orders. |
| Many map lines reduce the frame rate | Use one call for many lines. Measure in stage 3. |
| A window fault blocks the mouse | Supply the setting and release the input after a fault. |
| The panel style binding is incomplete | Do the study before the API. Stop if the main parts are not confirmed. |

## Open questions

1. Can Custom Fields require the extender? It works without it now.
2. When can the game load mod textures, and how long do they stay valid? Stage 1 must answer this.
3. Does another published mod patch `0x4A8FC7` in a form that the chain rules reject? Test MoveNode in stage 3.
