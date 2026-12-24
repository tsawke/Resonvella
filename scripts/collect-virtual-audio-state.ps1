$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$attempt=Get-Content -LiteralPath (Join-Path $root 'work/third-party/VB-CABLE-Pack46/install-attempt.json') -Raw | ConvertFrom-Json
$system=Get-CimInstance Win32_OperatingSystem
$guard=Get-CimInstance -Namespace root/Microsoft/Windows/DeviceGuard -ClassName Win32_DeviceGuard
$drivers=Get-CimInstance Win32_PnPSignedDriver | Where-Object {$_.DeviceName -like '*VB-Audio*'} | Select-Object DeviceName,DriverVersion,IsSigned,Signer,InfName,DriverProviderName
$state=@{userReported='Installation completed; installer requested reboot';installerStarted=$attempt.started;collected=(Get-Date -Format o);lastBootUpTime=$system.LastBootUpTime.ToString('o');rebootObserved=($system.LastBootUpTime -gt [datetime]$attempt.started);driverDevices=@($drivers);security=@{secureBootConfigured=(Get-ItemProperty -LiteralPath 'HKLM:/SYSTEM/CurrentControlSet/Control/SecureBoot/State').UEFISecureBootEnabled;virtualizationBasedSecurityStatus=$guard.VirtualizationBasedSecurityStatus;securityServicesRunning=$guard.SecurityServicesRunning;memoryIntegrityRunning=($guard.SecurityServicesRunning -contains 2)};ownDriverInstalled=$false;ownDriverSigned=$false}
$destination=Join-Path $root 'work/verification/phase4/installation-state.json'
$state | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $destination -Encoding utf8
Write-Output $state
