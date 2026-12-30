# Native construction tools. Implementation plan

Target Workers & Resources 1.2.0.9, Steam build 26953348. Use the existing
version 1 service. Append functions after `hideBuildingChoice`. Keep the old
field offsets. Verify the game and engine before installation. Use the existing
call chain. No plugin receives a game pointer.

## Stage 1. Identify tools and observe menu draws

1. Enable indexing on request during startup. Use the menu completion and
   main menu hooks to clear the index before reset listeners run.
2. Build the index after native choice creation and all filters. Include
   button faces and choices. Ignore extender commands. If a list is unreadable,
   discard the index. A missing list could conceal a duplicate name.
3. Allow repeated references to the same record. Reject a name shared by
   different records. Compare the active record by address. For example,
   Heat Rework can create several records with the same pipe name.
4. Run listeners in registration order around the existing menu draw. Finish
   queued clicks before the second notification. Stop on a menu change.
   Prevent recursive notifications. Disable both callbacks of a failed listener.
5. Check duplicate names, small output buffers, invalid lists, a direct load,
   an exit, recursion and callback failure in `tests/tools_test.cpp`.

## Stage 2. Select a tool and change its icon

1. Use the stage 1 index. Limit selection to a queued construction action.
   The original click already ran the game code that resets the click state.
   Wait until both native choice loops return. Reject a second selection.
2. Start with five ordinary road records in the asphalt group. Check the
   building pointer, variant data, research progress and year restrictions.
   Special tools such as area copy have extra operations. Trace these operations
   before adding another tool family. Keep custom Heat Rework records separate.
3. Use the canvas texture registry. Accept one owner per icon slot. Give the
   active icon priority when its callback succeeds and returns true. Preserve
   the game tool address and restore the texture after drawing. A missing
   texture must leave a usable button.
4. Check selection context, unsupported and locked tools, icon conflicts,
   failed callbacks and restoration in `tests/control_test.cpp`.

## Stage 3. Edit an existing choice list

1. Use the category and original button name. Work after the game fills the
   lists and after the Workshop asset filter. A button removed by `hideNative`
   has no target. Reject ambiguous targets and invalid storage.
2. Give each request a handle. Reset the results on exit and rebuild. Protect
   the original face. Never remove another plugin's command. Use original
   positions and sort equal positions by ID for consistent results.
3. Use the verified game function to grow the vector. Read its address again
   after growth. Keep custom command storage stable. Defer clicks until both
   choice loops return. The game retains control of the native button face.
4. Run `tests/native_choices_test.cpp` for conflicting requests, full groups,
   relocation, failure and reload. Check the final index after edits.

## Acceptance checks in a disposable republic

- Load the same save twice and return to the main menu. Check for duplicate
  choices and stale active IDs. Check that the old API still works.
- Try both plugin orders with two clients in Roads. Request the same gap
  and the same icon slot. Confirm the order and the rejected icon request.
- Compare a road shortcut with the original tool. Check preview, cost, Escape,
  repeated clicks and placement. Repeat with research and year limits on.
- Open groups above and below the toolbar. Change the selected native choice,
  click a plugin choice, and switch categories. Check icons after a reload.
- Repeat with Heat Rework and Waterworks. Check native pipe selection,
  custom sizes and hidden control houses. Record exact DLL and game versions.
  Keep build results, local checks and game results separate.
