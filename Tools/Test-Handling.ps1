param([Parameter(Mandatory)][string]$Game, [switch]$Render)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Replay.ps1"

function Get-SamplePosition($result){
    foreach($line in $result.Lines){
        if($line -match 'BugItGo ([-.\d]+) ([-.\d]+) ([-.\d]+) '){
            [pscustomobject]@{X=[double]$Matches[1];Y=[double]$Matches[2];Z=[double]$Matches[3]}
        }
    }
}
$sprint=[ordered]@{
  12='Input.+key Enter';14='Input.-key Enter';20='Input.+key S';21='Input.+key LeftShift'
  34='LogLoc';41='LogLoc';43='Input.+key Escape';45='Input.-key Escape'
  50='Input.-key LeftShift';52='Input.-key S';56='LogLoc';60='Input.+key Escape';62='Input.-key Escape'
  75='Input.+key S';88='LogLoc';95='LogLoc';100='Input.-key S'
}

$run=Invoke-YangJianReplay -Game $Game -Name 'Sprint' -Events $sprint -StopAt 115 -Shots 38,55,92 -Render:$Render
$p=@(Get-SamplePosition $run)
if($run.Trace -notmatch '(?s)Trial start stage=1.*Trial page=2 paused=1.*Trial page=1 paused=0' -or $p.Count -ne 5){
    throw "Missing pause or movement sample $($run.Log)"
}
$speed=$p[0].X-$p[1].X
$walk=$p[3].X-$p[4].X
Write-Host ('Seven frames sprint {0:F1} cm, after resuming {1:F1} cm' -f $speed,$walk)
if([math]::Abs($speed-151.667) -gt 2 -or [math]::Abs($walk-105) -gt 2){throw 'Sprint persisted on resume'}
$directions=[ordered]@{
 12='LogLoc';20=@('Input.+key S','Input.+key LeftControl');23=@('Input.-key LeftControl','Input.-key S')
 30='LogLoc';45='LogLoc';59=@('Input.+key A','Input.+key LeftControl');62=@('Input.-key LeftControl','Input.-key A');84='LogLoc'
 96=@('Input.+key D','Input.+key LeftControl');98=@('Input.-key LeftControl','Input.-key D');121='LogLoc'
}

$run=Invoke-YangJianReplay -Game $Game -Name 'Direction' -Events $directions -StopAt 135 -Practice -Shots 26,29,33,64,70,103 -Render:$Render
$p=@(Get-SamplePosition $run)
if($p.Count -ne 5 -or [regex]::Matches($run.Trace,'Roll stamina=').Count -ne 3){throw 'Missing dodge samples'}
foreach($row in @(@(2,-250,0),@(3,-250,-250),@(4,-250,0))){
    $pose=$p[$row[0]]
    if([math]::Abs($pose.X-$row[1]) -gt 2 -or [math]::Abs($pose.Y-$row[2]) -gt 2 -or [math]::Abs($pose.Z-$p[0].Z) -gt 2){
        throw "Unexpected roll endpoint $pose"
    }
}
Write-Host 'Paused sprint release and simultaneous direction rolls passed'
