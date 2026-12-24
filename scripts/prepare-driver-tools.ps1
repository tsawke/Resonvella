$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$directory=Join-Path $root 'work/toolchains/wdk-10.0.26100.6584'
New-Item -ItemType Directory -Force -Path $directory | Out-Null
$url='https://api.nuget.org/v3-flatcontainer/microsoft.windows.wdk.x64/10.0.26100.6584/microsoft.windows.wdk.x64.10.0.26100.6584.nupkg'
$archive=Join-Path $directory 'wdk.nupkg'
if(!(Test-Path -LiteralPath $archive)){Invoke-WebRequest $url -OutFile $archive}
$env:DOTNET_CLI_HOME=Join-Path $root 'work/dotnet-home'
$env:NUGET_PACKAGES=Join-Path $root 'work/nuget-cache'
& dotnet nuget verify $archive --all *> (Join-Path $root 'work/wdk-signature-verification.log')
if($LASTEXITCODE -ne 0){throw 'WDK NuGet signature verification failed; see work/wdk-signature-verification.log'}
[IO.Compression.ZipFile]::ExtractToDirectory($archive,(Join-Path $directory 'package'),$true)
@{source=$url;sha256=(Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash;signatureVerification='dotnet nuget verify --all: passed';verified=(Get-Date -Format o);installedGlobally=$false} | ConvertTo-Json | Set-Content (Join-Path $directory 'provenance.json') -Encoding utf8
