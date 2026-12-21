# Left sidebar investigation

## Sidebar actions in Vanilla UI Extender 1.3

Use the version 1 service from TsmPluginStart. Check the function table size
before you read the new entry. Supply a callback that queues work and returns
immediately. The callback and context must stay valid until the game exits.

```cpp
TsmSidebarAction action{sizeof(action), "example_report", L"Republic report",
                        10, onClick, userData};
if (api && api->structSize >= offsetof(TsmVanillaUIExtenderApi, registerSidebarAction)
                             + sizeof(api->registerSidebarAction)
        && api->registerSidebarAction) {
    int accepted = api->registerSidebarAction(&action);
    // Check the return value and the loader log.
}
```

Install a 96 × 96 PNG at `media_soviet/editor/maintab_example_report.png`.
The suffix must match the action ID. Use a unique plugin prefix and 1 to 63
lowercase ASCII letters, digits or underscores. Supply 1 to 63 UTF-16 units
for the tooltip. The service copies both strings. It accepts up to 16 actions.
It appends actions after the game entries in ascending order, with ID as the
tie breaker. Duplicate IDs and missing icons fail registration. A collision
with a native tab skips that action when the game builds the list.

A click runs the callback without selecting a native panel. The plugin owns
any dialog or panel it opens. The demo shows two independent actions. To test
them, see [the demo instructions](DEMO.md).

## Evidence from the game files

These are executable-relative addresses in SOVIET64.exe, Steam build 26953348,
SHA-256 3EB4649C01C6A4E01F86ACE3BD8135D6359EC3774CF93E17AB69C0F1B65E6D28.
The English labels come from media_soviet/sovietEnglish.btf.
This is a static analysis. Live behavior remains unverified.

| Entry | Key | Text ID | Builder location |
| --- | --- | --- | --- |
| Settings | system | 0x44C | 0x3038B1 |
| Population statistics | population | 0x4B0 | 0x303D98 |
| Economy and trade | trade | 0x5DC | 0x304988 |

The function at 0x303850 clears the vector at world + 0xC6A8. It adds
0x68-byte records. The construction list at world + 0xC968 has a different
record size of 0xB0. The sidebar builder calls 0x471320 when the vector is
full and 0x47ED50 to construct entries. It also calls 0x46DCD0 for child items.

| Main tab offset | File evidence |
| --- | --- |
| +0x01 | Key used at 0x2B1FD8 to format editor/maintab_%s.png |
| +0x44 | Text ID read at 0x357350 |
| +0x48 | Child vector with end at +0x50, read at 0x2B2041 |
| +0x60 | Texture pointer stored at 0x2B200F and read at 0xC1330 |

## Normal play and the editor

The loop at 0xC1215 selects system and building editor keys. The regular
sidebar uses a separate filtered list at 0x33C884. It adds a visible record
pointer at 0x33CD21. The draw loop reads the texture at 0x33E138. After a
hit, it gets the tooltip at 0x33E383 and checks for a press at 0x33E3DB.
The native selection write follows at 0x33E454.

Vanilla UI Extender appends with 0x46DC10 after the main tab builder returns. It skips
an active list to protect the selected pointer. The native texture loader
runs after the builder at 0xAEC70. The service routes the two normal sidebar
calls through the current text and input import slots. This keeps later
plugin hooks in the chain. For a registered action, the service checks the
game input block and uses GetMouseLeftPressAOff to consume one press.
The editor handler remains unchanged.

## Verification

The local tests use simulated tab records and mouse input. Check in a
disposable republic with both small and large interface scales. Check the
tooltips, Settings, Population statistics and Economy and trade. Check with
a game tool active and after a reload. Look for "Vanilla UI Extender sidebar inserted"
and "Vanilla UI Extender Demo clicked" in tesmioloader.log.
