param(
    [string]$Engine='D:\Epic Games\UE_5.8\Engine',
    [switch]$Package,
    [switch]$RefreshFiles
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=(Resolve-Path -LiteralPath "$root\YangJian.uproject").Path
$engineRoot=(Resolve-Path -LiteralPath $Engine).Path
$versionLine=Select-String -LiteralPath "$root\Config\DefaultGame.ini" -Pattern '^ProjectVersion=(\d+\.\d+\.\d+)$'
if(@($versionLine).Count -ne 1){throw 'Expected one ProjectVersion in DefaultGame.ini'}
$version=$versionLine.Matches[0].Groups[1].Value
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$logs=Join-Path $root 'Saved\Validation'
New-Item -ItemType Directory -Path $logs -Force|Out-Null
$archive=Join-Path $root "Builds\V$version"
if($Package -and (Test-Path -LiteralPath $archive)){$archive="$archive-$stamp"}
$previousNoProxy=$env:NO_PROXY
$previousTelemetry=$env:DOTNET_CLI_TELEMETRY_OPTOUT
function Invoke-YangJianBuildStep([string]$Step,[string]$Program,[string[]]$Parameters) {
    $log="$logs\V$version-$stamp-$Step.log"
    Write-Host "$Step  $log"
    & $Program @Parameters *> $log
    $code=$LASTEXITCODE
    if($code -ne 0 -or (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|: Error:|Fatal error:|Ensure condition' -Quiet)){
        Get-Content -LiteralPath $log -Tail 16
        throw "$Step failed ($code). Check $log"
    }
    Get-Content -LiteralPath $log -Tail 4
}
Push-Location -LiteralPath $root
try{
    $env:NO_PROXY="$previousNoProxy,localhost,127.0.0.1,::1,[::1]"
    $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
    if($RefreshFiles){
        $dotnet="$engineRoot\Binaries\ThirdParty\DotNet\10.0\win-x64\dotnet.exe"
        $ubt="$engineRoot\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
        Invoke-YangJianBuildStep 'ProjectFiles' $dotnet @($ubt,'-ProjectFiles',"-Project=$project",'-game','-rocket','-2026')
        $contents=Get-Content -LiteralPath "$root\Intermediate\ProjectFiles\YangJian.vcxproj" -Raw
        foreach($src in Get-ChildItem -Path "$root\Source\YangJian\*.cpp","$root\Source\YangJian\*.h"){
            if(!$contents.Contains($src.Name)){throw "Missing project entry $($src.Name)"}
        }
    }
    Invoke-YangJianBuildStep 'Editor' "$engineRoot\Build\BatchFiles\Build.bat" @(
        'YangJianEditor','Win64','Development',"-Project=$project",'-WaitMutex',
        '-NoHotReloadFromIDE','-MaxParallelActions=1','-NoEngineChanges')
    if($Package){
        if(Test-Path -LiteralPath $archive){throw "Archive already exists $archive"}
        Invoke-YangJianBuildStep 'Package' "$engineRoot\Build\BatchFiles\RunUAT.bat" @(
            'BuildCookRun',"-project=$project",'-platform=Win64','-clientconfig=Development',
            '-build','-skipbuildeditor','-cook','-map=/Game/YangJian/Maps/L_Guanjiangkou',
            '-stage','-pak','-iostore','-archive',"-archivedirectory=$archive",
            '-noP4','-unattended','-utf8output','-ubtargs=-MaxParallelActions=1',
            '-AdditionalCookerOptions=-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=13')
        $exe=Join-Path $archive 'Windows\YangJian.exe'
        if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "Entry missing $exe"}
        Write-Host "Local game $exe"
    }
} finally {
    $env:NO_PROXY=$previousNoProxy
    $env:DOTNET_CLI_TELEMETRY_OPTOUT=$previousTelemetry
    Pop-Location
}
