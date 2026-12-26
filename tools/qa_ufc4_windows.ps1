# Run from a dedicated qa/ref132/<release> folder. No global input or system changes.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [ValidateRange(1,3)][int]$Repeat = 1
)
$ErrorActionPreference='Stop'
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
    $process=Start-Process -FilePath $python -WindowStyle Hidden -WorkingDirectory $rt -ArgumentList ('-B "' + $entry + '" "' + $game + '" 255') -PassThru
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
    if($gp.Path -ne "$rt\bin\ufc4-runtime.exe"){throw 'Wrong QA PID'}
    $file=Join-Path $run.FullName 'host.csv'
    'timestamp,cpu_total_s,working_set_bytes,gpu_pct,gpu_memory_used_MiB,clock_mhz,temp_C,power_W' | Set-Content $file -Encoding ascii
    $nvidia=Get-Command nvidia-smi.exe -ErrorAction SilentlyContinue
    for($i=0;$i -lt 55 -and !$gp.HasExited -and !$process.HasExited;$i++){
        $gp.Refresh()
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
