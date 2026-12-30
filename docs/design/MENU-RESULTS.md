# Implementation plans for 1.29.0

## 1. Query features and limits

A version 1 function table can have the same size across releases that
enforce different limits. Before 1.26.6, plugins shared 128 choices.
Later versions allocate storage as needed and limit each button to 128
choices. A size check only proves that a field fits.

1. Append `getCapability` to the 1.28 table. Keep the service version and
   all old offsets. Give each feature and limit a permanent numeric key.
2. Get limits from the same constants and arrays as the registration code.
   Return zero for unsupported keys. Use a separate negative value for a
   pool without a fixed maximum. Never subtract registrations from a maximum.
3. Keep the query independent of game hooks. Another plugin can own a hook,
   a name or the last slot. The registration result still controls use.
4. Test older table sizes, unsupported keys, the retired satiety panel,
   shared limits, per-button limits and calls before hook installation.
   Run the demo with a short table to verify that it reads no new field.

## 2. Report the result of a menu build

An accepted request can fail at load time. In particular, the category
limit includes game items before removals. A missing section or an invalid
position can affect one button while its neighbours succeed.

1. Store the result with each registration. IDs identify buttons and
   ordinary choices. Use category and target for removals. Keep the 1.28
   handle API for edits to a native dropdown.
2. Reset the results before the republic reset callbacks. Mark an accepted
   request as pending while the menu changes. Do not retain game pointers
   across loads. Ignore calls for another world and preserve the call chain.
3. Record reasons during insertion and removal. A missing target differs
   from a successful removal. Treat an unreadable group as a failed check.
   Keep the replacement checks and the protection of the last native item.
4. Check the final category lists after the chained builder, asset filters,
   native edits and tool index. Check record identity because names can
   collide. Report a verified insertion even if the earlier pass failed.
5. Notify listeners on the game thread. Isolate faults. Stop the old pass
   when a callback replaces the menu. Retry once for a nested build to
   prevent an unbounded notification loop. Exit only sends reset callbacks.
6. Show a fallback on an existing panel only for a confirmed absence.
   Clear it on reset. Never infer ownership from a rejected registration.
   Never register another construction button during a rebuild.

## Verification

- Use `capabilities_test` and the API offset checks for the version 1 contract.
- Use `results_test` for placement and removal outcomes. Use `rebuild_test`
  to check the full sequence, final state, listener faults, nested loads
  and exit. Existing menu tests cover the original insertion rules.
- Use `demo_test` for older providers and a full category that later recovers.
  Run the [in-game demo](../testing/DEMO.md#menu-limits-and-placement-results-for-1290)
  to compare the report with the actual Plumbing menu and a direct reload.
