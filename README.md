# BuildMenu 1.0.0

BuildMenu adds custom sections to Plumbing in Workers & Resources 1.2.0.9.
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

Use category water. Supply unique ASCII item and section IDs (63 bytes maximum),
a section title (127 UTF-16 units maximum) and a game icon path (511 bytes maximum).
Use the same section ID, title and sectionOrder to share a custom section.
Lower orders come first. IDs break ties. The service copies all strings.
Keep the callback and context valid until exit. Queue work and return immediately.
Register only during startup. The limit is 64 custom buttons and 128 total items.

Test in a disposable republic. Check Water and Sewage, click each custom button,
then reload and check for duplicates. Test both plugin load orders. Other plugins
that patch the same native functions directly can prevent registration.
