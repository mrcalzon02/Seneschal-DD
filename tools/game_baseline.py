"""Developer-only read-only Darkest Dungeon Steam installation inventory."""
import argparse
import hashlib
import json
import os
import re
import stat
from pathlib import Path

APP = '262060'
LIMIT = 100_000


def regular(path, directory=False):
    try:
        info = path.lstat()
    except FileNotFoundError:
        return False
    if getattr(info, 'st_file_attributes', 0) & 0x400:  # Windows reparse point
        return False
    return (stat.S_ISDIR if directory else stat.S_ISREG)(info.st_mode)


def text_file(path):
    if not regular(path) or path.stat().st_size > 2 * 1024**2:
        raise ValueError('Missing, linked or oversized Steam metadata')
    with path.open('rb') as stream:
        data = stream.read(2 * 1024**2 + 1)
    if len(data) > 2 * 1024**2:
        raise ValueError('Oversized Steam metadata')
    return data.decode('utf-8-sig')


def field(text, key):
    values = re.findall(r'^\s*"' + re.escape(key) + r'"\s+"([^"\r\n]*)"\s*$', text, re.M)
    if len(values) != 1:
        raise ValueError('Missing or ambiguous Steam field: ' + key)
    return values[0]


def locate_game(steam_roots):
    libraries = set()
    for supplied in steam_roots:
        root = Path(supplied)
        if not root.is_absolute() or not regular(root, True):
            continue
        libraries.add(root.resolve())
        vdf = root / 'steamapps' / 'libraryfolders.vdf'
        if regular(vdf):
            for raw in re.findall(r'^\s*"path"\s+"([^"\r\n]+)"\s*$', text_file(vdf), re.M):
                path = Path(raw.replace('\\\\', '\\'))
                if path.is_absolute() and not str(path).startswith(('\\\\', '//')) and regular(path, True):
                    libraries.add(path.resolve())
    matches = []
    for library in sorted(libraries):
        apps = library / 'steamapps'
        manifest = apps / ('appmanifest_' + APP + '.acf')
        if not regular(apps, True) or not regular(manifest):
            continue
        data = text_file(manifest)
        if field(data, 'appid') != APP:
            raise ValueError('Steam app identity mismatch')
        name = field(data, 'installdir')
        if name in {'.', '..'} or not name or any(c in name for c in '/\\:'):
            raise ValueError('Unsafe install directory')
        common = apps / 'common'
        game = common / name
        if not regular(common, True) or not regular(game, True):
            raise ValueError('Game directory missing or linked')
        matches.append((game, field(data, 'StateFlags'), field(data, 'buildid')))
    if len(matches) != 1:
        raise ValueError(f'Expected one Steam installation, found {len(matches)}')
    game, flags, build = matches[0]
    if not flags.isdecimal() or not build.isdecimal():
        raise ValueError('Invalid Steam state metadata')
    return game, flags, build


def inventory(steam_roots):
    game, flags, build = locate_game(steam_roots)
    # Installation metadata is evidence, not proof of a complete or clean game.
    executables = []
    windows = [p for p in game.iterdir() if p.name.lower().startswith('_windows') and regular(p, True)]
    directories = [game, *windows]
    for directory in windows:
        directories.extend(p for p in directory.iterdir() if p.name.lower() in {'win32', 'win64', 'x86', 'x64'} and regular(p, True))
    for directory in directories:
        exe = directory / 'Darkest.exe'
        if regular(exe):
            digest = hashlib.sha256()
            with exe.open('rb') as stream:
                while chunk := stream.read(1024 * 1024):
                    digest.update(chunk)
            executables.append({'path': exe.relative_to(game).as_posix(), 'bytes': exe.stat().st_size, 'sha256': digest.hexdigest()})
    counts = dict.fromkeys(('hero_info', 'effects', 'buffs', 'loc', 'loc2', 'xml_strings'), 0)
    visited = 0
    for folder in ('heroes', 'monsters', 'effects', 'shared', 'trinkets', 'items', 'campaign', 'localization'):
        start = game / folder
        if not regular(start, True):
            continue
        def fail(error):
            raise error
        for directory, dirs, files in os.walk(start, followlinks=False, onerror=fail):
            visited += len(dirs) + len(files)
            if visited > LIMIT:
                raise ValueError('Content inventory limit exceeded')
            dirs[:] = [d for d in dirs if regular(Path(directory) / d, True)]
            for file in files:
                if not regular(Path(directory) / file):
                    continue
                for suffix, key in (('.info.darkest', 'hero_info'), ('.effects.darkest', 'effects'), ('.buffs.json', 'buffs'), ('.loc', 'loc'), ('.loc2', 'loc2'), ('.string_table.xml', 'xml_strings')):
                    if file.endswith(suffix):
                        counts[key] += 1
                        break
    return {'schema': 1, 'app_id': APP, 'build_id': build, 'state_flags': int(flags),
            'executables': sorted(executables, key=lambda x: x['path']), 'content_counts': counts,
            'visited': visited, 'installation_indicated': bool(int(flags) & 4),
            'baseline_present': bool(executables and counts['hero_info']),
            'live_launch_verified': False, 'stock_activation_verified': False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('steam_roots', nargs='+')
    args = parser.parse_args()
    try:
        result = inventory(args.steam_roots)
    except (OSError, ValueError) as exc:
        print(json.dumps({'error': str(exc)}))
        return 2
    print(json.dumps(result, sort_keys=True))
    return 0 if result['baseline_present'] and result['installation_indicated'] else 3


if __name__ == '__main__':
    raise SystemExit(main())
