# All build and staging scripts use the same project and output directories.
$extenderRoot = Split-Path -Parent $PSScriptRoot
$extenderBuild = Join-Path $extenderRoot 'build'

function Resolve-ExtenderSdk([string]$Sdk) {
    if (!$Sdk) {
        $Sdk = Join-Path $extenderRoot 'sdk'
        if (!(Test-Path -LiteralPath "$Sdk\tesmio_api.h" -PathType Leaf)) {
            $Sdk = Join-Path $extenderRoot '..\earthworks-mod\external\TesmioLoader\src'
        }
    }
    if (!(Test-Path -LiteralPath "$Sdk\tesmio_api.h" -PathType Leaf)) {
        throw 'Use -Sdk to specify the directory that contains tesmio_api.h.'
    }
    # Resolve relative SDK paths before the compiler starts in build.
    (Get-Item -LiteralPath $Sdk).FullName
}

function Get-ExtenderPackage([switch]$Demo) {
    $header = Get-Content -LiteralPath "$extenderRoot\src\version.h" -Raw
    $version = [regex]::Match($header, '(?m)^#define VUE_VERSION "(\d+\.\d+\.\d+)"\r?$').Groups[1].Value
    $title = Get-Content -LiteralPath "$extenderRoot\README.md" -TotalCount 1
    if (!$version -or $title -cne "# Vanilla UI Extender $version") {
        throw 'The README and version.h must specify the same version.'
    }
    $name = if ($Demo) { 'VanillaUIExtenderDemo' } else { 'VanillaUIExtender' }
    $files = [ordered]@{}
    $files["$name.dll"] = "plugins\$name.dll"
    if (!$Demo) { $files["$name.ini"] = "plugins\$name.ini" }
    $files['LICENSE'] = 'LICENSE'
    $files['INSTALL.txt'] = 'INSTALL.txt'
    $files["$name-$version-source.zip"] = 'source.zip'
    if ($Demo) {
        $icons = @('editor\bottomtab_vue_demo.png')
        foreach ($letter in 'a','b','e','v','l','o','r','m','h','s') {
            $icons += "editor\maintab_vue_demo_$letter.png"
        }
        foreach ($n in (1..22)+@('gravel','gravel_active')) { $icons += "gui\vue_demo_$n.png" }
        foreach ($icon in $icons) { $files[$icon] = "media_soviet\$icon" }
    }
    [pscustomobject]@{
        Name = $name
        Version = $version
        Files = $files
        Manifest = "$extenderBuild\$name.manifest.json"
    }
}

function Get-ExtenderManifest($Package) {
    $hashes = [ordered]@{}
    foreach ($source in $Package.Files.Keys) {
        $path = Join-Path $extenderBuild $source
        if (!(Test-Path -LiteralPath $path -PathType Leaf) -or !(Get-Item -LiteralPath $path).Length) {
            throw "Missing or empty build file $source"
        }
        $hashes[$Package.Files[$source]] = (Get-FileHash -LiteralPath $path -Algorithm SHA256 -ErrorAction Stop).Hash
    }
    [ordered]@{Plugin=$Package.Name; Version=$Package.Version; Files=$hashes} | ConvertTo-Json -Compress
}

function Start-ExtenderBuild([switch]$Demo) {
    $package = Get-ExtenderPackage -Demo:$Demo
    # Invalidate the previous result even if the new build fails before it links.
    Set-Content -LiteralPath $package.Manifest -Value '{}' -Encoding ASCII
    $package
}

function New-ExtenderSources($Package,[string]$Sdk) {
    # Keep the project layout in source.zip. Use explicit paths to exclude local files.
    $sources = @(
        'LICENSE','README.md','VanillaUIExtender.ini','include/vanilla_ui_extender_api.h','include/buildmenu_api.h',
        'docs/INSTALL.txt','docs/releases/RELEASE-NOTES.md','docs/releases/TEST-RESULTS-1.28.0.md',
        'docs/releases/TEST-RESULTS-1.29.0.md','docs/releases/TEST-RESULTS-1.29.2.md',
        'docs/testing/IN-GAME-CHECKLIST.md','docs/testing/DEMO.md',
        'docs/api/README.md','docs/api/BUILDING-LAYOUT.md','docs/api/CATEGORIES.md',
        'docs/api/SIDEBAR.md','docs/api/TOP_BAR.md','docs/api/DRAWING.md',
        'docs/examples/FIRST-PLUGIN.md','docs/examples/CONSTRUCTION.md',
        'docs/examples/PANEL-TAB.md','docs/examples/BUILDING-SECTION.md','docs/examples/MAP-LAYER.md',
        'scripts/build.ps1','scripts/build_demo.ps1','scripts/package.ps1',
        'scripts/stage.ps1','scripts/prepare_test.ps1',
        'demo/demo.cpp','demo/demo_load.h','demo/demo_icons.ps1','demo/roads.inl',
        'src/plugin.cpp','src/version.h','src/callbacks.h','src/icons.inl','src/problems.inl',
        'src/construction/categories.h','src/construction/menu.h','src/construction/preview.inl',
        'src/construction/tools.inl','src/construction/control.inl','src/construction/native_choices.inl',
        'tests/tools_test.cpp','tests/control_test.cpp','tests/native_choices_test.cpp',
        'docs/api/NATIVE-TOOLS.md','docs/design/NATIVE-TOOLS.md',
        'src/capabilities.inl','src/construction/results.inl',
        'tests/capabilities_test.cpp','tests/results_test.cpp','tests/rebuild_test.cpp',
        'docs/api/CAPABILITIES.md','docs/api/MENU-RESULTS.md','docs/design/MENU-RESULTS.md',
        'src/buildings/building_actions.inl','src/buildings/building_sections.inl',
        'src/buildings/section_headings.asm','src/buildings/section_positions.inl',
        'src/buildings/section_routes.inl','src/buildings/section_sites.inc',
        'src/drawing/canvas.inl','src/drawing/map_layer.inl',
        'src/panels/main_menu.inl','src/panels/native_rows.inl','src/panels/place_hooks.inl',
        'src/panels/place_tabs.inl','src/panels/places.h','src/panels/sidebar.h','src/panels/tab_routes.inl',
        'src/topbar/speed.h','src/topbar/speed.inl',
        'tests/menu_test.cpp','tests/canvas_test.cpp','tests/demo_test.cpp','tests/icons_test.cpp',
        'tests/map_test.cpp','tests/place_test.cpp','tests/problem_test.cpp','tests/recovery_test.cpp',
        'tests/section_heading_test.asm','tests/section_test.cpp','tests/speed_test.cpp','tests/stage_test.ps1'
    )
    foreach ($file in 'LICENSE','docs/INSTALL.txt','VanillaUIExtender.ini') {
        Copy-Item -LiteralPath (Join-Path $extenderRoot $file) -Destination $extenderBuild -Force
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $out = Join-Path $extenderBuild "$($Package.Name)-$($Package.Version)-source.zip"
    $stream = [IO.File]::Open($out,'Create','Write','None')
    try {
        $zip = [IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($file in $sources) {
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Join-Path $extenderRoot $file),$file)
            }
            # Bundle only the unmodified header of the documented SDK revision.
            $header = Join-Path $Sdk 'tesmio_api.h'
            if ((Get-FileHash -LiteralPath $header).Hash -in @('5DAAF51EC1F6A5F279868BB039F01719931DFBA0BE69312A75863073CEAC04A6','33c9fae4acb1041708c7b1b4675b0eb4740f0af737e7a1968c0acb0c325fff3c')) {
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$header,'sdk/tesmio_api.h')
            } else {
                throw 'Use the documented TesmioLoader SDK for a release.'
            }
        } finally { $zip.Dispose() }
    } finally { $stream.Dispose() }
}

function Complete-ExtenderBuild($Package) {
    $manifest = Get-ExtenderManifest $Package
    Set-Content -LiteralPath $Package.Manifest -Value $manifest -Encoding ASCII
    "Verified $($Package.Name) $($Package.Version) with $($Package.Files.Count) files."
}
