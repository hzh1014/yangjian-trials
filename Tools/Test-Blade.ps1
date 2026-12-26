param(
    [Parameter(Mandatory)][string]$Game,
    [ValidateSet('Thrust','Soft','Plunge','AirMiss','Break','Reset','Pause','Low','Eye','Cancel','JumpRetry','Tap','Interrupt')][string]$Case='Thrust',
    [ValidateSet(30,60,90)][int]$Rate=30,
    [switch]$Render
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot\Replay.ps1"
$keys=[ordered]@{16='Input.+key RightMouseButton';55='Input.-key RightMouseButton'}
$shots=23,32,41,47,52,57
$stop=74
$practice=$true
$forbid='Plunge|Heavy miss'
switch ($Case) {
    Thrust {
        $pattern='Heavy stamina=70.*Thrust stamina=58.*Impact damage=84 hp=36.*Heavy stop'
    }
    Soft {
        $keys=[ordered]@{16='Input.+key RightMouseButton';31='Input.-key RightMouseButton'}
        $pattern='Heavy stamina=70.*Charge released.*Impact damage=60 hp=60'
        $forbid='Thrust|Plunge'
    }
    Tap {
        $keys=[ordered]@{16='Input.+key RightMouseButton';18='Input.-key RightMouseButton'}
        $pattern='Heavy stamina=70.*Impact damage=60 hp=60'
        $forbid='Thrust|Charge|Plunge'
    }
    Plunge {
        $keys=[ordered]@{
            13='LogLoc';16='Input.+key SpaceBar';19='Input.-key SpaceBar';27='LogLoc'
            28='Input.+key RightMouseButton';30='Input.-key RightMouseButton';45='LogLoc'
        }
        $shots=27,32,35,38,42,49
        $pattern='Plunge stamina=74.*Plunge landed.*Impact damage=48 hp=72.*Heavy stop'
        $forbid='Thrust|Plunge miss|Heavy stamina'
    }
    AirMiss {
        $keys=[ordered]@{
            12='Input.+key S';29='Input.-key S';31='Input.+key SpaceBar';34='Input.-key SpaceBar'
            43='Input.+key RightMouseButton';45='Input.-key RightMouseButton'
        }
        $pattern='Plunge stamina=74.*Plunge landed.*Plunge miss'
        $forbid='Impact damage|Thrust|Heavy stamina'
    }
    Break {
        $keys=[ordered]@{
            12='Input.+key G';14='Input.-key G';20='Input.+key Q';22='Input.-key Q'
            23='Input.+key C';25='Input.-key C'
            29='Input.+key RightMouseButton';73='Input.-key RightMouseButton'
        }
        $stop=122
        $shots=36,45,55,60,63,69
        $pattern='Lock on.*Heavy stamina=.*Hound pinned hp=220.*Thrust stamina=58.*Guard broken hp=136'
    }
    Reset {
        $keys.Add(31,'YJ.Key Down F');$keys.Add(33,'YJ.Key Up F')
        $pattern='Heavy stamina=70.*Replay key Down F.*Replay key Up F.*Duel started'
        $forbid='LogYangJian: Thrust|Impact damage|Heavy stop|Heavy miss|Guard hit|Enemy stagger|Plunge|Duel started(?s:.*)Heavy stamina'
    }
    Pause {
        $practice=$false
        $keys=[ordered]@{
            10='Input.+key Enter';12='Input.-key Enter'
            22='Input.+key RightMouseButton';35='Input.+key Escape';37='Input.-key Escape'
            51='Input.-key RightMouseButton';63='Input.+key Escape';65='Input.-key Escape'
        }
        $stop=105
        $shots=33,50,70,85
        $pattern='Heavy stamina=.*Trial page=2 paused=1.*Trial page=1 paused=0.*Impact damage=60 hp=60'
        $forbid='Thrust|Plunge'
    }
    Low {
        $keys=[ordered]@{
            14='Input.+key RightMouseButton';16='Input.-key RightMouseButton'
            45='Input.+key RightMouseButton';47='Input.-key RightMouseButton'
            76='Input.+key RightMouseButton';121='Input.-key RightMouseButton'
        }
        $shots=83,95,112
        $stop=131
        $pattern='Heavy stamina=70.*Heavy stamina=40.*Heavy stamina=10.*Heavy miss'
        $forbid='Thrust|Plunge|Charge ready'
    }
    Eye {
        $keys=[ordered]@{
            12='Input.+key G';14='Input.-key G';17='Input.+key Q';19='Input.-key Q'
            36='Input.+key E';38='Input.-key E';40='Input.+key RightMouseButton';82='Input.-key RightMouseButton'
        }
        $shots=41,52,60,67,73,79
        $stop=105
        $pattern='Lock on.*Thrust stamina=58.*Insight damage=126.*Guard broken hp=114'
        $forbid='Player hit|Plunge|Heavy miss'
    }
    Interrupt {
        $keys=[ordered]@{
            12='Input.+key G';14='Input.-key G';20='Input.+key Q';22='Input.-key Q'
            45='Input.+key RightMouseButton';90='Input.-key RightMouseButton'
        }
        $shots=51,58,64,68
        $stop=100
        $pattern='Lock on.*Heavy stamina=70.*Charge interrupted.*Player hit hp=80'
        $forbid='Thrust stamina|Heavy stop|Guard hit|Guard broken|Plunge'
    }
    Cancel {
        $keys.Add(14,'LogLoc');$keys.Add(65,'LogLoc')
        $keys.Add(31,'Input.+key S');$keys.Add(32,'Input.+key LeftControl')
        $keys.Add(35,'Input.-key LeftControl');$keys.Add(36,'Input.-key S')
        $pattern='Heavy stamina=70.*Roll stamina=48.*Charge cancelled into roll'
        $forbid='Thrust|Impact damage|Heavy stop|Heavy miss|Plunge'
    }
    JumpRetry {
        $keys=[ordered]@{
            12='Input.+key F';14='Input.-key F';18='Input.+key SpaceBar';21='Input.-key SpaceBar'
            30='Input.+key RightMouseButton';32='Input.-key RightMouseButton';33='Input.+key R';35='Input.-key R'
            50='Input.+key LeftMouseButton';52='Input.-key LeftMouseButton'
        }
        $pattern='Plunge stamina=74.*Retry hp=100.*Light1 stamina=90'
        $forbid='Plunge landed|Plunge miss|LogYangJian: Thrust'
    }
}
$k=[int]($Rate/30)
$events=[ordered]@{}
foreach($step in $keys.GetEnumerator()){$events.Add(($step.Key*$k),$step.Value)}
$run=Invoke-YangJianReplay -Game $Game -Name "Blade-$Case" -Events $events -StopAt ($stop*$k) -Practice:$practice -Render:$Render -Shots ($shots|ForEach-Object{$_*$k}) -Rate $Rate
if($run.Trace -notmatch ('(?s)'+$pattern) -or $run.Trace -match $forbid){
    Write-Host $run.Trace
    throw "Blade $Case failed. Check $($run.Log)"
}
if($Case -in 'Thrust','Tap','Soft','Plunge' -and ([regex]::Matches($run.Trace,'Impact damage=').Count -ne 1)){
    throw 'Expected one hit only'
}
if($Case -eq 'Cancel'){
    $x=@(foreach($line in $run.Lines){if($line -match 'BugItGo ([-.\d]+) '){[double]$Matches[1]}})
    if($x.Count -ne 2 -or [math]::Abs($x[1]-$x[0]+250) -gt 2){throw "Charge did not roll back $x"}
}
if($Case -eq 'Plunge'){
    $height=@(foreach($line in $run.Lines){if($line -match 'BugItGo [-.\d]+ [-.\d]+ ([-.\d]+) '){[double]$Matches[1]}})
    if($height.Count -ne 3 -or $height[1]-$height[0] -lt 65 -or [math]::Abs($height[2]-$height[0]) -gt 4){throw "Invalid jump path $height"}
}
Write-Host "Blade $Case at $Rate fps passed"
