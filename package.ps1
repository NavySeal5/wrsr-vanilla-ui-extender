# Shared by the build and staging scripts. Paths are relative to the build folder.
function Get-ExtenderPackage([switch]$Demo) {
    $header = Get-Content -LiteralPath "$PSScriptRoot\version.h" -Raw
    $version = [regex]::Match($header, '(?m)^#define VUE_VERSION "(\d+\.\d+\.\d+)"\r?$').Groups[1].Value
    $title = Get-Content -LiteralPath "$PSScriptRoot\README.md" -TotalCount 1
    if (!$version -or $title -cne "# Vanilla UI Extender $version") {
        throw 'The README and version.h must specify the same version.'
    }
    $name = if ($Demo) { 'VanillaUIExtenderDemo' } else { 'VanillaUIExtender' }
    $files = [ordered]@{}
    $files["$name.dll"] = "plugins\$name.dll"
    $files['LICENSE'] = 'LICENSE'
    $files['INSTALL.txt'] = 'INSTALL.txt'
    $files["$name-$version-source.zip"] = 'source.zip'
    if ($Demo) {
        $icons = @('editor\bottomtab_vue_demo.png')
        foreach ($letter in 'a','b','e','v','l','o','r','m','h','s') {
            $icons += "editor\maintab_vue_demo_$letter.png"
        }
        foreach ($n in 1..17) { $icons += "gui\vue_demo_$n.png" }
        foreach ($icon in $icons) { $files[$icon] = "media_soviet\$icon" }
    }
    [pscustomobject]@{
        Name = $name
        Version = $version
        Files = $files
        Manifest = "$PSScriptRoot\build\$name.manifest.json"
    }
}

function Get-ExtenderManifest($Package) {
    $hashes = [ordered]@{}
    foreach ($source in $Package.Files.Keys) {
        $path = Join-Path "$PSScriptRoot\build" $source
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
    # Include the same source files in both packages. Exclude local logs and artwork.
    $sources = @(
        'LICENSE','INSTALL.txt','README.md','RELEASE-NOTES.md','IN-GAME-CHECKLIST.md','DEMO.md',
        'BUILDING-LAYOUT.md','CATEGORIES.md','SIDEBAR.md','TOP_BAR.md','DRAWING.md',
        'build.ps1','build_demo.ps1','demo_icons.ps1','package.ps1','stage.ps1','stage_test.ps1','prepare_test.ps1',
        'version.h','vanilla_ui_extender_api.h','buildmenu_api.h','plugin.cpp','demo.cpp','demo_load.h',
        'building_actions.inl','building_sections.inl','callbacks.h','canvas.inl','categories.h','icons.inl',
        'main_menu.inl','map_layer.inl','menu.h','native_rows.inl','place_hooks.inl','place_tabs.inl','places.h',
        'problems.inl','section_heading_test.asm','section_headings.asm','section_positions.inl','section_routes.inl',
        'section_sites.inc','sidebar.h','speed.h','speed.inl','tab_routes.inl','test.cpp','canvas_test.cpp',
        'demo_test.cpp','icons_test.cpp','map_test.cpp','place_test.cpp','problem_test.cpp','recovery_test.cpp',
        'section_test.cpp','speed_test.cpp'
    )
    $build = Join-Path $PSScriptRoot 'build'
    foreach ($file in 'LICENSE','INSTALL.txt') {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $build -Force
    }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $out = Join-Path $build "$($Package.Name)-$($Package.Version)-source.zip"
    $stream = [IO.File]::Open($out,'Create','Write','None')
    try {
        $zip = [IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($file in $sources) {
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Join-Path $PSScriptRoot $file),$file)
            }
            # Bundle only the unmodified header of the documented SDK revision.
            $header = Join-Path $Sdk 'tesmio_api.h'
            if ((Get-FileHash -LiteralPath $header).Hash -eq '5DAAF51EC1F6A5F279868BB039F01719931DFBA0BE69312A75863073CEAC04A6') {
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$header,'sdk/tesmio_api.h')
            } else {
                Write-Warning 'Different TesmioLoader SDK. Supply that SDK separately when you rebuild the source.'
            }
        } finally { $zip.Dispose() }
    } finally { $stream.Dispose() }
}

function Complete-ExtenderBuild($Package) {
    $manifest = Get-ExtenderManifest $Package
    Set-Content -LiteralPath $Package.Manifest -Value $manifest -Encoding ASCII
    "Verified $($Package.Name) $($Package.Version) with $($Package.Files.Count) files."
}
