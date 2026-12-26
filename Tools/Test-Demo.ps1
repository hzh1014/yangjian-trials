param(
    [string]$Game,
    [string]$Editor = 'D:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe',
    [switch]$Render
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$logs = Join-Path $root 'Saved\Validation'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$exe = if ($Game) { (Resolve-Path -LiteralPath $Game).Path } else { $Editor }
$slot = Get-Random -Minimum 10000000 -Maximum 2000000000

function Test-TrialRun($name, $keys, $shots, $stop, $pattern) {
    $log = Join-Path $logs "Demo-$slot-$name.log"
    $commands = foreach ($item in $keys.GetEnumerator()) {
        ('DEFER ' * $item.Key) + 'Input.+key ' + $item.Value
        ('DEFER ' * ($item.Key+2)) + 'Input.-key ' + $item.Value
    }
    if ($Render) { foreach ($frame in $shots) { $commands += ('DEFER ' * $frame) + 'Shot' } }
    $commands += ('DEFER ' * $stop) + 'Quit'
    $options = @()
    if (!$Game) { $options += @(('"{0}\YangJian.uproject"' -f $root),'-game') }
    $options += @('-unattended','-nop4','-nosound','-nosplash','-NoAnalytics','-UseFixedTimeStep','-FPS=30',
        "-YJTestSlot=$slot",('-AbsLog="{0}"' -f $log),('-ExecCmds="{0}"' -f ($commands -join ',')))
    if ($Render) { $options += @('-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-dx12') }
    else { $options += @('-nullrhi','-NoShaderCompile') }
    Write-Host $log
    $p=Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path -Parent $exe) -WindowStyle Hidden -PassThru -Wait
    $lines=Get-Content -LiteralPath $log -Encoding UTF8
    $trace=($lines -match 'LogYangJian:') -join [Environment]::NewLine
    if ($Render -and !($lines -match 'LogSlate:.*DroidSansFallback.ttf')) { throw "Chinese font did not load. Check $log" }
    if ($name -eq 'Reopen' -and $trace -match '(?s)page=2 paused=1.*Player hit.*page=1 paused=0') {
        throw "Enemy hit during pause. Check $log"
    }
    if ($p.ExitCode -or $lines -match 'Fatal error:|: Error:|Ensure condition failed:|Trial save failed|Unreadable record' -or
        $trace -notmatch ('(?s)'+$pattern)) { Write-Host $trace; throw "Demo $name failed. Check $log" }
    Write-Host "Demo $name passed"
}
# Reach stage two, pause, disable hints and return to play. End with a checkpoint.
Test-TrialRun 'Training' ([ordered]@{
    15='Enter';23='Escape';29='Down';34='Down';39='Enter';45='Down';50='Down';55='Right'
    60='Escape';66='Escape';73='RightMouseButton';109='RightMouseButton';155='Enter'
}) @(10,21,37,59,149,165) 173 'Record checkpoint=0.*page=0 paused=1.*Trial start stage=1.*page=2 paused=1.*page=3 paused=1.*Options quality=1 fps=60 hints=0.*page=1 paused=0.*Trial cleared stage=1.*Trial start stage=2'
Test-TrialRun 'Guard' ([ordered]@{
    15='Enter';21='Q';34='RightMouseButton';66='RightMouseButton';116='Enter'
}) @(12,46,113,132) 139 'Record checkpoint=2 clears=0 hints=0.*Trial start stage=2.*Victory.*Saved checkpoint=3.*Trial cleared stage=2.*Trial start stage=3'
Test-TrialRun 'Defeat' ([ordered]@{
    15='Enter';21='Q';260='Enter'
}) @(257,274) 281 'Trial start stage=3 retries=0.*Defeat.*page=6 paused=1.*Elite ready hp=240 guard=100.*Trial start stage=3 retries=1'
Test-TrialRun 'Elite' ([ordered]@{
    15='Enter';21='Q';34='C';48='E';53='RightMouseButton';89='RightMouseButton'
    125='RightMouseButton';161='LeftMouseButton'
}) @(60,94,201) 207 'Record checkpoint=3.*Trial start stage=3.*Guard broken.*Victory.*Saved checkpoint=0 clears=1.*Trial cleared stage=3.*page=5 paused=1'
Test-TrialRun 'Reopen' ([ordered]@{15='Down';21='Enter';29='G';53='Escape';127='Escape'}) @(12,52,113) 167 'Record checkpoint=0 clears=1 hints=0.*Trial start stage=0.*Elite ready.*Spear thrust.*page=2 paused=1.*page=1 paused=0.*Player hit hp=80'
