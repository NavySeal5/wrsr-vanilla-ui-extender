# Copies the files that players need into the workshop_wip folder. Run it after build.ps1.
# With -Demo it stages the demo and its icons. Run it then after build_demo.ps1.
param(
    [string]$Game='D:\SteamLibrary\steamapps\common\SovietRepublic',
    # Local number. Change it when Steam gives the item its own number.
    [string]$Id,
    [switch]$Demo
)
$ErrorActionPreference='Stop'
$wip=Join-Path $Game 'media_soviet\workshop_wip'
if(!(Test-Path -LiteralPath $wip -PathType Container)){throw "Folder not found: $wip"}
$file='VanillaUIExtender.dll'
$name='Vanilla UI Extender (1.2.0.9)'
$text='Shared interface functions for other mods. It adds their buttons to the game menus and shows their problem reports in the main menu. It needs TesmioLoader.'
$script='build.ps1'
if($Demo){
    $file='VanillaUIExtenderDemo.dll'
    $name='Vanilla UI Extender Demo'
    $text='Example buttons and panels for Vanilla UI Extender. It needs TesmioLoader and Vanilla UI Extender.'
    $script='build_demo.ps1'
}
if(!$Id){$Id=if($Demo){'9100000042'}else{'9100000040'}}
$dll="$PSScriptRoot\build\$file"
$version=[regex]::Match((Get-Content -Raw "$PSScriptRoot\README.md"),'^# Vanilla UI Extender (\d+\.\d+\.\d+)').Groups[1].Value
if(!$version -or ![Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($dll)).Contains($version)){
    throw "The DLL does not contain the README version '$version'. Run $script first."
}
$item=Join-Path $wip $Id
New-Item -ItemType Directory -Force "$item\plugins" | Out-Null
function Copy-Checked($from,$to){
    Copy-Item -LiteralPath $from -Destination $to -Force
    if((Get-FileHash -LiteralPath $from).Hash -ne (Get-FileHash -LiteralPath $to).Hash){throw "The staged file is different from the build: $to"}
}
Copy-Checked $dll "$item\plugins\$file"
if($Demo){
    # The extender finds the icons here. Nothing goes into the folders of the game.
    foreach($folder in 'gui','editor'){
        $icons=@(Get-ChildItem "$PSScriptRoot\build\$folder" -Filter '*vue_demo*.png')
        if(!$icons){throw "No demo icons in build\$folder. Run build_demo.ps1 first."}
        New-Item -ItemType Directory -Force "$item\media_soviet\$folder" | Out-Null
        foreach($icon in $icons){Copy-Checked $icon.FullName "$item\media_soviet\$folder\$($icon.Name)"}
    }
}
# Keep an existing file. It can contain the item number and the description from the game.
$config="$item\workshopconfig.ini"
if(!(Test-Path -LiteralPath $config)){
    $content=@"
`$ITEM_ID $Id
`$OWNER_ID 0
`$ITEM_TYPE WORKSHOP_ITEMTYPE_SCRIPT
`$VISIBILITY 2
`$ITEM_NAME "$name"
`$ITEM_DESC "$text"
`$END
"@
    [IO.File]::WriteAllText($config,($content -replace "`r?`n","`r`n")+"`r`n",[Text.Encoding]::ASCII)
}
"Staged version $version in $item"
