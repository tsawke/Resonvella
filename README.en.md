[Original guide](README.md)

# Resonvella

Resonvella is a Windows audio workstation for mixing a microphone with backing tracks. A native audio engine handles processing while a desktop interface controls the mix.

## Getting started

Read [PRODUCT.md](PRODUCT.md) and the [architecture notes](docs/architecture.md). Check the Windows prerequisites in the main guide before using [scripts/dev.ps1](scripts/dev.ps1) for development or [scripts/build.ps1](scripts/build.ps1) for a build. Review [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) before distributing binaries.

## Windows tool paths

The driver build uses Visual Studio's installation directory or `vswhere.exe` to find the x64 compiler. For a custom installation, set `RESONVELLA_VCVARS` to the full path of `vcvars64.bat`.

After installing the virtual audio device and restarting Windows, run `./scripts/verify-after-reboot.ps1` from the repository root. The check uses Python on your search path by default. Set `RESONVELLA_PYTHON` or pass `-PythonExecutable` to select a specific interpreter. The check plays a test signal and records the virtual input.

## Bundled components

See the license files for [nlohmann/json](third_party/nlohmann_json/LICENSE.MIT), [SpeexDSP](third_party/speexdsp/COPYING), [the upstream driver](drivers/windows/resonvella-vad/LICENSE.upstream) and [Manrope](apps/desktop/public/fonts/OFL.txt). The [font record](apps/desktop/public/fonts/provenance.json) identifies the bundled file and its checksum.
