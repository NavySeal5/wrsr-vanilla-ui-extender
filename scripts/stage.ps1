# Run after the build scripts. Use -Check to verify an item without changing it.
param(
    [string]$Game='D:\SteamLibrary\steamapps\common\SovietRepublic',
    [string]$Id,
    [switch]$Demo,
    [switch]$Check
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\package.ps1"
$package = Get-ExtenderPackage -Demo:$Demo
$extenderId = '3865934143'
$demoId = '9100000042'
if (!$PSBoundParameters.ContainsKey('Id')) { $Id = if ($Demo) { $demoId } else { $extenderId } }
if ($Id -cnotmatch '\A[1-9][0-9]{0,19}\z' -or ($Demo -and $Id -eq $extenderId) -or
    (!$Demo -and $Id -eq $demoId)) { throw "Invalid item number for $($package.Name)" }

$root = Get-Item -LiteralPath (Join-Path $Game 'media_soviet\workshop_wip')
if (!$root.PSIsContainer -or ($root.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
    throw 'The local workshop_wip folder must be a directory without a link.'
}
$item = Join-Path $root.FullName $Id
$manifest = Get-ExtenderManifest $package
if ($manifest -cne (Get-Content -LiteralPath $package.Manifest -Raw).Trim()) {
    throw "The files differ from the tested build of $($package.Name). Run the build again."
}
$tested = ($manifest | ConvertFrom-Json).Files
$metadata = 'workshopconfig.ini','previewimage.png'
$allowedFolders = @('plugins')
if ($Demo) { $allowedFolders += 'media_soviet','media_soviet\gui','media_soviet\editor' }

function Test-ExtenderItem([string]$Folder, [switch]$Complete) {
    $dir = Get-Item -LiteralPath $Folder -Force
    if (!$dir.PSIsContainer -or $dir.Parent.FullName -ne $root.FullName -or
        ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Invalid item folder $Folder" }
    foreach ($entry in Get-ChildItem -LiteralPath $Folder -Force -Recurse) {
        $path = $entry.FullName.Substring($dir.FullName.Length+1)
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Unexpected link $path" }
        if ($entry.PSIsContainer) {
            if ($path -notin $allowedFolders) { throw "Unexpected item folder $path" }
        } elseif (!$Complete -and $path -eq 'source.zip') {
            # The previous release included this archive. Omit it from the new item.
            continue
        } elseif ($path -notin $metadata -and $path -notin $package.Files.Values) {
            throw "Unexpected item file $path. Check the item number and remove obsolete files before staging."
        }
    }
    $ini = Join-Path $Folder 'workshopconfig.ini'
    if ($Complete -or (Test-Path -LiteralPath $ini)) {
        $config = Get-Content -LiteralPath $ini -Raw
        $ids = [regex]::Matches($config,'(?m)^\s*\$ITEM_ID\s+(\S+)\s*$')
        if ($ids.Count -ne 1 -or $ids[0].Groups[1].Value -ne $Id -or
            $config -notmatch '(?m)^\s*\$ITEM_TYPE\s+WORKSHOP_ITEMTYPE_SCRIPT\s*$') {
            throw "The Workshop configuration does not match script item $Id."
        }
        $title = [regex]::Match($config,'(?m)^\s*\$ITEM_NAME\s+"([^"]+)"').Groups[1].Value
        if (($title -like 'Vanilla UI Extender*' -and ($title -like 'Vanilla UI Extender Demo*') -ne [bool]$Demo) -or
            ($title -notlike 'Vanilla UI Extender*' -and !(Test-Path -LiteralPath "$Folder\plugins\$($package.Name).dll"))) {
            throw "The Workshop item does not match $($package.Name)."
        }
    }
    if ($Complete) {
        foreach ($path in $package.Files.Values) {
            $hash = (Get-FileHash -LiteralPath (Join-Path $Folder $path) -Algorithm SHA256).Hash
            if ($hash -cne $tested.$path) { throw "The item differs from the tested build at $path" }
        }
    }
}

if ($Check) {
    Test-ExtenderItem $item -Complete
    "Verified $($package.Name) $($package.Version) in $item"
    return
}
$exists = Test-Path -LiteralPath $item
if ($exists) { Test-ExtenderItem $item }

# Prepare all files on the same volume. Never edit a live item one file at a time.
$token = [guid]::NewGuid().ToString('N')
$next = Join-Path $root.FullName ".vue-$token-next"
$old = Join-Path $root.FullName ".vue-$token-old"
function Remove-ExtenderTemporaryFolder([string]$Folder) {
    if (!(Test-Path -LiteralPath $Folder)) { return }
    $dir = Get-Item -LiteralPath $Folder -Force
    if ($dir.FullName -notin $next,$old -or $dir.Parent.FullName -ne $root.FullName) {
        throw "Unexpected temporary folder $Folder"
    }
    Test-ExtenderItem $dir.FullName
    Remove-Item -LiteralPath $dir.FullName -Recurse -Force
}
New-Item -Path $next -ItemType Directory | Out-Null
try {
    foreach ($subdir in $allowedFolders) {
        New-Item -Path (Join-Path $next $subdir) -ItemType Directory | Out-Null
    }
    foreach ($file in $package.Files.Keys) {
        Copy-Item -LiteralPath (Join-Path $extenderBuild $file) -Destination (Join-Path $next $package.Files[$file])
    }
    foreach ($name in $metadata) {
        $source = Join-Path $item $name
        if (Test-Path -LiteralPath $source -PathType Leaf) {
            $dest = Join-Path $next $name
            Copy-Item -LiteralPath $source -Destination $dest
            if ((Get-FileHash -LiteralPath $dest).Hash -ne (Get-FileHash -LiteralPath $source).Hash) {
                throw "Could not preserve $name"
            }
        }
    }
    $ini = Join-Path $next 'workshopconfig.ini'
    if (!(Test-Path -LiteralPath $ini)) {
        $title = 'Vanilla UI Extender (1.2.0.9)'
        $text = 'Shared interface functions for other mods. Requires TesmioLoader.'
        if ($Demo) {
            $title = 'Vanilla UI Extender Demo'
            $text = 'Example buttons and panels. Requires TesmioLoader and Vanilla UI Extender.'
        }
        $lines = @(('$ITEM_ID '+$Id), '$OWNER_ID 0', '$ITEM_TYPE WORKSHOP_ITEMTYPE_SCRIPT', '$VISIBILITY 2',
                   ('$ITEM_NAME "' + $title + '"'), ('$ITEM_DESC "' + $text + '"'), '$END')
        Set-Content -LiteralPath $ini -Value $lines -Encoding ASCII
    }
    Test-ExtenderItem $next -Complete
    if ($exists) { [IO.Directory]::Move($item,$old) }
    try { [IO.Directory]::Move($next,$item) }
    catch {
        if ($exists) { [IO.Directory]::Move($old,$item) }
        throw
    }
    if ($exists) { Remove-ExtenderTemporaryFolder $old }
} finally {
    Remove-ExtenderTemporaryFolder $next
}
"Staged $($package.Name) $($package.Version) in $item"
