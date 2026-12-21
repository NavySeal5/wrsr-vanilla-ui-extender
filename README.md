# BuildMenu 1.1.0

BuildMenu adds buttons to existing and custom construction sections in Workers & Resources 1.2.0.9.
It uses TesmioLoader API 4. Build with Visual Studio 2022 and PowerShell.
Run ./build.ps1 -Sdk PATH with the loader src directory. The script runs the local tests.

Close the game. Copy build/BuildMenu.dll to tesmioloader/plugins in the game folder.
Enable BuildMenu in the launcher. Restart the game. Replace this DLL to update.
Remove it to uninstall. Dependent mods lose their menu buttons. A Workshop
subscription to a dependent mod does not install this DLL.

## Plugin authors

Include buildmenu_api.h. In TsmPluginStart check that TsmHost covers consume.
Request TSM_SERVICE_BUILDMENU with TSM_BUILDMENU_VERSION. Check the returned
pointer, structSize and registerItem. Pass a TsmBuildMenuItem with its size.
A return value of 1 means accepted. Check the loader log for menu construction errors.

Choose a category from [the category list](CATEGORIES.md). Supply unique ASCII item and section IDs (63 bytes maximum),
a section title (127 UTF-16 units maximum) and a game icon path (511 bytes maximum).
Use the same section ID, title and sectionOrder to share a custom section.
Lower orders come first. IDs break ties. The service copies all strings.
Keep the callback and context valid until exit. Queue work and return immediately.
Register only during startup. The limit is 64 custom buttons and 128 total items per category.

Test in a disposable republic. Check Water and Sewage, click each custom button,
then reload and check for duplicates. Test both plugin load orders. Other plugins
that patch the same native functions directly can prevent registration.

## Existing game sections

The version 1 service keeps its original registerItem function. BuildMenu 1.1
adds registerNative at the end of the function table. Check the size before use.
The installed Dynamic Rivers consumer can keep its original API header.

```cpp
// api is the service pointer. onClick is a void(void*) callback.
TsmBuildMenuItem item{sizeof(item), "example.roads", "roads", nullptr, nullptr,
                      "gui/example.png", 0, 10, onClick, nullptr};
if (api && api->structSize >= offsetof(TsmBuildMenuApi, registerNative)
                            + sizeof(api->registerNative) && api->registerNative) {
    int accepted = api->registerNative(&item, 0x105d3, 1);
    // Check accepted before you report success.
}
```

The position counts original buttons from the start of the section. Use 0 for
the first position, 1 after the first original button, or -1 for the end.
The service sorts requests for the same position by itemOrder, then by item ID.
It ignores section, sectionTitle and sectionOrder for native insertions.
An absent or empty section or a position beyond its end skips that insertion.
The loader log shows the number of applied requests. Custom sections follow
the original sections. See [the demo](DEMO.md) for a working consumer.

## Native integration

For Steam build 26953348 the category builder runs from RVA 0x550B0 to
0x90FC5. The call at 0x90FA7 follows the final section boundary. BuildMenu
extends the category list there and forwards to the current call target.
The game owns all vectors. The service uses the game functions to append,
moves whole item records and adjusts the cumulative section ends.
The section catalog uses title IDs from the builder and labels from the
English language file. Other interface languages use the same IDs.
