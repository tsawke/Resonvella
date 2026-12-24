# Prepare an UNSIGNED attestation testing draft. This script neither signs nor uploads.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$source=Join-Path $root 'build/driver/package'
$output=Join-Path $root 'build/driver-submission'
New-Item -ItemType Directory -Force -Path $output | Out-Null
$files=@('ResonvellaVad.inf','ResonvellaVad.sys','ResonvellaVad.cat','ResonvellaVad.pdb')
foreach($file in $files){if(!(Test-Path -LiteralPath (Join-Path $source $file))){throw "Missing submission input: $file. Build/package the driver first."}}
$ddf=Join-Path $output 'ResonvellaVad.ddf'
$instructions=@(
'.OPTION EXPLICIT',
'.Set Cabinet=on',
'.Set Compress=on',
'.Set CompressionType=MSZIP',
'.Set MaxDiskSize=0',
'.Set MaxCabinetSize=0',
'.Set CabinetNameTemplate=ResonvellaVad-x64-unsigned.cab',
('.Set DiskDirectoryTemplate="'+$output+'"'),
('.Set RptFileName="'+(Join-Path $output 'makecab.rpt')+'"'),
('.Set InfFileName="'+(Join-Path $output 'makecab.inf')+'"'),
'.Set DestinationDir=ResonvellaVad')
$instructions+=($files | ForEach-Object {'"'+(Join-Path $source $_)+'"'})
$instructions | Set-Content -LiteralPath $ddf -Encoding ascii
& makecab.exe /F $ddf *> (Join-Path $output 'makecab.log')
if($LASTEXITCODE -ne 0){throw 'CAB creation failed; see build/driver-submission/makecab.log'}
$cab=Join-Path $output 'ResonvellaVad-x64-unsigned.cab'
& expand.exe -D $cab *> (Join-Path $output 'contents.txt')
if($LASTEXITCODE -ne 0){throw 'CAB content inspection failed'}
$contents=Get-Content -LiteralPath (Join-Path $output 'contents.txt') -Raw
foreach($file in $files){if($contents -notmatch [regex]::Escape($file)){throw "Missing CAB member: $file"}}
# expand -D prints basenames. Inspect CFFILE entries to check the actual CAB paths.
$bytes=[IO.File]::ReadAllBytes($cab)
$offset=[BitConverter]::ToUInt32($bytes,16)
$count=[BitConverter]::ToUInt16($bytes,28)
$members=@()
for($index=0;$index -lt $count;$index++){
    $offset+=16
    $end=$offset
    while($bytes[$end] -ne 0){$end++}
    $members+=[Text.Encoding]::UTF8.GetString($bytes,$offset,($end-$offset))
    $offset=$end+1
}
foreach($file in $files){if($members -notcontains ('ResonvellaVad\'+$file)){throw "CAB member must be inside the driver subfolder: $file"}}
@{purpose='Unsigned attestation testing submission draft; production WHCP requires HLK results and the certification package';cab=$cab;sha256=(Get-FileHash -LiteralPath $cab).Hash;signed=$false;uploaded=$false;requires=@('Approved Hardware Developer Program account','Associated valid EV code signing certificate','Sign submission with registered SHA-256 certificate','Complete runtime and security validation');members=$members} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $output 'readiness.json') -Encoding utf8
Write-Output "Prepared unsigned testing draft: $cab"
