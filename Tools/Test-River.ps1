param(
    [string]$Game = '.\Builds\V0.1.8\Windows\YangJian.exe',
    [ValidateSet('Clear','Retry','Escape','Surge','Return','Claw','Outer')][string]$Case = 'Clear',
    [switch]$Render,
    [switch]$Audio
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$logs = Join-Path $root 'Saved\Validation'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$exe = (Resolve-Path -LiteralPath $Game).Path
$id = Get-Random -Minimum 10000000 -Maximum 2000000000
$log = "$logs\River-$Case-$id.log"
$keys = [ordered]@{15='B';26='Q'}
$shots = 10,39,70,105
switch ($Case) {
    Return {
        $keys = [ordered]@{
            15='Enter';27='RightMouseButton';63='RightMouseButton';115='Down';121='Enter'
            135='Down';141='Down';147='Down';153='Enter'
            213='Escape';220='Up';226='Enter';245='Enter'
        }
        $shots=110,151,203,239,265
        $stop=276
        $pattern='Trial page=2.*Trial page=0.*Trial start stage=2'
    }
    Clear {
        $keys.Add(93,'E');$keys.Add(103,'RightMouseButton');$keys.Add(140,'X')
        $keys.Add(230,'C');$keys.Add(248,'RightMouseButton');$keys.Add(282,'RightMouseButton')
        $keys.Add(380,'Enter')
        $shots += 115,127,158,201,224,264,309,333,365,393
        $stop=408
        $pattern='River vein pierced.*Insight damage=120.*Guard broken hp=240.*Execution damage=135.*River phase II.*River windup move=2.*Hound.*River boss sinks.*River trial cleared.*Trial page=5.*Trial page=0'
    }
    Retry {
        $keys.Add(64,'Z');$keys.Add(445,'Enter');$keys.Add(500,'R')
        $stop=555
        $shots += 135,195,395,470
        $pattern='River impact move=1 .*inside=1.*Player hit hp=65.*River windup move=0.*Defeat.*Trial page=6.*Trial start stage=4 retries=1.*Trial start stage=4 retries=2'
    }
    Escape {
        $keys.Add(98,'S');$keys.Add(99,'LeftControl')
        $shots += 121,135
        $stop=147
        $pattern='Roll stamina=.*River impact move=1 .*inside=0'
    }
    Claw {
        $keys.Add(175,'Z')
        $shots += 174,181,185
        $stop=203
        $pattern='Player hit hp=65.*River impact move=0 .*inside=1.*Parried eye=0 guard=50'
    }
    Outer {
        $keys.Add(93,'E');$keys.Add(103,'RightMouseButton');$keys.Add(140,'X')
        $keys.Add(187,'S');$keys.Add(188,'LeftShift')
        $shots += 204,217,225
        $stop=242
        $pattern='River phase II.*River windup move=2.*River impact move=2 distance=[5-9][0-9]{2} inside=0'
    }
    Surge {
        $keys.Add(93,'E');$keys.Add(103,'RightMouseButton');$keys.Add(140,'X')
        $keys.Add(194,'S');$keys.Add(195,'LeftControl')
        $shots += 203,217,231
        $stop=242
        $pattern='River phase II.*River windup move=2.*River impact move=2 .*inside=1.*Player hit hp=65'
    }
}
$commands = foreach ($step in $keys.GetEnumerator()) {
    ('DEFER '*$step.Key)+'Input.+key '+$step.Value
    $release = if ($Case -eq 'Claw' -and $step.Value -eq 'Z') {185}
        elseif ($Case -eq 'Outer' -and $step.Value -in 'S','LeftShift') {229}
        elseif ($step.Value -eq 'Z') {145} else {$step.Key+2}
    ('DEFER '*$release)+'Input.-key '+$step.Value
}
if ($Render) { foreach ($frame in $shots) { $commands+=('DEFER '*$frame)+'Shot' } }
$name = "River$id.txt"
$file = Join-Path (Split-Path -Parent $exe) "YangJian\Binaries\$name"
if (Test-Path -LiteralPath $file) { throw "Macro already exists $file" }
[IO.File]::WriteAllLines($file,[string[]]$commands)
$exec = 'DEFER DEFER EXEC '+$name+','+('DEFER '*$stop)+'Quit'
$options = @('-unattended','-nosound','-NoAnalytics',"-YJTestSlot=$id",'-UseFixedTimeStep','-FPS=30',
    ('-AbsLog="{0}"' -f $log),('-ExecCmds="{0}"' -f $exec))
if ($Render) { $options+=@('-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-dx12') }
else { $options+=@('-nullrhi','-NoShaderCompile') }
if ($Audio) { $options=$options -ne '-nosound' }
Write-Host $log
try {
    $p=Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path -Parent $exe) -WindowStyle Hidden -PassThru -Wait
} finally { Move-Item -LiteralPath $file -Destination "$logs\$name" }
$lines=Get-Content -LiteralPath $log
$trace=($lines -match 'LogYangJian:') -join [Environment]::NewLine
Write-Host $trace
if ($Case -eq 'Return' -and $trace -notmatch '(?s)Saved checkpoint=2 clears=0.*River boss rises') { throw 'No checkpoint before challenge' }
if ($p.ExitCode -or $lines -match 'Fatal error:|: Error:|Ensure condition|Failed to load map' -or
    [regex]::Matches($trace,'Saved checkpoint=').Count -ne [int]($Case -eq 'Return') -or
    $trace -notmatch ('(?s)River boss rises hp=360.*Trial start stage=4.*'+$pattern)) {
    throw "River $Case failed. Check $log"
}
if ($Case -in 'Escape','Outer' -and $trace -match 'Player hit') { throw 'Water damaged player outside mark' }
if ($Case -eq 'Clear' -and $trace -notmatch 'River impact move=2 .*inside=0') { throw 'Inner safe zone failed' }
if ($Audio) {
    if ($trace -notmatch 'River sound rise') { throw 'Missing arrival sound' }
    if ($Case -eq 'Clear' -and $trace -notmatch '(?s)River sound spout.*River sound wrath.*River sound surge.*River sound splash.*River sound sink') {
        throw 'Boss audio sequence failed'
    }
    if ($Case -eq 'Claw' -and $trace -notmatch 'River sound claw') { throw 'Missing claw telegraph sound' }
}
if ($Render -and ($lines -match 'Failed to compile Material|Failed to find.*M_River|Material with missing usage flag' -or
    !($lines -match 'systemresolution\.resx="1920"') -or !($lines -match 'systemresolution\.resy="1080"'))) {
    throw "River render validation failed. Check $log"
}
Write-Host "River $Case passed"
