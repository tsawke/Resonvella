$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
@{running=$true;started=(Get-Date -Format o)} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $root 'work/desktop-build-status.json') -Encoding utf8
try {
    & (Join-Path $root 'scripts/build.ps1') -SkipNative *> (Join-Path $root 'work/desktop-build.log')
    @{ok=$true;finished=(Get-Date -Format o)} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $root 'work/desktop-build-status.json') -Encoding utf8
} catch {
    $_ | Out-String | Add-Content -LiteralPath (Join-Path $root 'work/desktop-build.log') -Encoding utf8
    @{ok=$false;error=$_.Exception.Message;finished=(Get-Date -Format o)} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $root 'work/desktop-build-status.json') -Encoding utf8
    exit 1
}
