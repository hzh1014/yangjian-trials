# Dot-source this file from a scenario. Use UE game input events with an isolated save slot.
function Invoke-YangJianReplay {
    param(
        [Parameter(Mandatory)][string]$Game,
        [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Name,
        [Parameter(Mandatory)][System.Collections.IDictionary]$Events,
        [Parameter(Mandatory)][int]$StopAt,
        [int[]]$Shots = @(),
        [int]$Slot = (Get-Random -Minimum 10000000 -Maximum 2000000000),
        [ValidateRange(15,120)][int]$Rate = 30,
        [switch]$Practice,
        [switch]$Render,
        [switch]$Audio
    )
    $ErrorActionPreference='Stop'
    if($Slot -le 0 -or $StopAt -le 0){ throw 'A test slot and quit frame are required' }
    $exe=(Resolve-Path -LiteralPath $Game).Path
    $folder=Split-Path -Parent $exe
    $logs=Join-Path (Split-Path -Parent $PSScriptRoot) 'Saved\Validation'
    New-Item -ItemType Directory -Path $logs -Force|Out-Null
    $tag="YJ-$Name-$Slot-$(Get-Date -Format 'yyyyMMddHHmmssfff')"
    $log="$logs\$tag.log"
    $filename="$tag.txt"
    $file=Join-Path $folder "YangJian\Binaries\$filename"
    if(Test-Path -LiteralPath $file){throw "Replay already exists $file"}
    $commands=@(
        foreach($event in $Events.GetEnumerator()){
            if($event.Key -ge $StopAt -or $event.Key -lt 1){ throw "Invalid event $($event.Key)" }
            foreach($action in $event.Value){('DEFER '*$event.Key)+$action}
        }
        if($Render){foreach($frame in $Shots){('DEFER '*$frame)+'Shot'}}
    )
    [IO.File]::WriteAllLines($file,[string[]]$commands)
    $exec='DEFER DEFER EXEC '+$filename+','+('DEFER '*$StopAt)+'Quit'
    $options=@('-unattended','-nop4','-nosplash','-NoAnalytics',"-YJTestSlot=$Slot",'-UseFixedTimeStep',"-FPS=$Rate",
        ('-AbsLog="{0}"' -f $log),('-ExecCmds="{0}"' -f $exec))
    if($Practice){$options+='-YJPractice'}
    if(!$Audio){$options+='-nosound'}
    if($Render){$options+=@('-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-dx12')}
    else{$options+=@('-nullrhi','-NoShaderCompile')}
    $shotFolder=Join-Path $folder 'YangJian\Saved\Screenshots\Windows'
    $before=if($Render -and (Test-Path $shotFolder)){@(Get-ChildItem -LiteralPath $shotFolder -Filter 'ScreenShot*.png').Count}else{0}
    Write-Host "Replay $log"
    try {
        $p=Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory $folder -PassThru -Wait -WindowStyle Hidden
    } finally {
        Move-Item -LiteralPath $file -Destination "$logs\$filename"
    }
    $lines=Get-Content -LiteralPath $log -Encoding UTF8
    if($p.ExitCode -or $lines -match ': Error:|Fatal error:|Ensure condition|Failed to load map|Failed to compile Material' -or
        !($lines -match 'Bringing World /Game/YangJian/Maps/L_Guanjiangkou')){throw "Check replay $log"}
    if($Render -and (!($lines -match 'systemresolution\.resx="1920"') -or !($lines -match 'systemresolution\.resy="1080"') -or
        ($Shots.Count -and @(Get-ChildItem -LiteralPath $shotFolder -Filter 'ScreenShot*.png').Count -lt ($before+$Shots.Count)))){throw "Check replay frames $log"}
    [pscustomobject]@{FirstShot=$before;Log=$log;Lines=$lines;Trace=($lines -match 'LogYangJian:') -join [Environment]::NewLine;Slot=$Slot}
}
