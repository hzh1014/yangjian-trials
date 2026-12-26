param([string]$Game = '.\Builds\V0.1.8\Windows\YangJian.exe', [switch]$Profile)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Game).Path
$logs = Join-Path (Split-Path -Parent $PSScriptRoot) 'Saved\Validation'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
# Short, independent input sequences avoid the Win64 launcher's command length limit.
function Test-CourtEntry([string]$Direction) {
$log = Join-Path $logs ("Court-$Direction-{0:yyyyMMdd-HHmmss}.log" -f (Get-Date))
$options = @('-unattended','-YJPractice','-nop4','-nosound','-nosplash','-NoAnalytics',('-AbsLog="{0}"' -f $log))
if ($Profile) {
    $options += @('-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-dx12')
    $steps = [ordered]@{90='Shot'; 150='StartFPSChart'; 510='StopFPSChart'; 540='Quit'}
} else {
    $options += @('-nullrhi','-NoShaderCompile','-UseFixedTimeStep','-FPS=30')
    $steps = [ordered]@{12='LogLoc';14='Input.+key LeftShift';15="Input.+key $Direction";
        65='Input.+key SpaceBar';70='Input.-key SpaceBar';122='LogLoc';130='Quit'}
}
$commands = foreach ($step in $steps.GetEnumerator()) { ('DEFER ' * $step.Key) + $step.Value }
$options += ('-ExecCmds="{0}"' -f ($commands -join ','))
$p = Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path -Parent $exe) -WindowStyle Hidden -PassThru -Wait
if (!(Test-Path -LiteralPath $log)) { throw "Launch failed for $Direction, exit $($p.ExitCode)" }
$lines = Get-Content -LiteralPath $log -Encoding UTF8
if ($p.ExitCode -ne 0 -or $lines -match 'Fatal error:|: Error:|Ensure condition failed:|Failed to compile Material' -or
    !($lines -match 'Bringing World /Game/YangJian/Maps/L_Guanjiangkou')) { throw "Court failed. Check $log" }
if ($Profile) {
    $result = $lines -match 'Average FPS|Avg FPS|FPS average|FPSChart:.*frames'
    if (!$result) { throw "Missing FPS data in $log" }
    $result
    return
}
$poses = @(foreach ($line in $lines) {
    if ($line -match 'LogCheatManager: (?:Log: )?BugItGo ([-.\d]+) ([-.\d]+) ([-.\d]+) ') {
        [pscustomobject]@{X=[double]$Matches[1]; Y=[double]$Matches[2]; Z=[double]$Matches[3]}
    }
})
$poses | Format-Table
if ($poses.Count -ne 2 -or [math]::Abs($poses[0].X) -gt 1 -or [math]::Abs($poses[0].Y) -gt 1) { throw "Spawn failed. Check $log" }
foreach ($pos in $poses) {
    if ([math]::Abs($pos.Z-96) -gt 6 -or [math]::Max([math]::Abs($pos.X),[math]::Abs($pos.Y)) -gt 1410) { throw "Off platform. Check $log" }
}
$extent = @{W=$poses[1].X;D=$poses[1].Y;S=(-$poses[1].X);A=(-$poses[1].Y)}
if ($extent[$Direction] -lt 1380) { throw "Unexpected wall. Check $log" }
Write-Host "Court bounds passed. Log $log"
}
if ($Profile) { Test-CourtEntry 'Profile' }
else { foreach ($key in 'W','D','S','A') { Test-CourtEntry $key } }
