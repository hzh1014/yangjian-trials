param(
    [string]$Game,
    [string]$Editor = 'D:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe',
    [switch]$Render,
    [switch]$Audio,
    [ValidateSet('Combo','Roll','Miss','Stamina','Collision','Reset','Duel','Retry','Evade','Eye','Expire','Early','Hound','Pin','Follow','Recall','Feedback','Perfect','SafeRoll','Elite','Break','Finish','Footwork','Cancel','Commit','Reserve','Block','Parry','Riposte','EyeParry','Release')][string]$Case = 'Combo'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$logs = Join-Path $root 'Saved\Validation'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$exe = if ($Game) { (Resolve-Path -LiteralPath $Game).Path } else { $Editor }
$mode = if ($Game) { 'Win64' } else { 'Editor' }
$log = Join-Path $logs ("Combat-{0}-{1}-{2:yyyyMMdd-HHmmss}.log" -f $mode,$Case,(Get-Date))
$events = [ordered]@{
    20='Input.+key LeftMouseButton'; 22='Input.-key LeftMouseButton'
    30='Input.+key LeftMouseButton'; 32='Input.-key LeftMouseButton'
    44='Input.+key LeftMouseButton'; 46='Input.-key LeftMouseButton'
}
switch ($Case) {
    { $_ -in 'Block','Parry','Riposte','EyeParry','Release' } {
        $key = if ($Case -eq 'Riposte') { 'F' } else { 'G' }
        $events = [ordered]@{
            15="Input.+key $key";17="Input.-key $key";21='Input.+key Q';23='Input.-key Q'
            26='Input.+key X';28='Input.-key X'
        }
        $press = switch ($Case) { Block {32} Release {32} EyeParry {71} default {57} }
        $end = switch ($Case) { Block {159} Release {48} EyeParry {86} default {67} }
        $events.Add($press,'Input.+key Z')
        $events.Add($end,'Input.-key Z')
        if ($Case -eq 'EyeParry') {
            $events.Add(48,'Input.+key E');$events.Add(50,'Input.-key E')
            $events.Add(92,'Input.+key X');$events.Add(94,'Input.-key X')
        }
        if ($Case -eq 'Riposte') {
            $events.Add(72,'Input.+key X');$events.Add(74,'Input.-key X')
        }
        $events.Add($(if ($Case -eq 'Block') {165} elseif ($Case -eq 'EyeParry') {128} elseif ($Case -eq 'Riposte') {112} else {85}),'Quit')
        $shots = switch ($Case) {
            Block { 53,65,82,154 } EyeParry { 76,82,101,111,121 } Riposte { 63,70,83,91,107 } default { 63,72 }
        }
    }
    Reserve {
        $events = [ordered]@{
            20='Input.+key RightMouseButton';22='Input.-key RightMouseButton'
            51='Input.+key RightMouseButton';53='Input.-key RightMouseButton'
            82='Input.+key LeftMouseButton';84='Input.-key LeftMouseButton'
            92='Input.+key LeftMouseButton';94='Input.-key LeftMouseButton'
            101='Input.+key LeftMouseButton';103='Input.-key LeftMouseButton'
            106='Input.+key LeftControl';108='Input.-key LeftControl';138='Quit'
        }
        $shots = 108,114
    }
    Cancel {
        $events = [ordered]@{
            20='Input.+key LeftMouseButton';22='Input.-key LeftMouseButton'
            25='Input.+key LeftMouseButton';26='Input.-key LeftMouseButton'
            29='Input.+key S';30='Input.+key LeftControl';32='Input.-key LeftControl';33='Input.-key S'
            54='LogLoc';60='Input.+key LeftMouseButton';62='Input.-key LeftMouseButton';84='Quit'
        }
        $shots = 26,31,35,40,47,50,53
    }
    Commit {
        $events = [ordered]@{
            20='Input.+key RightMouseButton';22='Input.-key RightMouseButton'
            25='Input.+key LeftControl';27='Input.-key LeftControl'
            43='Input.+key LeftControl';45='Input.-key LeftControl';72='Quit'
        }
        $shots = 31,40,46,61
    }
    Footwork {
        foreach ($frame in 15,33,49,76,117) { $events.Add($frame,'LogLoc') }
        $events.Add(92,'Input.+key RightMouseButton')
        $events.Add(94,'Input.-key RightMouseButton')
        $events.Add(131,'Quit')
        $shots = 15,25,30,42,55,61,104,111,119
    }
    Elite {
        $events = [ordered]@{
            15='Input.+key G';17='Input.-key G';21='Input.+key Q';23='Input.-key Q'
            251='Input.+key R';253='Input.-key R';265='Input.+key F';267='Input.-key F';277='Quit'
        }
        $shots = 48,72,127,241
    }
    Break {
        $events = [ordered]@{
            15='Input.+key G';17='Input.-key G';21='Input.+key Q';23='Input.-key Q'
            34='Input.+key RightMouseButton';36='Input.-key RightMouseButton'
            68='Input.+key RightMouseButton';70='Input.-key RightMouseButton';249='Quit'
        }
        $shots = 55,95,168,207
    }
    Finish {
        $events = [ordered]@{
            15='Input.+key G';17='Input.-key G';21='Input.+key Q';23='Input.-key Q'
            34='Input.+key C';36='Input.-key C';48='Input.+key E';50='Input.-key E'
            53='Input.+key RightMouseButton';55='Input.-key RightMouseButton'
            89='Input.+key RightMouseButton';91='Input.-key RightMouseButton'
            125='Input.+key RightMouseButton';127='Input.-key RightMouseButton'
            161='Input.+key LeftMouseButton';163='Input.-key LeftMouseButton'
            183='GetAllLocation /Script/Engine.PlayerCameraManager'
            199='GetAllLocation /Script/Engine.PlayerCameraManager';205='Quit'
        }
        $shots = 62,183
    }
    Feedback {
        $events = [ordered]@{
            15='Input.+key F';17='Input.-key F'
            21='Input.+key Q';23='Input.-key Q'
            34='Input.+key RightMouseButton';36='Input.-key RightMouseButton'
            50='GetAllLocation /Script/YangJian.DuelGuard'
            64='GetAllLocation /Script/YangJian.DuelGuard'
            67='Input.+key LeftMouseButton';69='Input.-key LeftMouseButton'
            97='Quit'
        }
        $shots = 49,54,58,76
    }
    { $_ -in 'Perfect','SafeRoll' } {
        $when = if ($Case -eq 'Perfect') { 55 } else { 49 }
        $events = [ordered]@{
            15='Input.+key F';17='Input.-key F'
            21='Input.+key Q';23='Input.-key Q'
        }
        $events.Add($when,'Input.+key LeftControl')
        $events.Add(($when+2),'Input.-key LeftControl')
        $events.Add(87,'Quit')
        $shots = 66
    }
    Hound {
        $events = [ordered]@{
            15='Input.+key F';17='Input.-key F'
            21='Input.+key Q';23='Input.-key Q'
            36='Input.+key C';38='Input.-key C'
            56='Input.+key E';58='Input.-key E'
            61='Input.+key RightMouseButton';63='Input.-key RightMouseButton'
            105='Quit'
        }
        $shots = 34,47,61,82
    }
    Pin {
        $events = [ordered]@{
            15='Input.+key F';17='Input.-key F'
            36='Input.+key C';38='Input.-key C'
            70='Input.+key C';72='Input.-key C'
            195='Input.+key C';197='Input.-key C'
            225='Quit'
        }
        $shots = 60
    }
    Follow {
        $events = [ordered]@{
            12='GetAllLocation /Script/YangJian.SkyHound'
            15='Input.+key W';50='Input.-key W'
            89='GetAllLocation /Script/YangJian.SkyHound';94='Quit'
        }
        $shots = 45
    }
    Recall {
        $events = [ordered]@{
            15='Input.+key F';17='Input.-key F'
            36='Input.+key C';38='Input.-key C'
            41='Input.+key R';43='Input.-key R'
            67='Input.+key C';69='Input.-key C'
            90='Input.+key F';92='Input.-key F'
            110='Quit'
        }
        $shots = 99
    }
    Eye {
        $events = [ordered]@{
            15='Input.+key F'; 17='Input.-key F'
            21='Input.+key Q'; 23='Input.-key Q'
            39='Input.+key E'; 41='Input.-key E'
            49='Input.+key RightMouseButton'; 51='Input.-key RightMouseButton'
            100='Quit'
        }
        $shots = 47,62,71
    }
    Expire {
        $events = [ordered]@{
            15='Input.+key F'; 17='Input.-key F'
            39='Input.+key E'; 41='Input.-key E'
            45='Input.+key E'; 47='Input.-key E'
            108='Input.+key E'; 110='Input.-key E'
            171='Input.+key E'; 173='Input.-key E'
            186='Input.+key R'; 188='Input.-key R'
            198='Input.+key E'; 200='Input.-key E'
            221='Quit'
        }
        $shots = 115
    }
    Early {
        $events = [ordered]@{
            15='Input.+key F'; 17='Input.-key F'
            37='Input.+key E'; 39='Input.-key E'
            41='Input.+key LeftMouseButton'; 43='Input.-key LeftMouseButton'
            78='Quit'
        }
        $shots = 49
    }
    Duel {
        $events = [ordered]@{
            15='Input.+key F'; 17='Input.-key F'
            21='Input.+key Q'; 23='Input.-key Q'
            33='LogLoc'
            34='Input.+key RightMouseButton'; 36='Input.-key RightMouseButton'
            66='Input.+key RightMouseButton'; 68='Input.-key RightMouseButton'
            124='Quit'
        }
        $shots = 45,52,100
    }
    Retry {
        $events = [ordered]@{
            15='Input.+key F'; 17='Input.-key F'
            330='Input.+key R'; 332='Input.-key R'; 352='Quit'
        }
        $shots = 315
    }
    Evade {
        $events = [ordered]@{
            15='Input.+key F'; 17='Input.-key F'
            52='Input.+key LeftControl'; 54='Input.-key LeftControl'
            79='Input.+key F'; 81='Input.-key F'; 90='Quit'
        }
        $shots = 57
    }
    Collision {
        # W + D aims straight through the edge of the post collider.
        $events = [ordered]@{
            10='GetAll CapsuleComponent CapsuleRadius'
            13='Input.+key W'; 14='Input.+key D'
            19='Input.+key LeftControl'; 21='Input.-key LeftControl'
            22='Input.-key W'; 23='Input.-key D'
            49='LogLoc'; 54='Quit'
        }
        $shots = 29
    }
    Reset {
        # The air input lands one plunge, never a ground heavy. Each later isolated click restarts the chain.
        $events = [ordered]@{
            12='Input.+key SpaceBar'; 16='Input.-key SpaceBar'
            20='Input.+key RightMouseButton'; 22='Input.-key RightMouseButton'
            58='Input.+key LeftMouseButton'; 60='Input.-key LeftMouseButton'
            96='Input.+key LeftMouseButton'; 98='Input.-key LeftMouseButton'
            115='Quit'
        }
        $shots = 103
    }
    Stamina {
        $events = [ordered]@{
            20='Input.+key RightMouseButton'; 22='Input.-key RightMouseButton'
            51='Input.+key RightMouseButton'; 53='Input.-key RightMouseButton'
            82='Input.+key RightMouseButton'; 84='Input.-key RightMouseButton'
            113='Input.+key RightMouseButton'; 115='Input.-key RightMouseButton'
            218='Quit'
        }
        $shots = 116
    }
    Combo {
        $events.Add(92,'Input.+key RightMouseButton')
        $events.Add(94,'Input.-key RightMouseButton')
        $events.Add(205,'Quit')
        $shots = 16,59,72,110
    }
    Roll {
        $events.Add(74,'LogLoc')
        $events.Add(76,'Input.+key LeftControl')
        $events.Add(78,'Input.-key LeftControl')
        $events.Add(104,'LogLoc')
        $events.Add(110,'Quit')
        $shots = 84
    }
    Miss {
        $events = [ordered]@{
            12='Input.+key S'; 39='Input.-key S'
            50='Input.+key RightMouseButton'; 52='Input.-key RightMouseButton'
            86='Quit'
        }
        $shots = 68
    }
}
$commands = foreach ($item in $events.GetEnumerator()) { ('DEFER ' * $item.Key) + $item.Value }
if ($Render) { foreach ($frame in $shots) { $commands += ('DEFER ' * $frame) + 'Shot' } }
$options = @()
if (!$Game) { $options += @(('"{0}\YangJian.uproject"' -f $root), '-game') }
$options += @('-unattended','-YJPractice','-nop4','-nosound','-nosplash','-NoAnalytics','-UseFixedTimeStep','-FPS=30',
    ('-AbsLog="{0}"' -f $log), ('-ExecCmds="{0}"' -f ($commands -join ',')))
if ($Render) { $options += @('-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-dx12') }
else { $options += @('-nullrhi','-NoShaderCompile') }
if ($Audio) { $options = $options -ne '-nosound' }
Write-Host $log
$process = Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path -Parent $exe) -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -ne 0) { throw "Exit $($process.ExitCode)" }
$lines = Get-Content -LiteralPath $log -Encoding UTF8
if ($lines -match 'Fatal error:|: Error:|Ensure condition failed:|Failed to load map') { throw 'UE runtime error' }
if (!($lines -match 'Bringing World /Game/YangJian/Maps/L_Guanjiangkou')) { throw 'Unexpected map' }
if (!($lines -match 'LogYangJian: Regalia fitted: 13 armor mounts') -or
    $lines -match 'Missing armor socket|Failed to compile Material|Failed to find.*M_(Regalia|Undercoat)|Material with missing usage flag') {
    throw "Invalid armor setup. Check $log"
}
if ($Render) {
    $width = $lines -match 'systemresolution\.resx=' | Select-Object -Last 1
    $height = $lines -match 'systemresolution\.resy=' | Select-Object -Last 1
    if ($width -notmatch 'resx="1920"' -or $height -notmatch 'resy="1080"' -or
        !($lines -match 'LogD3D12RHI:.*(Creating D3D12|Chosen D3D12|Chosen Adapter|Creating Direct3D|Using Adapter|D3D12 device)')) {
        throw 'Expected DX12 1920x1080'
    }
}
$trace = ($lines -match 'LogYangJian:') -join [Environment]::NewLine
Write-Host $trace
if ($trace -notmatch 'Training ready') { throw 'No training dummy' }
if ($Case -in 'Block','Parry','Riposte','EyeParry','Release') {
    $expect = switch ($Case) {
        Block {'Blocked stamina=70.*Blocked stamina=40.*Guard exhausted.*Player hit hp=65'}
        Parry {'Parried eye=0 guard=50'}
        Riposte {'Guard broken hp=120.*Parried eye=0 guard=0.*Execution damage=135.*Victory'}
        EyeParry {'Eye opened.*Eye closed.*Guard broken hp=240.*Parried eye=1 guard=0.*Execution damage=135.*Execution recovered hp=105 guard=100'}
        Release {'Player hit hp=80'}
    }
    if ($trace -notmatch ('(?s)'+$expect)) { throw "Unexpected $Case sequence" }
    if ($Case -in 'Parry','Riposte','EyeParry' -and $trace -match 'Player hit|Spear sweep') { throw 'Parry failed to interrupt' }
    if ($Case -in 'Riposte','EyeParry' -and [regex]::Matches($trace,'Execution damage=').Count -ne 1) { throw 'Execution count' }
    if ($Case -eq 'Release' -and $trace -match 'Blocked|Parried|Execution') { throw 'Defense persisted after release' }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -eq 'Reserve') {
    if ($trace -match 'Roll stamina=' -or $trace -notmatch '(?s)Light2 stamina=18.*Light3 stamina=2\b') {
        throw 'An unaffordable roll must preserve the queued finisher'
    }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -in 'Cancel','Commit') {
    if ([regex]::Matches($trace,'Roll stamina=').Count -ne 1) { throw 'Expected exactly one recovery roll' }
    if ($Case -eq 'Cancel') {
        $loc = $lines -match 'LogCheatManager: (?:Log: )?BugItGo ' | Select-Object -Last 1
        if ($trace -notmatch '(?s)Impact damage=14 hp=106.*Roll stamina=68.*Light1 stamina=' -or
            $trace -match 'Light2 stamina=' -or !$loc -or $loc -notmatch 'BugItGo ([-.\d]+) ' -or
            [double]$Matches[1] -gt -210) { throw 'Backward cancel or combo reset failed' }
    } elseif ($trace -notmatch '(?s)Impact damage=60 hp=60.*Roll stamina=48') { throw 'Heavy commitment failed' }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -eq 'Footwork') {
    $ranges = @(foreach ($line in $lines) {
        if ($line -match 'LogCheatManager: (?:Log: )?BugItGo ([-.\d]+) ([-.\d]+) ') {
            [math]::Sqrt([math]::Pow(166-[double]$Matches[1],2)+[math]::Pow(116-[double]$Matches[2],2))
        }
    })
    Write-Host "Range to post (cm): $ranges"
    if ($ranges.Count -ne 5 -or $ranges[4] -lt 134 -or $ranges[4] -gt 140) { throw 'Attack spacing failed' }
    for ($i=1;$i -le 4;$i++) {
        if ($ranges[$i-1]-$ranges[$i] -lt 8) { throw "No step at strike $i" }
    }
    if ($trace -notmatch 'Impact damage=60 hp=0' -or $trace -match ' miss') { throw 'Footwork broke damage timing' }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -in 'Elite','Break','Finish') {
    if ($trace -notmatch 'Elite ready hp=240 guard=100' -or $trace -notmatch 'Lock on') { throw 'Elite entry failed' }
    $sequence = switch ($Case) {
        Elite { 'Spear thrust.*Player hit hp=80.*Spear sweep.*Player hit hp=60.*Spear charge.*Player hit hp=25.*Defeat.*Elite ready hp=240 guard=100.*Retry hp=100.*Practice restored' }
        Break { 'Guard hit hp=180 guard=50.*Player hit hp=80.*Elite phase II.*Guard broken hp=120.*Guard restored.*Spear thrust.*Spear sweep.*Spear charge' }
        Finish { 'Hound pinned hp=220.*Insight damage=90.*Guard broken hp=130.*Elite phase II.*Victory' }
    }
    if ($trace -notmatch ("(?s)"+$sequence)) { throw "Unexpected $Case sequence" }
    if ($Case -eq 'Finish' -and $Render) {
        if ($trace -notmatch 'Guard down head=([-.\d]+)' -or
            ([double]$Matches[1] -lt 0 -or [double]$Matches[1] -gt 65)) { throw "Invalid landing height. Check $log" }
        # This fixed duel runs along X. Keep the side view through the fall, then release.
        $camera = @($lines -match 'PlayerCameraManager_\d+ \(')
        if ($camera.Count -ne 2 -or $camera[0] -notmatch 'PlayerCameraManager_\d+ \(([-.\d]+), ([-.\d]+),' -or
            [math]::Abs([double]$Matches[2]) -lt 240) { throw "Lost side view during fall. Check $log" }
        $sample = $lines -match 'PlayerCameraManager_\d+ \(' | Select-Object -Last 1
        if (!$sample -or $sample -notmatch 'PlayerCameraManager_\d+ \(([-.\d]+), ([-.\d]+),' -or
            [math]::Abs([double]$Matches[2]) -gt 180 -or
            [math]::Pow([double]$Matches[1],2)+[math]::Pow([double]$Matches[2],2) -lt 300*300) {
            throw "Victory camera obstructed. Check $log"
        }
    }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -eq 'Feedback') {
    $samples = @(foreach ($line in $lines) { if ($line -match 'DuelGuard_\d+ \(([-.\d]+),') { [double]$Matches[1] } })
    if ($samples.Count -ne 2 -or ($samples[1]-$samples[0]) -lt 45 -or ($samples[1]-$samples[0]) -gt 75) { throw "Knockback failed $samples" }
    if ($trace -notmatch 'Enemy stagger hp=46' -or $trace -notmatch 'Heavy stop' -or $trace -notmatch 'Light stop' -or
        [regex]::Matches($trace,'Contact resumed').Count -ne 2 -or $trace -match 'Player hit') { throw 'Contact timing failed' }
    if ($Audio -and ($trace -notmatch 'Impact audio started: heavy' -or $trace -notmatch 'Impact audio started: light')) { throw 'Missing impact audio' }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -in 'Perfect','SafeRoll') {
    if ($trace -notmatch 'Counter evaded' -or $trace -match 'Player hit' -or
        [regex]::Matches($trace,'Perfect dodge stamina=93').Count -ne [int]($Case -eq 'Perfect')) { throw 'Dodge window failed' }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -in 'Hound','Pin','Follow','Recall') {
    if ($trace -notmatch 'Hound ready') { throw 'No companion' }
    $pins = [regex]::Matches($trace,'Hound pinned').Count
    if ($Case -eq 'Follow') {
        $samples = @(foreach ($line in $lines) { if ($line -match 'SkyHound_\d+ \(([-.\d]+),') { [double]$Matches[1] } })
        if ($samples.Count -ne 2 -or $samples[1]-$samples[0] -lt 380) { throw "Follow failed $samples" }
    } elseif ($Case -eq 'Hound') {
        if ($pins -ne 1 -or $trace -notmatch 'Hound pinned hp=100' -or $trace -notmatch 'Insight damage=90' -or
            $trace -notmatch 'Enemy stagger hp=10' -or $trace -match 'Player hit') { throw 'Linked counter failed' }
    } elseif ($Case -eq 'Pin') {
        if ($pins -ne 2 -or $trace -notmatch 'Hound cooldown' -or $trace -notmatch 'Hound pinned hp=80' -or
            $trace -notmatch 'Hound released' -or $trace -notmatch 'Player hit') { throw 'Cooldown or release failed' }
    } elseif ($pins -ne 1 -or $trace -notmatch 'Retry hp=100' -or $trace -notmatch 'Practice restored' -or
        [regex]::Matches($trace,'Hound launched').Count -ne 2) { throw 'Recall failed' }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -in 'Eye','Expire','Early') {
    if ($trace -notmatch 'Eye opened spirit=40') { throw 'Eye activation failed' }
    if ($Case -eq 'Eye' -and ($trace -notmatch 'Insight damage=90' -or $trace -notmatch 'Enemy stagger hp=30' -or
        $trace -notmatch 'Eye closed' -or $trace -match 'Player hit')) { throw 'Counter damage or interruption failed' }
    if ($Case -eq 'Early' -and ($trace -notmatch 'Enemy stagger hp=106' -or $trace -match 'Insight damage=')) { throw 'Early bonus' }
    if ($Case -eq 'Expire') {
        $hit = $lines -match 'Player hit hp=75' | Select-Object -First 1
        if (!$hit -or $hit -notmatch '\[\s*(\d+)\]LogYangJian' -or [int]$Matches[1] -lt 82 -or [int]$Matches[1] -gt 99) { throw 'Enemy timing failed' }
        if ([regex]::Matches($trace,'Eye opened').Count -ne 3 -or [regex]::Matches($trace,'Eye opened spirit=40').Count -ne 2 -or
            $trace -notmatch 'Spirit low' -or $trace -notmatch 'Eye closed' -or $trace -notmatch 'Retry hp=100') { throw 'Spirit or reset failed' }
    }
    Write-Host "$mode $Case passed"
    return
}
if ($Case -in 'Duel','Retry','Evade') {
    $rounds = if ($Case -eq 'Retry') { 2 } else { 1 }
    if ([regex]::Matches($trace,'Duel started').Count -ne $rounds) { throw 'Unexpected number of mode transitions' }
    if ($Case -eq 'Duel') {
        $loc = $lines -match 'LogCheatManager: .*BugItGo' | Select-Object -Last 1
        if ($loc -notmatch 'BugItGo [-.\d]+ [-.\d]+ [-.\d]+ ([-.\d]+) ([-.\d]+)' -or
            [math]::Abs([double]$Matches[1]) -lt 6 -or [math]::Abs([double]$Matches[2]) -lt 3) { throw 'Lock camera did not turn' }
        if ($Audio -and $trace -notmatch 'Impact audio started') { throw 'No audio playback component' }
    }
    if ($trace -notmatch 'Duel started' -or $trace -notmatch 'Enemy pursuit' -or $trace -notmatch 'Enemy windup') { throw 'No AI engagement' }
    if ($Case -eq 'Duel' -and ($trace -notmatch 'Lock on' -or $trace -notmatch 'Enemy stagger hp=60' -or
        $trace -notmatch 'Victory' -or $trace -notmatch 'Lock off' -or $trace -match 'Player hit')) { throw 'Duel failed' }
    if ($Case -eq 'Retry' -and ($trace -notmatch 'Defeat' -or $trace -notmatch 'Retry hp=100' -or
        [regex]::Matches($trace,'Player hit').Count -ne 4 -or [regex]::Matches($trace,'Enemy pursuit').Count -lt 2)) { throw 'Retry failed' }
    if ($Case -eq 'Evade' -and ($trace -notmatch 'Counter evaded' -or $trace -match 'Player hit' -or $trace -notmatch 'Practice restored')) { throw 'Dodge failed' }
    Write-Host "$mode $Case passed"
    return
}
$hits = [regex]::Matches($trace, 'Impact damage=(\d+) hp=(\d+)') | ForEach-Object { "$($_.Groups[1].Value)/$($_.Groups[2].Value)" }
if ($Case -eq 'Collision') {
    $loc = $lines -match 'LogCheatManager: .*BugItGo' | Select-Object -Last 1
    if ($trace -notmatch 'Roll stamina=78' -or $loc -notmatch 'BugItGo ([-.\d]+) ([-.\d]+) ') { throw 'No diagonal roll' }
    $x = [double]$Matches[1]
    $y = [double]$Matches[2]
    $hero = $lines -match 'BP_ThirdPersonCharacter_C_\d+\.CollisionCylinder\.CapsuleRadius =' | Select-Object -Last 1
    $post = $lines -match 'TrainingPost_\d+\.Collider\.CapsuleRadius =' | Select-Object -Last 1
    if (!$hero -or !$post) { throw 'Missing runtime capsule sizes' }
    $contact = [double]($hero.Split('=')[-1]) + [double]($post.Split('=')[-1])
    $distance = [math]::Sqrt([math]::Pow($x - 166, 2) + [math]::Pow($y - 116, 2))
    if ($x -lt 60 -or $y -lt 60 -or $x -ge 166 -or [math]::Abs($distance - $contact) -gt 1) {
        throw "Missed the post collision at $x, $y ($distance cm)"
    }
} elseif ($Case -eq 'Reset') {
    if (($hits -join ',') -ne '48/72,14/58,14/44' -or $trace -match 'Heavy stamina=|Light[23] stamina=' -or
        $trace -notmatch '(?s)Plunge stamina=74.*Plunge landed.*Impact damage=48 hp=72.*Light1 stamina=.*Light1 stamina=' -or
        [regex]::Matches($trace,'Plunge landed').Count -ne 1) { throw 'Plunge or combo reset failed' }
} elseif ($Case -eq 'Stamina') {
    if (($hits -join ',') -ne '60/60,60/0' -or [regex]::Matches($trace,'Heavy stamina=').Count -ne 3 -or
        $trace -notmatch 'Heavy stamina=10' -or $trace -notmatch 'Stamina insufficient' -or $trace -notmatch 'Stamina full') {
        throw 'Exhaustion gate or recovery failed'
    }
} elseif ($Case -eq 'Miss') {
    if ($hits -or $trace -notmatch 'Heavy miss') { throw 'Range check failed' }
} else {
    $expected = '14/106,18/88,28/60'
    if ($Case -eq 'Combo') { $expected += ',60/0' }
    if (($hits -join ',') -ne $expected) { throw "Unexpected hit sequence $hits" }
    if ($trace -notmatch 'Light3 stamina=62' -or $trace -notmatch 'Counter armed') { throw 'Combo cost or counter failed' }
    if ($Case -eq 'Combo') {
        if ($trace -notmatch 'Player hit hp=80' -or $trace -notmatch 'Dummy reset hp=120' -or $trace -notmatch 'Stamina full') { throw 'Counter, reset or recovery failed' }
    } else {
        $x = @(foreach ($line in $lines) { if ($line -match 'BugItGo ([-.\d]+) ') { [double]$Matches[1] } })
        if ($x.Count -ne 2 -or ($x[1]-$x[0]) -lt 190 -or ($x[1]-$x[0]) -gt 290) { throw 'Roll displacement failed' }
        if ($trace -notmatch 'Counter evaded' -or $trace -match 'Player hit') { throw 'Roll immunity failed' }
    }
}
Write-Host "$mode $Case passed"
