param(
    [string]$Editor = 'D:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe',
    [string]$Game,
    [switch]$Render
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$logs = Join-Path $root 'Saved\Validation'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$exe = if ($Game) { $Game } else { $Editor }
$exe = (Resolve-Path -LiteralPath $exe).Path
$mode = if ($Game) { 'Win64' } else { 'EditorGame' }
if ($Render) { $mode += '-DX12' }
$log = Join-Path $logs ("{0}-{1:yyyyMMdd-HHmmss}.log" -f $mode,(Get-Date))

# Each DEFER delays one game tick. Measure steady-speed intervals, not acceleration.
$keys = [ordered]@{
    12 = 'LogLoc'
    13 = 'GetAllLocation /Script/Engine.PlayerCameraManager'
    15 = 'Input.+key W'
    26 = 'LogLoc'
    33 = 'LogLoc'
    34 = 'Input.+key LeftShift'
    41 = 'LogLoc'
    48 = 'LogLoc'
    49 = 'Input.-key LeftShift'
    57 = 'LogLoc'
    64 = 'LogLoc'
    65 = 'Input.-key W'
    80 = 'LogLoc'
    81 = 'GetAllLocation /Script/Engine.PlayerCameraManager'
    82 = 'Input.+key SpaceBar'
    88 = 'Input.-key SpaceBar'
    96 = 'LogLoc'
    126 = 'LogLoc'
    128 = 'Input.+key MouseX 3'
    134 = 'Input.-key MouseX'
    140 = 'LogLoc'
    141 = 'GetAllLocation /Script/Engine.PlayerCameraManager'
    147 = 'Quit'
}
$commands = foreach ($step in $keys.GetEnumerator()) {
    ('DEFER ' * $step.Key) + $step.Value
}
# Check the camera arm at several points on the flat court and
# verify the camera stays behind the player.
$commands += ('DEFER ' * 33) + 'GetAllLocation /Script/Engine.PlayerCameraManager'
# Capture during the jump, after the first frames of level streaming.
if ($Render) { $commands += ('DEFER ' * 96) + 'Shot' }
$options = @()
if (!$Game) { $options += @(('"{0}\YangJian.uproject"' -f $root), '-game') }
$options += @('-unattended','-YJPractice','-nop4','-nosound','-nosplash','-NoAnalytics','-UseFixedTimeStep','-FPS=30',
    ('-AbsLog="{0}"' -f $log), ('-ExecCmds="{0}"' -f ($commands -join ',')))
if ($Render) { $options += @('-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-dx12') }
else { $options += @('-nullrhi','-NoShaderCompile') }

Write-Host "Running $mode. Log: $log"
$process = Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path -Parent $exe) -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -ne 0) { throw "Process exit $($process.ExitCode). Check $log" }
$lines = Get-Content -LiteralPath $log -Encoding UTF8
if ($lines -match 'Fatal error:|: Error:|Ensure condition failed:|Failed to load map') {
    throw "UE reported a runtime error. Check $log"
}
if (!($lines -match 'Bringing World /Game/YangJian/Maps/L_Guanjiangkou')) { throw 'Unexpected map' }
if ($Render -and !($lines -match 'LogD3D12RHI:.*(Creating D3D12|Chosen D3D12|Chosen Adapter|Creating Direct3D|Using Adapter|D3D12 device)')) {
    throw 'Unable to confirm a Direct3D 12 device'
}
if ($Render) {
    $width = $lines -match 'systemresolution\.resx=' | Select-Object -Last 1
    $height = $lines -match 'systemresolution\.resy=' | Select-Object -Last 1
    if ($width -notmatch 'resx="1920"' -or $height -notmatch 'resy="1080"') {
        throw "Expected 1920x1080. Check $log"
    }
}
$poses = @(
    foreach ($line in $lines) {
        if ($line -match 'LogCheatManager: (?:Log: )?BugItGo ([-.\d]+) ([-.\d]+) ([-.\d]+) ([-.\d]+) ([-.\d]+) ') {
            [pscustomobject]@{ X=[double]$Matches[1]; Y=[double]$Matches[2]; Z=[double]$Matches[3]; Yaw=[double]$Matches[5] }
        }
    }
)
$cameras = @(
    foreach ($line in $lines) {
        if ($line -match 'PlayerCameraManager_\d+ \(([-.\d]+), ([-.\d]+), ([-.\d]+)\)') {
            [pscustomobject]@{ X=[double]$Matches[1]; Y=[double]$Matches[2]; Z=[double]$Matches[3] }
        }
    }
)
if ($poses.Count -ne 11 -or $cameras.Count -ne 4) {
    throw "Incomplete samples: $($poses.Count) pawn, $($cameras.Count) camera"
}
function Get-PlanarDistance($a, $b) {
    [math]::Sqrt([math]::Pow($a.X - $b.X, 2) + [math]::Pow($a.Y - $b.Y, 2))
}
$walk = Get-PlanarDistance $poses[1] $poses[2]
$run = Get-PlanarDistance $poses[3] $poses[4]
$released = Get-PlanarDistance $poses[5] $poses[6]
$travel = Get-PlanarDistance $poses[0] $poses[7]
$follow = Get-PlanarDistance $cameras[0] $cameras[1]
$orbit = Get-PlanarDistance $cameras[2] $cameras[3]
$rise = $poses[8].Z - $poses[7].Z
$yaw = [math]::Abs($poses[10].Yaw - $poses[9].Yaw)
Write-Host ('Total travel {0:F1} cm, platform camera travel {1:F1} cm, jump {2:F1} cm, turn {3:F1} deg, orbit {4:F1} cm' -f $travel,$follow,$rise,$yaw,$orbit)
Write-Host ('Seven ticks: move {0:F1}, sprint {1:F1}, released {2:F1} cm' -f $walk,$run,$released)
if ($walk -lt 40 -or $travel -lt 250) { throw 'Forward movement failed' }
if ([math]::Abs((Get-PlanarDistance $poses[0] $poses[2]) - $follow) -gt 3 -or
    [math]::Abs((Get-PlanarDistance $poses[2] $cameras[1]) - 400) -gt 3) { throw 'Camera failed to follow on platform' }
$arm = Get-PlanarDistance $poses[7] $cameras[2]
if ($arm -lt 30 -or $arm -gt 401 -or $cameras[2].X -ge $poses[7].X) { throw 'Camera out of range on court' }
if ($rise -lt 35 -or [math]::Abs($poses[9].Z - $poses[7].Z) -gt 5) { throw 'Jump or landing failed' }
if ($yaw -lt 1 -or $orbit -lt 5 -or (Get-PlanarDistance $poses[9] $poses[10]) -gt 5) { throw 'Camera orbit failed' }
if ($run -lt 1.2 * $walk -or [math]::Abs($released - $walk) -gt 0.1 * $walk) { throw 'Sprint or release failed' }
Write-Host "$mode movement checks passed"
