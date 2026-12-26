param(
    [Parameter(Mandatory)][string]$Game,
    [ValidateSet('Smoke','Story','Core','All')][string]$Suite='Smoke',
    [switch]$Render,
    [switch]$Audio,
    [switch]$Rates
)
$ErrorActionPreference='Stop'
$gamePath=(Resolve-Path -LiteralPath $Game).Path
$root=Split-Path -Parent $PSScriptRoot
$run=Join-Path $root ('Saved\Validation\Run-'+$Suite+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Validation report $run"
$csvOptions=@{NoTypeInformation=$true}
if($PSVersionTable.PSVersion.Major -ge 6){$csvOptions=@{}}
$failed=[Collections.Generic.List[string]]::new()
$results=[Collections.Generic.List[object]]::new()
function Invoke-YangJianCheck([string]$Feature,[string]$Scene='', [int]$Rate=30){
    $command=Join-Path $PSScriptRoot "Test-$Feature.ps1"
    $argsForTest=@{Game=$gamePath}
    $name=$Feature
    if($Scene){
        $argsForTest.Case=$Scene
        $name+='-'+$Scene
    }
    if($Feature -in 'Blade','Spear'){
        $argsForTest.Rate=$Rate
        $name+="-$Rate"
    }
    if($Feature -ne 'Court'){
        $argsForTest.Render=($Render -and $Rate -eq 30)
    }
    if($Feature -in 'Combat','River','Ferry','Spear'){$argsForTest.Audio=[bool]$Audio}
    $log=Join-Path $run "$name.txt"
    $sw=[Diagnostics.Stopwatch]::StartNew()
    $ok=$true
    $detail=''
    try{
        & $command @argsForTest *> $log
    } catch {
        $ok=$false
        $failed.Add($name)
        $detail=$_.Exception.Message
        Add-Content -LiteralPath $log -Value ($_|Out-String)
    }
    $sw.Stop()
    $result=if($ok){'Pass'}else{'FAIL'}
    $results.Add([pscustomobject]@{Scenario=$name;Status=$result;Seconds=[math]::Round($sw.Elapsed.TotalSeconds,2);Detail=$detail})
    $results|Export-Csv @csvOptions -Encoding UTF8 -LiteralPath "$run\Report.csv"
    Write-Host "$result $name $detail"
}
function Get-YangJianCases([string]$Feature){
    $command=Get-Command -Name (Join-Path $PSScriptRoot "Test-$Feature.ps1")
    $cases=@($command.Parameters['Case'].Attributes|Where-Object {$_ -is [System.Management.Automation.ValidateSetAttribute]}|ForEach-Object {$_.ValidValues})
    if(!$cases){throw "No cases declared in $Feature"}
    $cases
}
Get-FileHash -LiteralPath $gamePath,(Join-Path (Split-Path -Parent $gamePath) 'YangJian\Binaries\Win64\YangJian.exe') | Export-Csv @csvOptions -Encoding UTF8 -LiteralPath "$run\Binaries.csv"
if($Suite -eq 'Smoke'){
    Invoke-YangJianCheck Demo
    Invoke-YangJianCheck Blade Eye
    Invoke-YangJianCheck Ferry Battle
    Invoke-YangJianCheck River Retry
    Invoke-YangJianCheck Combat Parry
}
if($Suite -in 'Story','All'){
    foreach($feature in 'Ferry','River'){
        foreach($case in Get-YangJianCases $feature){Invoke-YangJianCheck $feature $case}
    }
}
if($Suite -in 'Core','All'){
    foreach($feature in 'Demo','Handling','Movement','Court'){Invoke-YangJianCheck $feature}
    foreach($feature in 'Blade','Combat','Spear'){
        foreach($case in Get-YangJianCases $feature){Invoke-YangJianCheck $feature $case}
    }
}
if($Rates){
    foreach($rate in 60,90){
        Invoke-YangJianCheck Spear Chain $rate
        foreach($case in 'Thrust','Tap','Plunge','Eye','Cancel'){Invoke-YangJianCheck Blade $case $rate}
    }
}
if($failed.Count){ throw "Failed $($failed.Count) of $($results.Count) checks ($($failed -join ', ')). See $run" }
Write-Host "$($results.Count) checks passed. See $run"
