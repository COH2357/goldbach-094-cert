# run_lean.ps1 -- time one Lean compile, sample peak memory, log to file.
# usage: run_lean.ps1 -File <abs path .lean> -Tag <name> [-Extra <lean args>]
param(
  [Parameter(Mandatory=$true)][string]$File,
  [Parameter(Mandatory=$true)][string]$Tag,
  [string]$Extra = ""
)
$ErrorActionPreference = "Stop"
$env:PATH = "C:\Users\coh23\.elan\bin;$env:PATH"
$root = "E:\dsh-work\gedebahe\lean"
$logs = "E:\dsh-work\gedebahe\_scratch\cert_mva\logs"
$log  = Join-Path $logs "$Tag.log"
$tot  = Join-Path $logs "$Tag.sec"
Set-Location $root

# memory guard: require >= 4.5 GB free
$free = (Get-Counter '\Memory\Available MBytes').CounterSamples.CookedValue
if ($free -lt 4500) {
  "ABORT: only $([math]::Round($free)) MB free" | Set-Content -Encoding utf8 $log
  "0" | Set-Content -Encoding utf8 $tot
  Write-Output "ABORT_LOWMEM $Tag free_MB=$([math]::Round($free))"
  exit 3
}

$peak = 0
$sw = [System.Diagnostics.Stopwatch]::StartNew()
$args = "lake env lean --root=.. $Extra `"$File`" > `"$log`" 2>&1"
$p = Start-Process -FilePath "cmd.exe" -ArgumentList "/c $args" -PassThru -NoNewWindow
while (-not $p.HasExited) {
  $lp = Get-Process -Name lean -ErrorAction SilentlyContinue
  if ($lp) { $m = ($lp | Measure-Object WorkingSet64 -Sum).Sum; if ($m -gt $peak) { $peak = $m } }
  Start-Sleep -Milliseconds 120
}
$sw.Stop()
$sec = [math]::Round($sw.Elapsed.TotalSeconds, 2)
$sec | Set-Content -Encoding utf8 $tot
$sz = (Get-Item $File).Length
$lines = (Get-Content $File | Measure-Object -Line).Lines
Write-Output ("TAG={0} sec={1} size={2} lines={3} peakMB={4} exit={5}" -f $Tag, $sec, $sz, $lines, [math]::Round($peak/1MB,1), $p.ExitCode)
