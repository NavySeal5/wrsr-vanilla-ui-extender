param(
    [string]$Sdk,
    [string]$VS="$env:ProgramFiles\Microsoft Visual Studio\2022\Community"
)
$ErrorActionPreference='Stop'
Import-Module "$VS\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
. "$PSScriptRoot\package.ps1"
New-Item -ItemType Directory -Force $extenderBuild | Out-Null
$package = Start-ExtenderBuild
$Sdk = Resolve-ExtenderSdk $Sdk
Push-Location -LiteralPath $extenderBuild
try {
    $flags='/nologo','/MT','/O2','/std:c++20','/EHsc','/permissive-','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX',
           '/I..\include','/I..\src',"/I$Sdk",'/W4','/WX'
    & ml64.exe /nologo /c /I..\src\buildings ..\src\buildings\section_headings.asm
    if($LASTEXITCODE){throw 'Section heading assembly failed'}
    & ml64.exe /nologo /c ..\tests\section_heading_test.asm
    if($LASTEXITCODE){throw 'Section test assembly failed'}
    # Build the DLL and the test programs at the same time. Each has its own output names.
    $jobs=[ordered]@{'VanillaUIExtender.dll'=@('/LD','/FeVanillaUIExtender.dll','..\src\plugin.cpp','section_headings.obj')}
    foreach($name in 'menu','tools','native_choices','results'){
        $jobs["${name}_test"]=@("/Fe${name}_test.exe","..\tests\${name}_test.cpp")
    }
    foreach($name in 'place','section','speed','canvas','map','problem','icons','recovery','control','capabilities','rebuild'){
        $jobs["${name}_test"]=@("/Fe${name}_test.exe","..\tests\${name}_test.cpp",'section_headings.obj')
    }
    $jobs['section_test']+='section_heading_test.obj'
    function Start-Step($file,$arguments,$log){
        $p=Start-Process $file $arguments -NoNewWindow -PassThru -RedirectStandardOutput "$log.log" -RedirectStandardError "$log.err"
        $null=$p.Handle # Keeps the exit code available.
        $p
    }
    function Wait-Steps($steps,$what){
        $failed=@()
        foreach($name in $steps.Keys){
            $steps[$name].WaitForExit()
            Get-Content "$name.log","$name.err"
            if($steps[$name].ExitCode){$failed+=$name}
        }
        if($failed){throw "$what failed: $($failed -join ', ')"}
    }
    $steps=[ordered]@{}
    foreach($name in $jobs.Keys){
        $arguments=($flags+$jobs[$name]+'bcrypt.lib'|ForEach-Object{"`"$_`""}) -join ' '
        $steps[$name]=Start-Step 'cl.exe' $arguments $name
    }
    Wait-Steps $steps 'Build'
    $steps=[ordered]@{}
    foreach($name in $jobs.Keys){
        if($name -like '*test'){$steps[$name]=Start-Step "$PWD\$name.exe" ' ' $name}
    }
    Wait-Steps $steps 'Test'
    & "$extenderRoot\tests\stage_test.ps1"
    Copy-ExtenderDocuments $package $Sdk
    Complete-ExtenderBuild $package
} finally {Pop-Location}
