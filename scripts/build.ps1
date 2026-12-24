param([switch]$SkipNative)
$ErrorActionPreference = 'Stop'
$OutputEncoding = [Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$env:CARGO_HOME = Join-Path $root 'work/toolchains/cargo'
$env:RUSTUP_HOME = Join-Path $root 'work/toolchains/rustup'
$env:CARGO_TARGET_DIR = Join-Path $root 'build/cargo'
$env:npm_config_cache = Join-Path $root 'work/npm-cache'
$env:TEMP = Join-Path $root 'work/tmp'
$env:TMP = $env:TEMP
New-Item -ItemType Directory -Force -Path $env:TEMP | Out-Null
$env:PATH = "$(Join-Path $env:CARGO_HOME 'bin');$env:PATH"
if (-not (Get-Command cargo.exe -ErrorAction SilentlyContinue)) { throw 'Run scripts/setup-rust.ps1 first.' }
if (-not $SkipNative) { & ./scripts/build-engine.ps1 -Test }
Push-Location -LiteralPath (Join-Path $root 'apps/desktop')
try {
    if (-not (Test-Path -LiteralPath node_modules)) {
        & npm.cmd ci --no-audit --no-fund
        if ($LASTEXITCODE -ne 0) { throw 'Frontend dependency installation failed.' }
    }
    & npm.cmd run tauri -- build --no-bundle
    if ($LASTEXITCODE -ne 0) { throw 'Desktop build failed.' }
} finally { Pop-Location }
$destination = Join-Path $root 'dist/windows'
New-Item -ItemType Directory -Force -Path $destination | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'build/cargo/release/resonvella.exe') -Destination (Join-Path $destination 'Resonvella.exe') -Force
Copy-Item -LiteralPath (Join-Path $root 'build/native/engine/Release/resonvella-engine.exe') -Destination (Join-Path $destination 'resonvella-engine.exe') -Force
Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination $destination -Force
$version = (Get-Content -LiteralPath (Join-Path $root 'apps/desktop/package.json') -Raw | ConvertFrom-Json).version
[ordered]@{version=$version;platform='windows-x64';builtAt=(Get-Date -Format o);artifacts=@(Get-ChildItem -LiteralPath $destination -Filter '*.exe' | ForEach-Object { [ordered]@{name=$_.Name;bytes=$_.Length;sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash} })} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $root 'work/build-result.json') -Encoding utf8
Write-Output "Ready: $destination/Resonvella.exe"
