$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$env:CARGO_HOME = Join-Path $root 'work/toolchains/cargo'
$env:RUSTUP_HOME = Join-Path $root 'work/toolchains/rustup'
$env:CARGO_TARGET_DIR = Join-Path $root 'build/cargo'
$env:npm_config_cache = Join-Path $root 'work/npm-cache'
$env:PATH = "$(Join-Path $env:CARGO_HOME 'bin');$env:PATH"
Set-Location -LiteralPath $root
& ./scripts/build-engine.ps1
Set-Location -LiteralPath (Join-Path $root 'apps/desktop')
& npm.cmd run tauri -- dev
