param(
    [string]$Sdk,
    [string]$VS="$env:ProgramFiles\Microsoft Visual Studio\2022\Community"
)
$ErrorActionPreference='Stop'
Import-Module "$VS\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
. "$PSScriptRoot\package.ps1"
New-Item -ItemType Directory -Force $extenderBuild | Out-Null
$package = Start-ExtenderBuild -Demo
$Sdk = Resolve-ExtenderSdk $Sdk
Push-Location -LiteralPath $extenderBuild
try {
    $flags='/nologo','/MT','/O2','/std:c++20','/EHsc','/permissive-','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX',
           '/I..\include','/I..\src','/I..\demo',"/I$Sdk",'/W4','/WX'
    & "$extenderRoot\demo\demo_icons.ps1"
    & cl.exe @flags /LD /FeVanillaUIExtenderDemo.dll ..\demo\demo.cpp user32.lib
    if($LASTEXITCODE){throw 'Demo DLL build failed'}
    & cl.exe @flags /Fedemo_test.exe ..\tests\demo_test.cpp
    if($LASTEXITCODE){throw 'Demo test build failed'}
    & .\demo_test.exe
    if($LASTEXITCODE){throw 'Demo test failed'}
    Copy-ExtenderDocuments $package $Sdk
    Complete-ExtenderBuild $package
} finally {Pop-Location}
