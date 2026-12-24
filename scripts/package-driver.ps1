$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
New-Item -ItemType Directory -Force -Path (Join-Path $root 'work/verification/phase3') | Out-Null
$package=Join-Path $root 'build/driver/package'
$source=Join-Path $root 'drivers/windows/resonvella-vad'
New-Item -ItemType Directory -Force -Path $package | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'build/driver/ResonvellaVad.sys') -Destination $package -Force
if(Test-Path -LiteralPath (Join-Path $root 'build/driver/ResonvellaVad.pdb')){Copy-Item -LiteralPath (Join-Path $root 'build/driver/ResonvellaVad.pdb') -Destination $package -Force}
Copy-Item -LiteralPath (Join-Path $source 'package/ResonvellaVad.inf') -Destination $package -Force
Copy-Item -LiteralPath (Join-Path $source 'LICENSE.upstream') -Destination $package -Force
$inf2cat=Join-Path $root 'work/toolchains/wdk-10.0.26100.6584/package/c/bin/10.0.26100.0/x86/Inf2Cat.exe'
& $inf2cat "/driver:$package" /os:10_NI_X64 /uselocaltime *> (Join-Path $root 'work/driver-package.log')
if($LASTEXITCODE -ne 0){throw 'Inf2Cat signability check failed; see work/driver-package.log'}
$delivery=Join-Path $root 'dist/driver-development'
New-Item -ItemType Directory -Force -Path $delivery | Out-Null
Get-ChildItem -LiteralPath $package -File | Copy-Item -Destination $delivery -Force
Copy-Item -LiteralPath (Join-Path $root 'drivers/windows/README.md') -Destination (Join-Path $delivery 'README.md') -Force
Copy-Item -LiteralPath (Join-Path $source 'provenance.json') -Destination $delivery -Force
$signature=Get-AuthenticodeSignature -LiteralPath (Join-Path $package 'ResonvellaVad.sys')
@{built=$true;inf2cat='passed';signed=($signature.Status -eq 'Valid');signatureStatus=[string]$signature.Status;installed=$false;loaded=$false;loopbackVerified=$false;artifacts=@(Get-ChildItem -LiteralPath $delivery -File | ForEach-Object {@{name=$_.Name;sha256=(Get-FileHash -LiteralPath $_.FullName).Hash}})} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $root 'work/verification/phase3/driver-report.json') -Encoding utf8
Write-Output 'Unsigned development driver package prepared. No installation or boot changes performed.'
