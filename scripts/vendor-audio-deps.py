"""Fetch fixed upstream source trees. Never execute upstream build/download scripts."""
from pathlib import Path, PurePosixPath
import hashlib
import io
import json
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PINS = {
    'speexdsp': ('xiph/speexdsp', '1b28a0f61bc31162979e1f26f3981fc3637095c8'),
    'signalsmith-stretch': ('Signalsmith-Audio/signalsmith-stretch', '88061fd4eda56a2353c5d65c74aa3f4ccf76f9da'),
    'signalsmith-linear': ('Signalsmith-Audio/linear', '7bb1c8f36794d6980080ce817c91f8da8fe56a66'),
}
def main():
    output = ROOT / 'work/vendor-archives'
    output.mkdir(parents=True, exist_ok=True)
    for name, (repo, commit) in PINS.items():
        url = f'https://codeload.github.com/{repo}/zip/{commit}'
        request = urllib.request.Request(url, headers={'User-Agent': 'Resonvella-build'})
        with urllib.request.urlopen(request, timeout=45) as response:
            data = response.read()
        (output / f'{name}-{commit}.zip').write_bytes(data)
        target = ROOT / 'third_party' / name
        target.mkdir(parents=True, exist_ok=True)
        hashes = {}
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            for item in archive.infolist():
                parts = PurePosixPath(item.filename).parts[1:]
                if not parts or item.is_dir():
                    continue
                if any(part in ('.', '..') for part in parts) or PurePosixPath(*parts).is_absolute():
                    raise RuntimeError('Unsafe upstream archive path')
                destination = target.joinpath(*parts).resolve()
                if target.resolve() not in destination.parents:
                    raise RuntimeError('Archive escaped destination')
                destination.parent.mkdir(parents=True, exist_ok=True)
                content = archive.read(item)
                destination.write_bytes(content)
                hashes['/'.join(parts)] = hashlib.sha256(content).hexdigest()
        provenance = {'upstream': f'https://github.com/{repo}', 'commit': commit, 'archive': url, 'archive_sha256': hashlib.sha256(data).hexdigest(), 'original_file_sha256': hashes}
        (target / 'provenance.json').write_text(json.dumps(provenance, ensure_ascii=False, indent=2), encoding='utf-8')
        print(json.dumps({'name': name, 'files': len(hashes), 'commit': commit}))

if __name__ == '__main__':
    main()
