# Copies the files that players need into the workshop_wip folder. Run it after build.ps1.
param(
    [string]$Game='D:\SteamLibrary\steamapps\common\SovietRepublic',
    # Local number. Change it when Steam gives the item its own number.
    [string]$Id='9100000040'
)
$ErrorActionPreference='Stop'
$wip=Join-Path $Game 'media_soviet\workshop_wip'
if(!(Test-Path -LiteralPath $wip -PathType Container)){throw "Folder not found: $wip"}
$dll="$PSScriptRoot\build\VanillaUIExtender.dll"
$version=[regex]::Match((Get-Content -Raw "$PSScriptRoot\README.md"),'^# Vanilla UI Extender (\d+\.\d+\.\d+)').Groups[1].Value
if(!$version -or ![Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($dll)).Contains($version)){
    throw "The DLL does not contain the README version '$version'. Run build.ps1 first."
}
$item=Join-Path $wip $Id
New-Item -ItemType Directory -Force "$item\plugins" | Out-Null
$staged="$item\plugins\VanillaUIExtender.dll"
Copy-Item -LiteralPath $dll -Destination $staged -Force
if((Get-FileHash $dll).Hash -ne (Get-FileHash $staged).Hash){throw 'The staged DLL is different from the build.'}
# Keep an existing file. It can contain the item number and the description from the game.
$config="$item\workshopconfig.ini"
if(!(Test-Path -LiteralPath $config)){
    $text=@"
`$ITEM_ID $Id
`$OWNER_ID 0
`$ITEM_TYPE WORKSHOP_ITEMTYPE_SCRIPT
`$VISIBILITY 2
`$ITEM_NAME "Vanilla UI Extender (1.2.0.9)"
`$ITEM_DESC "Shared interface functions for other mods. It adds their buttons to the game menus and shows their problem reports in the main menu. It needs TesmioLoader."
`$END
"@
    [IO.File]::WriteAllText($config,($text -replace "`r?`n","`r`n")+"`r`n",[Text.Encoding]::ASCII)
}
"Staged version $version in $item"
