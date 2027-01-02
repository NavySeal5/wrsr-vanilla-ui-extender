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

function Copy-ExtenderDocuments($Package,[string]$Sdk) {
    $header = Join-Path $Sdk 'tesmio_api.h'
    if ((Get-FileHash -LiteralPath $header).Hash -notin @('5DAAF51EC1F6A5F279868BB039F01719931DFBA0BE69312A75863073CEAC04A6','33c9fae4acb1041708c7b1b4675b0eb4740f0af737e7a1968c0acb0c325fff3c')) {
        throw 'Use the documented TesmioLoader SDK for a release.'
    }
    $link = "https://github.com/NavySeal5/wrsr-vanilla-ui-extender/tree/v$($Package.Version)"
    if (!(Get-Content "$extenderRoot/docs/INSTALL.txt" -Raw).Contains($link)) { throw 'Check the source link.' }
    foreach ($file in 'LICENSE','docs/INSTALL.txt','VanillaUIExtender.ini') {
        Copy-Item -LiteralPath (Join-Path $extenderRoot $file) -Destination $extenderBuild -Force
    }
}

function Complete-ExtenderBuild($Package) {
    $manifest = Get-ExtenderManifest $Package
    Set-Content -LiteralPath $Package.Manifest -Value $manifest -Encoding ASCII
    "Verified $($Package.Name) $($Package.Version) with $($Package.Files.Count) files."
}
