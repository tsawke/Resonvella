from pathlib import Path
import hashlib
import json
import shutil
import tomllib

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / 'dist/windows/licenses'

def copy_licenses(source, destination):
    files = []
    if not source.is_dir():
        return files
    for file in source.iterdir():
        if file.is_file() and file.name.upper().startswith(('LICENSE', 'LICENCE', 'COPYING', 'NOTICE', 'OFL')):
            destination.mkdir(parents=True, exist_ok=True)
            shutil.copy2(file, destination / file.name)
            files.append(file.name)
    return files

def main():
    records = []
    lock = json.loads((ROOT / 'apps/desktop/package-lock.json').read_text(encoding='utf-8'))
    for key, record in lock['packages'].items():
        if not key or record.get('dev'):
            continue
        source = ROOT / 'apps/desktop' / key
        package = json.loads((source / 'package.json').read_text(encoding='utf-8'))
        name = package['name']
        files = copy_licenses(source, DEST / 'npm' / name.replace('/', '__'))
        records.append({'ecosystem': 'npm-runtime', 'name': name, 'version': package['version'], 'license': package.get('license'), 'files': files})
    rust_lock = tomllib.loads((ROOT / 'apps/desktop/src-tauri/Cargo.lock').read_text(encoding='utf-8'))
    registry = ROOT / 'work/toolchains/cargo/registry/src'
    for package in rust_lock['package']:
        if not package.get('source', '').startswith('registry+'):
            continue
        name = f"{package['name']}-{package['version']}"
        sources = list(registry.glob(f'*/{name}'))
        if not sources:
            records.append({'ecosystem': 'cargo-lock', 'name': package['name'], 'version': package['version'], 'cached': False})
            continue
        source = sources[0]
        metadata = tomllib.loads((source / 'Cargo.toml').read_text(encoding='utf-8'))['package']
        files = copy_licenses(source, DEST / 'rust' / name)
        records.append({'ecosystem': 'cargo-cached', 'name': package['name'], 'version': package['version'], 'license': metadata.get('license'), 'files': files})
    copy_licenses(ROOT / 'third_party/nlohmann_json', DEST / 'nlohmann_json')
    copy_licenses(ROOT / 'apps/desktop/public/fonts', DEST / 'manrope')
    for name in ['speexdsp', 'signalsmith-stretch', 'signalsmith-linear']:
        source = ROOT / 'third_party' / name
        copy_licenses(source, DEST / name)
        provenance = json.loads((source / 'provenance.json').read_text(encoding='utf-8'))
        records.append({'ecosystem': 'native-source', 'name': name, 'commit': provenance['commit'], 'sha256': provenance['archive_sha256']})
    notices = []
    for source in sorted((ROOT / 'third_party/speexdsp/libspeexdsp').glob('*')):
        if source.suffix not in ['.c', '.h']:
            continue
        text = source.read_text(encoding='utf-8-sig', errors='replace').lstrip()
        if text.startswith('/*') and '*/' in text:
            notices.append(source.name + '\n' + text[:text.index('*/')+2])
    (DEST / 'speexdsp/source-notices.txt').write_text('\n\n'.join(notices), encoding='utf-8')
    report = {'scope': 'npm production packages plus cached crates from the Cargo lock, including build-time and other-target packages; not a statement that every locked package is linked.', 'packages': records}
    DEST.mkdir(parents=True, exist_ok=True)
    (DEST / 'inventory.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    shutil.copy2(ROOT / 'THIRD_PARTY_NOTICES.md', ROOT / 'dist/windows/THIRD_PARTY_NOTICES.md')
    release_note = ROOT / 'docs/development-0.3.md'
    if release_note.is_file():
        notes = ROOT / 'dist/windows/docs'
        notes.mkdir(parents=True, exist_ok=True)
        shutil.copy2(release_note, notes / release_note.name)
        for name in ['development-0.2.md', 'virtual-microphone-validation-2026-11-15.md', 'windows-driver-signing-2026-11-15.md']:
            shutil.copy2(ROOT / 'docs' / name, notes / name)
    driver_notes = ROOT / 'dist/windows/drivers/windows'
    driver_notes.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / 'drivers/windows/README.md', driver_notes / 'README.md')
    font = ROOT / 'apps/desktop/public/fonts/Manrope.ttf'
    (font.parent / 'provenance.json').write_text(json.dumps({'source': 'https://raw.githubusercontent.com/google/fonts/main/ofl/manrope/Manrope%5Bwght%5D.ttf', 'sha256': hashlib.sha256(font.read_bytes()).hexdigest(), 'license': 'OFL-1.1'}, indent=2), encoding='utf-8')
    print(json.dumps({'packages_recorded': len(records), 'license_files': len(list(DEST.rglob('*LICENSE*'))), 'destination': str(DEST)}, ensure_ascii=False))

if __name__ == '__main__':
    main()
