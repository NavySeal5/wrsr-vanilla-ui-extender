# Left sidebar investigation

## Finding

The left sidebar uses a separate main tab list. A plugin can probably add a
native icon and handle its click. The construction service cannot insert that
record through its existing category API. A custom panel also needs code for
drawing, focus, input and closing. No sidebar hooks are installed in 1.2.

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

The loop at 0xC1215 uses the list at RVA 0xA2B5C8. The game compares keys
and processes the click before it stores a pointer to the selected record at
0xC164A (world + 0xC6F0). It calls the main tab click sound at 0xC1669.
The code at 0x33C4C7 and 0x33C574 handles trade and population by name.
Adding a key alone cannot define a new panel.

## Recommended first implementation

1. Verify the list, item stride and selected pointer during clicks on Settings,
   Population statistics and Economy and trade in a disposable republic.
   Check the builder and texture loader order on startup and reload.
2. Add a separate optional registerSidebarAction function. Accept a unique key,
   title, icon and callback. Keep each action independent of category registration.
3. Insert after the stock builder and before texture loading. Confirm that no
   selected tab pointer survives a vector move. Keep all existing tabs in order.
4. Handle only plugin keys before the game changes the active tab. Queue the
   callback outside the input loop. Verify that one click gives one callback.
5. Check Escape, paused play, map editor, existing panels, small screens and
   UI scaling. Verify that no game tool receives the same click. Test custom
   panels separately after the action works.
