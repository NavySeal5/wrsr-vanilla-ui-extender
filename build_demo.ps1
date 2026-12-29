param(
    [string]$Sdk="$PSScriptRoot\..\earthworks-mod\external\TesmioLoader\src",
    [string]$VS="$env:ProgramFiles\Microsoft Visual Studio\2022\Community"
)
$ErrorActionPreference='Stop'
Import-Module "$VS\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
New-Item -ItemType Directory -Force "$PSScriptRoot\build" | Out-Null
. "$PSScriptRoot\package.ps1"
$package = Start-ExtenderBuild -Demo
Push-Location "$PSScriptRoot\build"
try {
    $flags='/nologo','/MT','/O2','/std:c++20','/EHsc','/permissive-','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX',"/I$Sdk",'/W4','/WX'
    & "$PSScriptRoot/demo_icons.ps1"
    & cl.exe @flags /LD /FeVanillaUIExtenderDemo.dll ..\demo.cpp user32.lib
    if($LASTEXITCODE){throw 'Demo DLL build failed'}
    & cl.exe @flags /Fedemo_test.exe ..\demo_test.cpp
    if($LASTEXITCODE){throw 'Demo test build failed'}
    & .\demo_test.exe
    if($LASTEXITCODE){throw 'Demo test failed'}
    New-ExtenderSources $package $Sdk
    Complete-ExtenderBuild $package
} finally {Pop-Location}
