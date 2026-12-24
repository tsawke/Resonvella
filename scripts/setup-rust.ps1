$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$toolsRoot = Join-Path $root 'work/toolchains'
New-Item -ItemType Directory -Force -Path $toolsRoot | Out-Null
$env:CARGO_HOME = Join-Path $toolsRoot 'cargo'
$env:RUSTUP_HOME = Join-Path $toolsRoot 'rustup'
$env:RUSTUP_INIT_SKIP_PATH_CHECK = 'yes'
$installer = Join-Path $toolsRoot 'rustup-init.exe'
$url = 'https://static.rust-lang.org/rustup/dist/x86_64-pc-windows-msvc/rustup-init.exe'
Invoke-WebRequest -Uri $url -OutFile $installer
$published = (Invoke-RestMethod -Uri "$url.sha256").Trim().Split(' ')[0]
if ((Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash.ToLowerInvariant() -ne $published.ToLowerInvariant()) { throw 'Rustup checksum mismatch.' }
& $installer -y --no-modify-path --profile minimal --default-toolchain 1.100.0
if ($LASTEXITCODE -ne 0) { throw 'Rust installation failed.' }
& (Join-Path $env:CARGO_HOME 'bin/rustc.exe') --version
