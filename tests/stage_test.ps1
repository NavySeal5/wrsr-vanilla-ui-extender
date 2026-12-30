# Run the staging script on small test files under build.
$ErrorActionPreference='Stop'
$checkout = Split-Path -Parent $PSScriptRoot
$build = (Get-Item -LiteralPath "$checkout\build").FullName
$suite = Join-Path $build ('stage-test-' + [guid]::NewGuid().ToString('N'))
$game = Join-Path $suite 'game'
$wip = Join-Path $game 'media_soviet\workshop_wip'
$stage = Join-Path $suite 'scripts\stage.ps1'
$extenderId = '3865934143'
$sample = Join-Path $wip '9100000042'
function Assert-StageRejected([scriptblock]$Operation,[string]$Expected) {
    try { & $Operation | Out-Null }
    catch {
        if ($_.Exception.Message -notmatch $Expected) { throw }
        return
    }
    throw "Expected a staging error for $Expected"
}
function Get-TestItemFiles([string]$Folder) {
    $rows = foreach ($file in Get-ChildItem -LiteralPath $Folder -File -Recurse -Force | Sort-Object FullName) {
        $file.FullName + '=' + (Get-FileHash -LiteralPath $file.FullName).Hash
    }
    $rows -join '|'
}

New-Item -ItemType Directory -Path $suite | Out-Null
try {
    New-Item -ItemType Directory -Path $wip,"$suite\build\editor","$suite\build\gui" -Force | Out-Null
    New-Item -ItemType Directory -Path "$suite\scripts","$suite\src" | Out-Null
    foreach ($name in 'scripts\package.ps1','scripts\stage.ps1','README.md','src\version.h') {
        Copy-Item -LiteralPath (Join-Path $checkout $name) -Destination (Join-Path $suite $name)
    }
    . "$suite\scripts\package.ps1"
    foreach ($demo in $false,$true) {
        $spec = Start-ExtenderBuild -Demo:$demo
        foreach ($path in $spec.Files.Keys) {
            Set-Content -LiteralPath "$suite\build\$path" -Encoding ASCII -Value "$path 1.26.1 $($spec.Version)"
        }
        Complete-ExtenderBuild $spec | Out-Null
        & $stage -Game $game -Demo:$demo | Out-Null
        & $stage -Game $game -Demo:$demo -Check | Out-Null
    }
    $settings = 'plugins\VanillaUIExtender.ini'
    if (!(Test-Path -LiteralPath "$wip\$extenderId\$settings" -PathType Leaf) -or
        (Test-Path -LiteralPath "$sample\$settings")) { throw 'Only the extender item must include its settings.' }
    if (@(Get-ChildItem -LiteralPath $sample -Recurse -Filter '*.png').Count -ne 35) { throw 'Wrong icon count' }
    Add-Content -LiteralPath "$sample\workshopconfig.ini" -Value 'Custom metadata'
    $preview = Join-Path $sample 'previewimage.png'
    Set-Content -LiteralPath $preview -Value 'Player preview'
    $before = Get-TestItemFiles $sample
    & $stage -Game $game -Demo | Out-Null
    if ((Get-TestItemFiles $sample) -cne $before) { throw 'The preview or configuration changed.' }
    'PASS separate Workshop items, extender settings, exact icon list, hash verification and metadata preservation'

    $demoBuild = "$suite\build\VanillaUIExtenderDemo.dll"
    $demoFile = "$sample\plugins\VanillaUIExtenderDemo.dll"
    $source = Get-Content -LiteralPath "$suite\README.md" -Raw
    Set-Content -LiteralPath "$suite\README.md" -Value $source.Replace($spec.Version,'1.26.1')
    Assert-StageRejected { & $stage -Game $game -Demo } 'same version'
    Set-Content -LiteralPath "$suite\README.md" -Value $source
    Add-Content -LiteralPath $demoBuild -Value 'Untested version'
    Assert-StageRejected { & $stage -Game $game -Demo } 'differ from the tested build'
    Complete-ExtenderBuild $spec | Out-Null
    Assert-StageRejected { & $stage -Game $game -Demo -Check } 'differs from the tested build'
    Assert-StageRejected { & $stage -Game $game -Demo -Id $extenderId } 'Invalid item number'
    Assert-StageRejected { & $stage -Game $game -Id '..\other' } 'Invalid item number'
    & $stage -Game $game -Id 77 | Out-Null
    Assert-StageRejected { & $stage -Game $game -Id 77 -Demo } 'Unexpected item file'
    'PASS version in a log message, untested DLL, stale item, invalid ID and mixed items are rejected'

    $lock = [IO.File]::Open($preview,'Open','Read','None')
    try {
        $failed=$false
        try { & $stage -Game $game -Demo | Out-Null }
        catch { $failed=$true }
        if (!$failed) { throw 'Staging succeeded with a locked preview.' }
    } finally { $lock.Dispose() }
    if ((Get-TestItemFiles $sample) -cne $before) { throw 'A failed copy changed the item.' }
    & $stage -Game $game -Demo | Out-Null
    if ((Get-FileHash $demoFile).Hash -ne (Get-FileHash $demoBuild).Hash) { throw 'The item was not updated.' }
    if (Get-ChildItem -LiteralPath $wip -Filter '.vue-*' -Force) { throw 'A temporary folder remains.' }
    'PASS copy failure keeps the old item intact and a retry installs the new file'

    $before = Get-TestItemFiles $wip
    Rename-Item -LiteralPath "$suite\build\gui" -NewName 'pending'
    Assert-StageRejected { & $stage -Game $game -Demo } 'Missing or empty'
    New-Item -ItemType Directory -Path "$suite\build\gui" | Out-Null
    Copy-Item -LiteralPath "$suite\build\pending\vue_demo_3.png" -Destination "$suite\build\gui"
    Rename-Item -LiteralPath "$suite\build\editor" -NewName 'other'
    New-Item -ItemType Directory -Path "$suite\build\editor" | Out-Null
    Copy-Item -LiteralPath "$suite\build\other\maintab_vue_demo_a.png" -Destination "$suite\build\editor"
    Assert-StageRejected { & $stage -Game $game -Demo } 'Missing or empty'
    if ((Get-TestItemFiles $wip) -cne $before) { throw 'An incomplete build changed an item.' }
    'PASS a missing folder or 33 missing PNGs cannot change a staged item'
} finally {
    $dir = Get-Item -LiteralPath $suite -Force
    if ($dir.Parent.FullName -eq $build -and $dir.Name -match '^stage-test-[a-f0-9]{32}$' -and
        !($dir.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        Remove-Item -LiteralPath $dir.FullName -Recurse -Force
    }
}
