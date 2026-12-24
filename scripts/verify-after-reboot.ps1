param([string]$PythonExecutable = $env:RESONVELLA_PYTHON)
$ErrorActionPreference='Stop'
if ([string]::IsNullOrWhiteSpace($PythonExecutable)) { $PythonExecutable = 'python' }
$python = (Get-Command -Name $PythonExecutable -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$state=& (Join-Path $root 'scripts/collect-virtual-audio-state.ps1')
if(!$state.rebootObserved){throw 'The official installer requested a reboot. Save your work and restart Windows manually before this post-reboot check.'}
$env:PYTHONIOENCODING='utf-8'
& $python (Join-Path $root 'scripts/verify-virtual-route.py')
if($LASTEXITCODE -ne 0){throw 'Virtual capture verification failed'}
$route=Get-Content -LiteralPath (Join-Path $root 'work/verification/phase4/virtual-route-report.json') -Raw | ConvertFrom-Json
if(!$route.ok){throw 'No usable virtual route is available after reboot'}
& (Join-Path $root 'scripts/verify-obs-route.ps1')
$obs=Get-Content -LiteralPath (Join-Path $root 'work/verification/phase4/obs-route-report.json') -Raw | ConvertFrom-Json
if(!$obs.ok){throw 'OBS verification failed'}
@{ok=$true;verified=(Get-Date -Format o);boot=$state.lastBootUpTime;virtualRoute=$route.ok;processedMicrophoneObserved=$route.processed_microphone.nonzero_signal_observed;obs=$obs.ok;streamingStarted=$false;recordingStarted=$false} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $root 'work/verification/phase4/post-reboot-report.json') -Encoding utf8
Write-Output 'PASS: post-reboot virtual microphone and OBS route. No stream or microphone recording was started.'
