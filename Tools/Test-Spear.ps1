param(
    [Parameter(Mandatory)][string]$Game,
    [ValidateSet('Duel','Chain','Counter','Pin','Haste','Disarm','Distance','Shock','Beyond')][string]$Case='Chain',
    [ValidateSet(30,60,90)][int]$Rate=30,
    [switch]$Render,
    [switch]$Audio
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Replay.ps1"
$elite=$Case -ne 'Duel'
$mode=if($elite){'G'}else{'F'}
$ev=[ordered]@{15="Input.+key $mode";17="Input.-key $mode";21='Input.+key Q';23='Input.-key Q'}
$shots=29,39,48,53,58,60,62,65,69,72,75,77,79,83,92,114,127,138,148,150,152,155
$stop=170
$required='thrust','sweep','charge'
$pattern='Spear thrust.*Player hit hp=80.*Spear sweep.*Player hit hp=60.*Spear charge.*Player hit hp=25'
switch($Case){
    Duel{
        $shots=28,39,48,55,60,63,65,68,72
        $stop=89
        $pattern='Spear thrust.*Player hit hp=75'
        $required=@('thrust')
    }
    Counter{
        $ev.Add(57,'Input.+key Z')
        $ev.Add(67,'Input.-key Z')
        $shots=52,60,62,64,68,76,83
        $stop=87
        $pattern='Spear thrust.*Spear recoil.*Parried eye=0 guard=50'
        $required=@('thrust')
    }
    Pin{
        $ev.Add(34,'Input.+key C')
        $ev.Add(36,'Input.-key C')
        $shots=42,49,64,77
        $stop=82
        $pattern='Spear thrust.*Hound pinned.*Spear lowered reason=pin'
        $required=@()
    }
    Haste{
        $ev.Add(34,'Input.+key C')
        $ev.Add(36,'Input.-key C')
        $ev.Add(48,'Input.+key E')
        $ev.Add(50,'Input.-key E')
        $ev.Add(53,'Input.+key RightMouseButton')
        $ev.Add(55,'Input.-key RightMouseButton')
        $ev.Add(89,'Input.+key LeftMouseButton')
        $ev.Add(91,'Input.-key LeftMouseButton')
        $shots=72,98,144,156,168,181,194,206,213
        $stop=260
        $pattern='Elite phase II.*Guard restored.*Spear thrust.*Spear sweep.*Spear charge'
    }
    Disarm{
        $ev.Add(34,'Input.+key C')
        $ev.Add(36,'Input.-key C')
        $ev.Add(48,'Input.+key E')
        $ev.Add(50,'Input.-key E')
        $ev.Add(53,'Input.+key RightMouseButton')
        $ev.Add(55,'Input.-key RightMouseButton')
        $ev.Add(88,'Input.+key X')
        $ev.Add(90,'Input.-key X')
        $shots=66,77,92,108,117,128
        $stop=146
        $required=@()
        $pattern='Guard broken hp=130.*Spear lowered reason=break.*Execution damage=135.*Victory.*Guard down head'
    }
    { $_ -in 'Shock','Beyond' }{
        $ev.Add(121,'LogLoc')
        $ev.Add(126,'Input.+key S')
        $ev.Add($(if ($Case -eq 'Shock'){137}else{139}),'Input.-key S')
        $ev.Add(149,'LogLoc')
        $ev.Add(151,'GetAllLocation /Script/YangJian.DuelGuard')
        $shots=130,141,145,150,152,154,156,161
        $pattern=if($Case -eq 'Shock'){'Spear charge.*Spear zone reach=290 .*inside=1.*Player hit hp=25'}
        else{'Spear charge.*Spear zone reach=290 .*inside=0.*Enemy missed'}
    }
    Distance{
        $ev.Add(39,'Input.+key S')
        $ev.Add(40,'Input.+key LeftControl')
        $ev.Add(43,'Input.-key LeftControl')
        $ev.Add(54,'Input.-key S')
        $stop=79
        $shots=41,52,60,62,67,71
        $required=@('thrust')
        $pattern='Spear thrust.*Roll stamina=.*Enemy missed'
    }
}
$frames=[ordered]@{}
$k=[int]($Rate/30)
foreach($entry in $ev.GetEnumerator()){$frames.Add($entry.Key*$k,$entry.Value)}
$run=Invoke-YangJianReplay -Game $Game -Name "Spear-$Case" -Events $frames -StopAt ($stop*$k) -Rate $Rate -Shots ($shots|ForEach-Object{$_*$k}) -Practice -Audio:$Audio -Render:$Render
if($run.Trace -notmatch ('(?s)'+$pattern) -or $run.Trace -notmatch 'Spear stance ready'){
    Write-Host $run.Trace
    throw "Check $Case sequence $($run.Log)"
}
$records=[regex]::Matches($run.Trace,'Spear contact move=(\w+) grip=([0-9.]+) tilt=([0-9.-]+) sweep=([0-9.-]+) reach=([0-9.]+)')
foreach($move in $required){
    if(!($records|Where-Object{$_.Groups[1].Value -eq $move})){throw "Missing $move contact $($run.Log)"}
    if($Audio -and $run.Trace -notmatch "Spear sound $move"){throw "Missing $move audio $($run.Log)"}
}
foreach($data in $records){
    if([double]$data.Groups[2].Value -gt 10){throw "Spear grip drift $($data.Value)"}
    if([math]::Abs([double]$data.Groups[3].Value) -gt 18){throw "Spear tilted away from contact $($data.Value)"}
    if([math]::Abs([double]$data.Groups[4].Value) -gt 22){throw "Spear crossed too far before contact $($data.Value)"}
    if([double]$data.Groups[5].Value -lt 154){throw "Spear too short $($data.Value)"}
}
if($Case -in 'Distance','Counter','Pin','Disarm' -and $run.Trace -match 'Player hit'){throw "Unexpected damage $($run.Log)"}
if($Case -in 'Pin','Disarm' -and $records.Count){throw "Contact after interruption $($run.Log)"}
if($Case -in 'Shock','Beyond'){
    $zone=[regex]::Match($run.Trace,'Spear zone reach=290 distance=([0-9.]+) inside=(\d)')
    if(!$zone.Success){throw 'Missing impact boundary'}
    $d=[double]$zone.Groups[1].Value
    if($Case -eq 'Shock' -and ($d -lt 263 -or $d -gt 290)){throw "Expected extended reach contact $d"}
    if($Case -eq 'Beyond' -and ($d -le 290 -or $run.Trace -match 'Player hit hp=25')){throw "Expected no contact beyond $d"}
}
Write-Host "Spear $Case at $Rate passed"
