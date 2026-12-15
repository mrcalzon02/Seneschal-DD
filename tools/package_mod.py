"""Developer-only, read-only structural check of a prospective Seneschal ZIP."""
import argparse
import hashlib
import json
import re
import stat
import zipfile
from pathlib import PurePosixPath

ROOT = 'Seneschal'
MANIFEST = f'{ROOT}/package-manifest.json'
WEIGHT_LIMIT = 1_000_000_000  # strictly less than, decimal bytes
TOTAL_LIMIT = 2 * 1024**3  # provisional diagnostic resource limit
REQUIRED = {'game_metadata', 'content'}
ALLOWED = REQUIRED | {'localization', 'assets', 'licenses'}
FORBIDDEN_SUFFIXES = {'.dll', '.so', '.dylib', '.asi', '.lib', '.a', '.sys', '.ocx', '.pyd', '.exe', '.msi', '.bat', '.cmd', '.ps1', '.sh', '.py', '.pyc',
                      '.vbs', '.js', '.jar', '.lnk', '.url', '.reg', '.com', '.scr'}
RESERVED = {'CON', 'PRN', 'AUX', 'NUL', *(f'COM{i}' for i in range(10)),
            *(f'LPT{i}' for i in range(10))}


class PackageError(ValueError):
    pass


def safe_parts(name):
    if not isinstance(name, str) or len(name) > 240:
        raise PackageError('Invalid path length or type')
    parts = name.split('/')
    for part in parts:
        if (not part or part in {'.', '..'} or part[-1] in '. '
                or any(ord(c) < 32 or ord(c) > 126 or c in '\\:*?"<>|' for c in part)
                or part.split('.')[0].upper() in RESERVED):
            raise PackageError(f'Unsafe package path: {name!r}')
    return parts


def unique_object(pairs):
    out = {}
    for key, value in pairs:
        if key in out:
            raise PackageError('Duplicate manifest key')
        out[key] = value
    return out


def check_package(path):
    """Return measured layout totals. Does NOT certify loading or runtime behavior."""
    with zipfile.ZipFile(path) as z:
        entries = z.infolist()
        if not entries or len(entries) > 4096:
            raise PackageError('Invalid archive entry count')
        files, names, prefixes = {}, set(), {}
        total = 0
        for entry in entries:
            name = entry.filename
            if entry.orig_filename != name:
                raise PackageError('Truncated entry name')
            is_dir = entry.is_dir()
            parts = safe_parts(name[:-1] if is_dir else name)
            if parts[0] != ROOT or (len(parts) == 1 and not is_dir):
                raise PackageError('Exactly one Seneschal root folder required')
            for i in range(1, len(parts) + 1):
                prefix = '/'.join(parts[:i]); key = prefix.lower()
                if prefixes.setdefault(key, prefix) != prefix:
                    raise PackageError('Case-colliding package paths')
            key = '/'.join(parts).lower()
            if key in names:
                raise PackageError('Duplicate archive path')
            names.add(key)
            mode = stat.S_IFMT(entry.external_attr >> 16)
            if mode not in {0, stat.S_IFDIR if is_dir else stat.S_IFREG}:
                raise PackageError('Non-regular archive entry')
            if entry.flag_bits & 1 or entry.compress_type not in {zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED}:
                raise PackageError('Encrypted or unsupported compression')
            if is_dir:
                if entry.file_size:
                    raise PackageError('Nonempty directory entry')
                continue
            if PurePosixPath(name).suffix.lower() in FORBIDDEN_SUFFIXES or PurePosixPath(name).suffix.lower() not in {'.xml','.txt','.darkest','.json','.png','.loc','.loc2','.atlas','.skel','.bank'}:
                raise PackageError('Separate executable, library, installer, script or shortcut is forbidden')
            total += entry.file_size
            if not entry.file_size or total > TOTAL_LIMIT:
                raise PackageError('Empty file or package exceeds diagnostic byte limit')
            files[name] = entry
        for name in files:
            parts = name.split('/')
            if any('/'.join(parts[:i]) in files for i in range(1, len(parts))):
                raise PackageError('File used as parent directory')
        if MANIFEST not in files or files[MANIFEST].file_size > 256 * 1024:
            raise PackageError('Missing or oversized package manifest')
        manifest = json.loads(z.read(MANIFEST).decode('utf-8'), object_pairs_hook=unique_object)
        if (not isinstance(manifest, dict) or set(manifest) != {'schema', 'files'}
                or type(manifest['schema']) is not int or manifest['schema'] != 1
                or not isinstance(manifest['files'], list)):
            raise PackageError('Unsupported manifest schema')
        declared, roles = set(), set()
        weight_bytes = 0
        for item in manifest['files']:
            if not isinstance(item, dict) or set(item) != {'path', 'roles', 'sha256'}:
                raise PackageError('Invalid manifest record')
            rel = item['path']; safe_parts(rel)
            name = f'{ROOT}/{rel}'
            if name == MANIFEST or name in declared or name not in files:
                raise PackageError('Duplicate, missing or self-referencing manifest file')
            declared.add(name)
            tags = item['roles']
            if (not isinstance(tags, list) or not tags or any(not isinstance(t, str) or t not in ALLOWED for t in tags)
                    or len(set(tags)) != len(tags)):
                raise PackageError('Unknown or duplicate file role')
            roles.update(tags)
            # Model assets are not stock game resources and cannot be shipped.
            digest = item['sha256']
            if not isinstance(digest, str) or not re.fullmatch(r'[0-9a-f]{64}', digest):
                raise PackageError('Invalid SHA-256 declaration')
        if declared != set(files) - {MANIFEST}:
            raise PackageError('Unlisted payload file')
        if not REQUIRED <= roles:
            raise PackageError('Missing component roles: ' + ', '.join(sorted(REQUIRED - roles)))
        if weight_bytes >= WEIGHT_LIMIT:
            raise PackageError('Declared neural weights must be strictly below 1 GB')
        for item in manifest['files']:
            name = f"{ROOT}/{item['path']}"
            digest = hashlib.sha256(); count = 0
            with z.open(files[name]) as source:
                while chunk := source.read(1024 * 1024):
                    if count == 0 and chunk[:2] == b'MZ':
                        raise PackageError('Executable bytes disguised as data are forbidden')
                    count += len(chunk)
                    if count > files[name].file_size:
                        raise PackageError('Expanded payload exceeds declared size')
                    digest.update(chunk)
            if count != files[name].file_size or digest.hexdigest() != item['sha256']:
                raise PackageError(f'Payload integrity mismatch: {item["path"]}')
        return {'payload_files': len(declared), 'declared_weight_bytes': weight_bytes,
                'uncompressed_bytes': total, 'zip_bytes': z.fp.seek(0, 2)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('zip')
    args = parser.parse_args()
    try:
        result = check_package(args.zip)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile, NotImplementedError) as exc:
        print(f'BLOCKED: {exc}')
        return 2
    print(json.dumps(result, sort_keys=True))
    print('STRUCTURE ONLY: native activation, component authenticity, dependency closure and offline gameplay require separate evidence.')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
