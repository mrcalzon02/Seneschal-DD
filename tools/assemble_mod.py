"""Developer-only assembly of a locked, structural mod candidate; never deploys."""
import argparse
import hashlib
import json
import os
import stat
import tempfile
import zipfile
from pathlib import Path

from tools import package_mod as p


def assemble(stage, lock, output):
    stage, lock, output = map(Path, (stage, lock, output))
    if stage.is_symlink() or not stage.is_dir():
        raise p.PackageError('Expected a regular staging directory')
    stage = stage.resolve(strict=True)
    output = output.parent.resolve(strict=True) / output.name
    if not output.name.endswith('.candidate.zip'):
        raise p.PackageError('Output must end in .candidate.zip')
    if output.is_relative_to(stage) or lock.resolve(strict=True).is_relative_to(stage):
        raise p.PackageError('Lock and output must be outside staging')
    if output.exists() or output.is_symlink():
        raise p.PackageError('Candidate already exists')
    if lock.is_symlink() or not lock.is_file() or lock.stat().st_size > 256 * 1024:
        raise p.PackageError('Invalid component lock')
    with lock.open('rb') as stream:
        data = stream.read(256 * 1024 + 1)
    if len(data) > 256 * 1024:
        raise p.PackageError('Oversized component lock')
    manifest = json.loads(data.decode('utf-8'), object_pairs_hook=p.unique_object)
    if (not isinstance(manifest, dict) or set(manifest) != {'schema', 'files'}
            or type(manifest['schema']) is not int or manifest['schema'] != 1
            or not isinstance(manifest['files'], list) or not 1 <= len(manifest['files']) < 4096):
        raise p.PackageError('Invalid component lock schema')
    records = {}
    for item in manifest['files']:
        if not isinstance(item, dict) or set(item) != {'path', 'roles', 'sha256'}:
            raise p.PackageError('Invalid component lock record')
        rel = item['path']
        p.safe_parts(f'{p.ROOT}/{rel}') if isinstance(rel, str) else p.safe_parts(rel)
        if rel == 'package-manifest.json' or rel in records:
            raise p.PackageError('Duplicate or reserved component path')
        records[rel] = item
    found = set()
    total = 0
    def walk_error(error):
        raise error
    for directory, dirs, files in os.walk(stage, followlinks=False, onerror=walk_error):
        for name in dirs + files:
            path = Path(directory) / name
            mode = path.lstat().st_mode
            if not (stat.S_ISDIR(mode) if name in dirs else stat.S_ISREG(mode)):
                raise p.PackageError('Non-regular staging entry')
            if name in files:
                rel = path.relative_to(stage).as_posix()
                if rel not in records:
                    raise p.PackageError(f'Unlisted staged component: {rel}')
                found.add(rel)
                size = path.stat().st_size
                total += size
                if not size or total > p.TOTAL_LIMIT:
                    raise p.PackageError('Empty or oversized staged payload')
    if found != set(records):
        raise p.PackageError('Missing staged component')
    canonical = {'schema': 1, 'files': [records[k] for k in sorted(records)]}
    for record in canonical['files']:
        tags = record['roles']
        if not isinstance(tags, list) or any(not isinstance(t, str) for t in tags):
            raise p.PackageError('Invalid component roles')
        record['roles'] = sorted(tags)
    manifest_bytes = (json.dumps(canonical, sort_keys=True, separators=(',', ':')) + '\n').encode('utf-8')
    def info(name):
        entry = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
        entry.create_system = 3
        entry.external_attr = (stat.S_IFREG | 0o644) << 16
        entry.compress_type = zipfile.ZIP_STORED
        return entry
    fd, temporary = tempfile.mkstemp(prefix='.sen-candidate-', suffix='.zip', dir=output.parent)
    os.close(fd)
    try:
        with zipfile.ZipFile(temporary, 'w') as z:
            for rel in sorted(records):
                digest = hashlib.sha256()
                count = 0
                with (stage / rel).open('rb') as source, z.open(info(f'{p.ROOT}/{rel}'), 'w', force_zip64=True) as dest:
                    while chunk := source.read(1024 * 1024):
                        count += len(chunk)
                        if count > p.TOTAL_LIMIT:
                            raise p.PackageError('Staged file grew beyond limit')
                        digest.update(chunk)
                        dest.write(chunk)
                if digest.hexdigest() != records[rel]['sha256']:
                    raise p.PackageError(f'Locked component hash mismatch: {rel}')
            z.writestr(info(p.MANIFEST), manifest_bytes)
        result = p.check_package(temporary)
        # Publish only validated candidates, with no overwrite even on a race.
        os.link(temporary, output)
        return result
    finally:
        Path(temporary).unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stage')
    parser.add_argument('lock')
    parser.add_argument('output')
    args = parser.parse_args()
    try:
        result = assemble(args.stage, args.lock, args.output)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile) as exc:
        print(f'BLOCKED: {exc}')
        return 2
    print(json.dumps(result, sort_keys=True))
    print('STRUCTURAL CANDIDATE ONLY — not a release or activation proof.')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
