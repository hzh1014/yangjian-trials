param(
    [Parameter(Mandatory)][string]$Game,
    [ValidateSet('Route','Wrong','Retry','Return','Battle','Rescue','Reverse','Sealed','Focus','Bounds','Isolation','Duplicate')][string]$Case='Route',
    [switch]$Render,
    [switch]$Audio
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Replay.ps1"
$events=[ordered]@{}
function Add-FerryKey([int]$Frame,[string]$Key,[int]$Duration=2){
    $events.Add($Frame,"Input.+key $Key")
    $events.Add(($Frame+$Duration),"Input.-key $Key")
}
$shots=@(12,25,48,97)
$travel=$Case -in 'Route','Battle','Rescue','Isolation'
if($Case -eq 'Return'){
    foreach($t in 12,18,24,30){Add-FerryKey $t 'Down'}
    Add-FerryKey 36 Enter
    Add-FerryKey 52 Escape
    Add-FerryKey 62 Up
    Add-FerryKey 68 Enter
    Add-FerryKey 90 Enter
    $shots=35,45,59,81,104
    $stop=117
    $pattern='Trial start stage=5.*Trial page=2 paused=1.*Trial page=0 paused=1.*Trial start stage=1'
}
else{
    Add-FerryKey 14 T
    Add-FerryKey 28 C
    if($Case -eq 'Retry'){
        Add-FerryKey 39 E
        Add-FerryKey 47 R
        Add-FerryKey 73 C
        $stop=110
        $pattern='Trial start stage=5.*Ferry hound target=0.*Ferry sight.*Trial start stage=5 retries=1.*Ferry hound target=0'
    }
    elseif($Case -eq 'Sealed'){
        Add-FerryKey 34 W 338
        Add-FerryKey 390 X
        $stop=420
        $shots+=230,355,410
        $pattern='Ferry hound target=0.*Ferry gate sealed'
    }
    elseif($Case -eq 'Focus'){
        Add-FerryKey 38 Q
        $events.Add(51,'LogLoc')
        Add-FerryKey 56 W 125
        $events.Add(195,'LogLoc')
        Add-FerryKey 201 E
        Add-FerryKey 212 X
        $stop=235
        $shots+=177,211,228
        $pattern='Ferry hound target=0.*Ferry sight.*Ferry lit index=0 count=1'
    }
    elseif($Case -eq 'Bounds'){
        Add-FerryKey 35 S 60
        $events.Add(105,'LogLoc')
        Add-FerryKey 110 A 135
        $events.Add(258,'LogLoc')
        Add-FerryKey 266 D 241
        $events.Add(514,'LogLoc')
        Add-FerryKey 524 W 442
        $events.Add(987,'LogLoc')
        $shots+=105,258,514,987
        $stop=1004
        $pattern='Trial start stage=5'
    }
    elseif($Case -eq 'Reverse'){
        Add-FerryKey 36 W 232
        Add-FerryKey 278 D 60
        Add-FerryKey 348 E
        Add-FerryKey 358 X
        Add-FerryKey 370 C
        $shots+=260,343,355,366,395
        $stop=406
        $pattern='Ferry hound target=0.*Ferry sight.*Ferry lit index=1 count=1.*Ferry hound target=0'
    }
    else{
        Add-FerryKey 36 W 110
        Add-FerryKey 154 A 60
        $shots+=142,201,222
        if($Case -eq 'Duplicate'){
            Add-FerryKey 224 E
            Add-FerryKey 234 X
            Add-FerryKey 250 E
            Add-FerryKey 257 X
            Add-FerryKey 266 C
            $shots+=232,245,272
            $stop=282
            $pattern='Ferry lit index=0 count=1.*Ferry sight.*Ferry hound target=1'
        }
        elseif($Case -eq 'Wrong'){
            Add-FerryKey 222 X
            Add-FerryKey 233 E
            Add-FerryKey 462 X
            $shots+=230,245,469
            $stop=480
            $pattern='Ferry denied sight.*Ferry sight.*Ferry sight faded.*Ferry denied sight'
        }
        else{
            Add-FerryKey 224 E
            Add-FerryKey 234 X
            Add-FerryKey 250 C
            Add-FerryKey 264 D 120
            Add-FerryKey 394 W 124
            Add-FerryKey 535 E
            Add-FerryKey 545 X
            Add-FerryKey 563 C
            Add-FerryKey 577 A 60
            Add-FerryKey 649 W 104
            Add-FerryKey 775 X
            $shots+=232,244,286,401,513,540,556,630,694,750,798,837
            $stop=860
            $pattern='Ferry hound target=0.*Ferry sight.*Ferry lit index=0 count=1.*Ferry hound target=1.*Ferry lit index=1 count=2.*Ferry hound target=2.*Ferry crossing.*River boss rises.*Trial start stage=4.*Lantern ready'
            if($Case -eq 'Battle'){
                Add-FerryKey 790 Q
                Add-FerryKey 853 E
                Add-FerryKey 863 RightMouseButton
                Add-FerryKey 900 X
                Add-FerryKey 990 C
                Add-FerryKey 1008 RightMouseButton
                Add-FerryKey 1042 RightMouseButton
                Add-FerryKey 1140 Enter
                $shots+=875,945,1009,1125,1154
                $stop=1173
                $pattern+='.*River vein pierced.*Execution damage=135.*River trial cleared.*Ferry story complete.*Trial page=0'
            }
            if($Case -eq 'Isolation'){
                Add-FerryKey 824 Escape
                Add-FerryKey 833 Up
                Add-FerryKey 844 Enter
                Add-FerryKey 868 B
                $shots+=857,934
                $stop=1220
                $pattern+='.*Trial page=0 paused=1.*River boss rises.*Trial start stage=4.*Defeat'
            }
            if($Case -eq 'Rescue'){
                Add-FerryKey 790 Q
                Add-FerryKey 1247 Enter
                $shots+=1040,1102,1175,1231,1275
                $stop=1290
                $pattern+='.*Lantern revived hp=50.*Defeat.*Trial page=6 paused=1.*Trial start stage=4 retries=1.*Lantern ready'
            }
        }
    }
}
$run=Invoke-YangJianReplay -Game $Game -Name "Ferry-$Case" -Events $events -StopAt $stop -Render:$Render -Shots $shots -Audio:$Audio
if($run.Trace -match 'Saved checkpoint=|Trial save failed' -or $run.Trace -notmatch ('(?s)'+$pattern)){
    Write-Host $run.Trace
    throw "Ferry $Case failed. Check $($run.Log)"
}
if($Case -in 'Wrong','Retry','Return','Sealed','Bounds' -and $run.Trace -match 'Ferry lit|Ferry crossing|Lantern ready'){throw 'Unexpected story progress'}
if($travel -and [regex]::Matches($run.Trace,'Ferry lit index=').Count -ne 2){throw 'Duplicate lamps'}
if($Case -eq 'Rescue' -and [regex]::Matches($run.Trace,'Lantern revived').Count -ne 1){throw 'Expected just one rescue before defeat'}
if($Case -eq 'Isolation' -and ($run.Trace -match 'Lantern revived' -or [regex]::Matches($run.Trace,'Lantern ready').Count -ne 1)){throw 'Lantern leaked to direct challenge'}
if($Case -eq 'Duplicate' -and [regex]::Matches($run.Trace,'Ferry lit index=').Count -ne 1){throw 'Same lamp counted twice'}
if($Case -in 'Focus','Bounds'){
    $poses=@(foreach($line in $run.Lines){
        if($line -match 'BugItGo ([-.\d]+) ([-.\d]+) ([-.\d]+) ([-.\d]+) ([-.\d]+) '){
            [pscustomobject]@{X=[double]$Matches[1];Y=[double]$Matches[2];Z=[double]$Matches[3];Yaw=[double]$Matches[5]}
        }
    })
    if($Case -eq 'Focus' -and ($poses.Count -ne 2 -or [math]::Abs($poses[0].Yaw+28.61) -gt 1)){throw "Wrong lamp focus $($run.Log)"}
    if($Case -eq 'Bounds'){
        if($poses.Count -ne 4 -or $poses[0].X -gt -2870 -or $poses[1].Y -gt -1330 -or $poses[2].Y -lt 1330 -or $poses[3].X -lt 2870){throw "Bounds not reached $($run.Log)"}
        foreach($p in $poses){
            if([math]::Abs($p.X) -gt 2965 -or [math]::Abs($p.Y) -gt 1416 -or [math]::Abs($p.Z-4892) -gt 6){throw "Fell off the dock $p"}
        }
    }
}
if($Audio -and $travel){
    if($run.Trace -notmatch '(?s)River sound oar.*River sound sight.*River sound kindle.*River sound sight.*River sound kindle.*River sound rise'){
        throw "Missing ferry sounds, see $($run.Log)"
    }
    if($Case -eq 'Rescue' -and $run.Trace -notmatch 'River sound return'){ throw "Missing return sound $($run.Log)" }
}
Write-Host "Ferry $Case passed"
