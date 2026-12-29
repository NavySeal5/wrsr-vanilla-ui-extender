# Install the two tested DLLs locally. Use -Check for a read-only comparison.
param(
    [string]$Game='D:\SteamLibrary\steamapps\common\SovietRepublic',
    [switch]$Check
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\package.ps1"
$plugins = Join-Path $Game 'tesmioloader\plugins'
if (!(Test-Path -LiteralPath $plugins -PathType Container)) { throw "Missing loader folder $plugins" }
if (!$Check -and (Get-Process -Name SOVIET64 -ErrorAction SilentlyContinue)) {
    throw 'Close Soviet Republic before you install the test DLLs.'
}
$core = Get-ExtenderPackage
$demo = Get-ExtenderPackage -Demo
foreach ($package in $core,$demo) {
    if ((Get-ExtenderManifest $package) -cne (Get-Content -LiteralPath $package.Manifest -Raw).Trim()) {
        throw "Build and test $($package.Name) again."
    }
}
$archives = foreach ($package in $core,$demo) {
    (Get-FileHash -LiteralPath "$extenderBuild\$($package.Name)-$($package.Version)-source.zip").Hash
}
if ($archives[0] -ne $archives[1]) { throw 'The source archives differ. Build both DLLs from the same source.' }
if (!$Check) {
    & "$PSScriptRoot\stage.ps1" -Game $Game
    & "$PSScriptRoot\stage.ps1" -Game $Game -Demo
}
& "$PSScriptRoot\stage.ps1" -Game $Game -Check
& "$PSScriptRoot\stage.ps1" -Game $Game -Check -Demo
foreach ($package in $core,$demo) {
    $file = "$($package.Name).dll"
    $dest = Join-Path $plugins $file
    $source = Join-Path $extenderBuild $file
    $expected = (Get-Content -LiteralPath $package.Manifest -Raw | ConvertFrom-Json).Files."plugins\$file"
    if (!$Check) { Copy-Item -LiteralPath $source -Destination $dest -Force }
    if ((Get-FileHash -LiteralPath $dest).Hash -ne $expected) { throw "Different DLL in $dest" }
    "Verified $file $($package.Version) $expected"
}
$settings = Join-Path $plugins 'VanillaUIExtender.ini'
if (!$Check -and !(Test-Path -LiteralPath $settings)) {
    [IO.File]::Copy("$extenderBuild\VanillaUIExtender.ini",$settings,$false)
}
'Check the two plugin switches in the launcher. The installer keeps your loader settings.'
