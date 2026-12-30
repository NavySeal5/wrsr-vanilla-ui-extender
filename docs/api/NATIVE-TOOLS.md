# Native construction tools

Version 1.28 adds 11 functions at the end of the version 1 service. Use the
[public header](../../include/vanilla_ui_extender_api.h). Check `structSize`
and each function before use. Register during `TsmPluginStart`. Use the game
thread. Keep callback data valid for the life of the plugin.

## Identify a tool

Call `enableNativeTools()` once at startup. A successful draw listener or
native icon registration also enables the index. Wait for the menu build
before you query the index. The index clears on a rebuild or exit.

- `hasNativeTool(id)` returns 1 for a unique game record in the final menu.
  A tool can be present and still have a research lock.
- `isNativeToolActive(id)` compares the selected record with that exact tool.
- `getActiveNativeToolId(buffer, sizeof buffer)` copies the active name on
  success. Use a 64-byte buffer. On failure it returns 0 and clears the first
  byte if the buffer has space.

Use the case-sensitive game name, with 1 to 63 bytes. Repeated references to
one record are valid. Distinct records with the same name have no usable ID.
An unreadable list disables the index for that build. A plugin command and
a separate custom record with the same name cannot impersonate an indexed
tool by changing the active pointer. Check names again after game updates.

## Observe a construction menu draw

Call `registerConstructionDraw(id, before, after, data)`. Give each listener
a unique ID of 1 to 63 bytes. The shared limit is 32. Supply one or both
callbacks. Each receives `data`. The extender calls listeners in registration
order before the game draws the menu and after it processes queued clicks.
A rebuild cancels the remaining notifications. A callback fault disables
both callbacks for that listener. Keep callbacks short. Do not rely on an
after callback for cleanup.

## Select a road from a construction button

Call `selectNativeTool(id)` inside an extender construction click action.
The native click has already prepared the construction state. The action
runs after both game choice loops finish. The function returns 1 on success.
It returns 0 during draw notifications, outside a click, or if another action
has already selected a tool. Check the return value.

Supported IDs are `road_asphalt`, `road_mud`, `road_gravel`,
`road_asphaltside` and `road_panel`. The extender rejects editor mode,
buildings, variant lists, missing or ambiguous records and unmet research
or year requirements. This function does not create a new road type.

## Change a game icon

Use `setNativeToolIcon(id, path)` for the base icon. Use
`setNativeToolActiveIcon(id, path, isActive, data)` for the alternate icon.
Use lower-case letters, digits and underscores for these IDs. The first
successful registration for each slot wins. Each function returns 1 if it
accepts the request. The game tool can still be absent.

Use a relative [PNG path](README.md#icons-for-mods). The shared canvas limit
is 256 distinct texture paths. A nonzero callback result selects the alternate
icon. If this texture is absent, the extender uses the base icon or the game
icon. It restores the original texture after the item draw.

## Edit a native dropdown

The following example uses the [first plugin](../examples/FIRST-PLUGIN.md)
and its `VUE_HAS` check. Supply the icon in your own mod. The shortcut selects
the gravel road. The original gravel road stays in the list.

```cpp
static const Ui* tools;
static int handle;

static void gravel(void*) {
    if (!tools->selectNativeTool("road_gravel"))
        host->log("Survey could not select the gravel road.");
}

static bool addControls(const Ui* api) {
    if (!VUE_HAS(api, Ui, enableNativeTools) ||
        !VUE_HAS(api, Ui, selectNativeTool) ||
        !VUE_HAS(api, Ui, addNativeChoice) ||
        !VUE_HAS(api, Ui, getNativeChoiceStatus) ||
        !api->enableNativeTools()) return false;
    tools = api;
    TsmVanillaUIExtenderChoice shortcut{
        "survey_gravel", "gui/survey_gravel.png", gravel, nullptr};
    handle = api->addNativeChoice("roads", "road_asphalt", &shortcut, -1);
    return handle > 0;
}
```

Use the original parent name. Position 0 inserts before the first choice.
Position -1 appends. Other positions count original choices before individual
native removals. For equal positions the extender sorts by choice ID.
Use a unique command ID and a valid icon. A single native choice can become
a group. Edited groups can have up to 128 entries.

Use `hideNativeChoice("roads", "road_asphalt", "road_mud")` to remove one
native child. The parent stays. Duplicate hide requests share a handle.
Removal is independent of additions. Do not assume that a failed addition
will restore a hidden child. A hidden tool can disappear from the tool index.
A plugin choice does not replace the game button face.

Both edit functions return 0 on rejection. Keep each positive handle and call
`getNativeChoiceStatus(handle)` after the menu build. For example, check it
in an after-draw callback. Results describe the last build. A failed click
can leave a disabled choice visible until the next build.

| Result | Meaning |
| --- | --- |
| `VUE_CHOICE_UNKNOWN` | Invalid handle |
| `VUE_CHOICE_PENDING` | No current menu result |
| `VUE_CHOICE_APPLIED` | The extender applied the edit |
| `VUE_CHOICE_MISSING` | Category, parent or child absent |
| `VUE_CHOICE_CONFLICT` | Ambiguous target, name conflict or protected choice |
| `VUE_CHOICE_FULL` | Group exceeds the limit or has no free position |
| `VUE_CHOICE_INVALID` | Unsafe storage, unavailable action, bad position or icon failure |
