param(
    [string]$Sdk="$PSScriptRoot\..\earthworks-mod\external\TesmioLoader\src",
    [string]$VS="$env:ProgramFiles\Microsoft Visual Studio\2022\Community"
)
$ErrorActionPreference='Stop'
Import-Module "$VS\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
New-Item -ItemType Directory -Force "$PSScriptRoot\build" | Out-Null
Push-Location "$PSScriptRoot\build"
try {
    $flags='/nologo','/MT','/O2','/std:c++20','/EHsc','/permissive-','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX',"/I$Sdk",'/W4','/WX'
    & ml64.exe /nologo /c ..\section_headings.asm
    if($LASTEXITCODE){throw 'Section heading assembly failed'}
    & cl.exe @flags /LD /FeVanillaUIExtender.dll ..\plugin.cpp section_headings.obj bcrypt.lib
    if($LASTEXITCODE){throw 'Vanilla UI Extender build failed'}
    & cl.exe @flags /Fetest.exe ..\test.cpp
    if($LASTEXITCODE){throw 'Test build failed'}
    & .\test.exe
    if($LASTEXITCODE){throw 'Test failed'}
    & cl.exe @flags /Feplace_test.exe ..\place_test.cpp section_headings.obj bcrypt.lib
    if($LASTEXITCODE){throw 'UI test build failed'}
    & .\place_test.exe
    if($LASTEXITCODE){throw 'UI test failed'}
    & ml64.exe /nologo /c ..\section_heading_test.asm
    if($LASTEXITCODE){throw 'Section test assembly failed'}
    & cl.exe @flags /Fesection_test.exe ..\section_test.cpp section_headings.obj section_heading_test.obj bcrypt.lib
    if($LASTEXITCODE){throw 'Section test build failed'}
    & .\section_test.exe
    if($LASTEXITCODE){throw 'Section test failed'}
    & cl.exe @flags /Fespeed_test.exe ..\speed_test.cpp section_headings.obj bcrypt.lib
    if($LASTEXITCODE){throw 'Speed test build failed'}
    & .\speed_test.exe
    if($LASTEXITCODE){throw 'Speed test failed'}
} finally {Pop-Location}
