"""Developer-only ZIP of stock Darkest Dungeon metadata and localization source.
No process launch, game directory access, DLL, model, runtime or executable.
The authored localization entries are not bound to game events or compiled yet.
"""
import argparse
import hashlib
import zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
from tools.build_activation import icon

SOURCE = Path(__file__).resolve().parents[1] / 'mod' / 'Seneschal'
FILES = ('project.xml', 'localization/seneschal.string_table.xml')

def build(output):
    output = Path(output)
    if not output.name.endswith('.stock-preview.zip'):
        raise ValueError('Expected .stock-preview.zip; not a release')
    data = {name: (SOURCE / name).read_bytes() for name in FILES}
    ET.fromstring(data['project.xml'])
    root = ET.fromstring(data[FILES[1]])
    entries = root.findall('./language/entry')
    if not entries or len({e.attrib['id'] for e in entries}) != len(entries):
        raise ValueError('Missing or duplicate string entries')
    data['preview_icon.png'] = icon()
    data['modfiles.txt'] = ''.join(f'{name} {len(value)}\n' for name, value in sorted(data.items())).encode('ascii')
    with output.open('xb') as stream:
        try:
            with zipfile.ZipFile(stream, 'w', zipfile.ZIP_STORED) as archive:
                for name, value in sorted(data.items()):
                    archive.writestr(zipfile.ZipInfo('Seneschal/' + name, (1980,1,1,0,0,0)), value)
        except Exception:
            stream.close()
            output.unlink(missing_ok=True)
            raise
    return hashlib.sha256(output.read_bytes()).hexdigest()

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output')
    print(build(parser.parse_args().output))
