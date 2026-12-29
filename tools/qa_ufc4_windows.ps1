# Run from a dedicated qa/ref132/<release> folder. No global input or system changes.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [ValidateRange(1,3)][int]$Repeat = 1,
    [switch]$WaitTrace,
    [switch]$ReadbackTrace,
    [switch]$WriteStep,
    [switch]$WriteWindow,
    [int]$WriteWindowMaxBytes = 0,
    [switch]$TimerSleep,
    [string]$ReadbackLinearOnly = '',
    [switch]$ReadbackLinearLog,
    [int]$PrepWorkers = -1,
    [int]$FpsLimit = -1,
    [string]$Runtime = ''
)
$ErrorActionPreference='Stop'
function Write-UfcProfileSample($target, $path) {
    $time=Get-Date
    $target.Refresh()
    $threads=@{}
    foreach($thread in $target.Threads){
        try{$threads["$($thread.Id)"]=$thread.TotalProcessorTime.TotalMilliseconds}catch{continue}
    }
    $row=[ordered]@{stamp=$time.ToString('o');pid=$target.Id;cpu=$target.TotalProcessorTime.TotalMilliseconds;threads=$threads;ws=$target.WorkingSet64;private_bytes=$target.PrivateMemorySize64}
    $filter="Name LIKE 'pid[_]$($target.Id)[_]%'"
    $engines=@{}
    try{
        foreach($item in Get-CimInstance Win32_PerfRawData_GPUPerformanceCounters_GPUEngine -Filter $filter){
            $engines[$item.Name]=@($item.Timestamp_Sys100NS,$item.RunningTime)
        }
        $mem=@(Get-CimInstance Win32_PerfRawData_GPUPerformanceCounters_GPUProcessMemory -Filter $filter)
        if($mem.Count){
            $row.dedicated=($mem | Measure-Object DedicatedUsage -Sum).Sum
            $row.shared=($mem | Measure-Object SharedUsage -Sum).Sum
            $row.committed=($mem | Measure-Object TotalCommitted -Sum).Sum
        }
    }catch{$row.error=$_.Exception.Message}
    $row.engines=$engines
    $row.sample_ms=((Get-Date)-$time).TotalMilliseconds
    $row | ConvertTo-Json -Depth 5 -Compress | Add-Content -LiteralPath $path -Encoding ascii
}
$rt=(Get-Location).Path
$qa=Split-Path (Split-Path $rt -Parent) -Parent
$python=Join-Path $rt 'python\python.exe'
$entry=Join-Path $PSScriptRoot 'qa_ufc4_windows.py'
$tests=Join-Path $PSScriptRoot '..\tests\test_qa_ufc4.py'
$game=(Resolve-Path -LiteralPath $GameRoot).Path
if((Split-Path $qa -Leaf) -ne 'qa' -or !(Test-Path -LiteralPath "$game\eboot.bin")){ throw 'Check QA and game directories' }
if((Get-FileHash $python).Hash -ne '31FE10B4ED82A2F960AF0EF9931F46A4B84FF286F8B6FFD9DEE098CF4F10F17F'){throw 'Unexpected Python'}
& $python -B $tests
if($LASTEXITCODE){throw 'Metrics tests failed'}
for($iteration=1;$iteration -le $Repeat;$iteration++){
    if(Get-Process 'ufc4-runtime*' -ErrorAction SilentlyContinue){throw 'Another UFC4 instance is active'}
    $before=Get-Date
    if($WaitTrace -and $ReadbackTrace){throw "Separate the two diagnostics"}
    $traceArg=if($WaitTrace){" --wait-trace"}elseif($ReadbackTrace){" --readback-trace"}else{""}
    if($WriteWindow){$traceArg += " --write-window"}elseif($WriteStep){$traceArg += " --write-step"}
    if($WriteWindowMaxBytes -gt 0){$traceArg += " --window-max-bytes $WriteWindowMaxBytes"}
    if($TimerSleep){$traceArg += " --timer-sleep"}
    if($ReadbackLinearOnly){$traceArg += " --readback-linear-only $ReadbackLinearOnly"}
    if($ReadbackLinearLog){$traceArg += " --readback-linear-log"}
    if($PrepWorkers -ge 0){$traceArg += " --prep-workers $PrepWorkers"}
    if($FpsLimit -ge 0){$traceArg += " --fps-limit $FpsLimit"}
    $expectedRuntime = if($Runtime){(Resolve-Path -LiteralPath $Runtime).Path}else{"$rt\bin\ufc4-runtime.exe"}
    if($Runtime){$traceArg += (' --runtime "' + $expectedRuntime + '"')}
    $process=Start-Process -FilePath $python -WindowStyle Hidden -WorkingDirectory $rt -ArgumentList ('-B "' + $entry + '" "' + $game + '" 255' + $traceArg) -PassThru
    $run=$null
    for($i=0;$i -lt 100 -and !$process.HasExited;$i++){
        Start-Sleep -Milliseconds 250
        $run=Get-ChildItem "$qa\min-*" -Directory | Where-Object {$_.CreationTime -ge $before -and (Test-Path "$($_.FullName)\events.txt")} | Sort-Object Name -Descending | Select-Object -First 1
        if($run){break}
    }
    if(!$run){throw 'No QA log created. Check release and profile hashes.'}
    Write-Output $run.FullName
    $line=Get-Content "$($run.FullName)\events.txt" -First 1
    if($line -notmatch 'pid (\d+) runtime'){throw 'Missing QA PID'}
    $gp=Get-Process -Id ([int]$Matches[1])
    if($gp.Path -ne $expectedRuntime){throw 'Wrong QA PID'}
    $file=Join-Path $run.FullName 'host.csv'
    'timestamp,cpu_total_s,working_set_bytes,gpu_pct,gpu_memory_used_MiB,clock_mhz,temp_C,power_W' | Set-Content $file -Encoding ascii
    $nvidia=Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue
    for($i=0;$i -lt 55 -and !$gp.HasExited -and !$process.HasExited;$i++){
        Write-UfcProfileSample $gp (Join-Path $run.FullName "profile.jsonl")
        $cpu=$gp.TotalProcessorTime.TotalSeconds.ToString([cultureinfo]::InvariantCulture)
        $ram=$gp.WorkingSet64
        $sample=',,,,'
        if($nvidia){
            $values=& $nvidia.Source --query-gpu=utilization.gpu,memory.used,clocks.current.graphics,temperature.gpu,power.draw --format=csv,noheader,nounits
            if($LASTEXITCODE -eq 0 -and @($values).Count -eq 1){$sample=$values}
        }
        "$(Get-Date -Format o),$cpu,$ram,$sample" | Add-Content $file -Encoding ascii
        if($process.WaitForExit(5000)){break}
    }
    if(!$process.WaitForExit(20000)){throw 'Launcher did not exit within timeout'}
    if($process.ExitCode -ne 0 -or !(Test-Path "$($run.FullName)\combat.json")){throw "Inconclusive QA run $($process.ExitCode). Review events.txt and runtime.log"}
    Get-Content "$($run.FullName)\combat.json"
}
