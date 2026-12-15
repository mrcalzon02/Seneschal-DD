"""Build and validate a data-only stock preview, never a release or installer."""
import argparse
import hashlib
import stat
import zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
from tools.build_activation import icon

SOURCE = Path(__file__).resolve().parents[1] / 'mod' / 'Seneschal'
FILES = ('project.xml', 'localization/seneschal.string_table.xml')
MAX_XML = 64 * 1024
ROOT = 'Seneschal/'
EXPECTED = frozenset((*FILES, 'preview_icon.png', 'modfiles.txt'))

def exact_directory(path, expected):
    if path.is_symlink() or not path.is_dir():
        raise ValueError('Not a regular source directory')
    # Stop at the first unknown entry; no recursive inventory or unbounded scan.
    seen = set()
    for entry in path.iterdir():
        if entry.name not in expected or entry.is_symlink():
            raise ValueError('Unexpected or linked source entry: ' + entry.name)
        seen.add(entry.name)
    if seen != set(expected):
        raise ValueError('Missing stock source entry')

def read_xml(path):
    if not stat.S_ISREG(path.lstat().st_mode) or path.is_symlink():
        raise ValueError('Nonregular XML source')
    with path.open('rb') as stream:
        data = stream.read(MAX_XML + 1)
    if not data or len(data) > MAX_XML:
        raise ValueError('Stock XML exceeds size budget')
    return data

def parse_xml(data):
    if not data or len(data) > MAX_XML:
        raise ValueError('Stock XML exceeds size budget')
    # UTF-8 only; no entities, external references or declaration expansion.
    text = data.decode('utf-8')
    if '<!DOCTYPE' in text.upper() or '<!ENTITY' in text.upper():
        raise ValueError('XML declarations/entities forbidden')
    return ET.fromstring(text)

def listing(data):
    return ''.join(f'{name} {len(value)}\n' for name, value in sorted(data.items())).encode('ascii')

def validate_payload(data):
    if set(data) != EXPECTED:
        raise ValueError('Unexpected stock payload')
    project = parse_xml(data['project.xml'])
    required = {'PreviewIconFile': 'preview_icon.png', 'ModDataPath': '.',
                'UploadMode': 'dont_submit', 'Visibility': 'private',
                'Title': 'Seneschal', 'Language': 'english'}
    fields = {'PreviewIconFile', 'ItemDescriptionShort', 'ModDataPath', 'Title',
              'Language', 'UpdateDetails', 'Visibility', 'UploadMode',
              'VersionMajor', 'VersionMinor', 'TargetBuild', 'Tags', 'ItemDescription'}
    if (project.tag != 'project' or project.attrib or len(project) != len(fields)
            or {e.tag for e in project} != fields
            or any(project.findtext(k) != v for k, v in required.items())
            or any(e.attrib or len(e) for e in project if e.tag != 'Tags')):
        raise ValueError('Unexpected project metadata or activation setting')
    tags = project.find('Tags')
    if tags.attrib or len(tags) != 1 or tags[0].tag != 'Tags' or tags[0].attrib or len(tags[0]) or tags[0].text != 'Utilities':
        raise ValueError('Unexpected project tags')
    root = parse_xml(data[FILES[1]])
    if root.tag != 'root' or root.attrib or len(root) != 1:
        raise ValueError('Unexpected localization root')
    lang = root[0]
    if lang.tag != 'language' or lang.attrib != {'id': 'english'} or not 1 <= len(lang) <= 128:
        raise ValueError('Unexpected localization language or count')
    ids = set()
    for e in lang:
        if (e.tag != 'entry' or set(e.attrib) != {'id'} or len(e)
                or not e.attrib['id'].startswith('seneschal_advice_')
                or e.attrib['id'] in ids or not e.text or len(e.text) > 1024):
            raise ValueError('Unexpected localization entry')
        ids.add(e.attrib['id'])
    if data['preview_icon.png'] != icon():
        raise ValueError('Unexpected preview icon')
    if data['modfiles.txt'] != listing({k:v for k,v in data.items() if k != 'modfiles.txt'}):
        raise ValueError('Incorrect mod file listing')

def verify(path):
    with zipfile.ZipFile(path) as archive:
        entries = archive.infolist()
        if len(entries) != len(EXPECTED) or {e.filename for e in entries} != {ROOT+n for n in EXPECTED}:
            raise ValueError('Non-stock or duplicate archive entry')
        data = {}
        for entry in entries:
            if (entry.orig_filename != entry.filename or entry.flag_bits & 1
                    or entry.compress_type != zipfile.ZIP_STORED
                    or not 0 < entry.file_size <= MAX_XML
                    or entry.compress_size != entry.file_size
                    or stat.S_IFMT(entry.external_attr >> 16) not in (0, stat.S_IFREG)):
                raise ValueError('Non-stock archive format or oversized entry')
            data[entry.filename.removeprefix(ROOT)] = archive.read(entry)
        validate_payload(data)
    return True

def build(output):
    output = Path(output)
    if not output.name.endswith('.stock-preview.zip'):
        raise ValueError('Expected .stock-preview.zip; not a release')
    exact_directory(SOURCE, {'project.xml', 'localization'})
    exact_directory(SOURCE / 'localization', {'seneschal.string_table.xml'})
    data = {name: read_xml(SOURCE / name) for name in FILES}
    data['preview_icon.png'] = icon()
    data['modfiles.txt'] = listing(data)
    validate_payload(data)
    with output.open('xb') as stream:
        try:
            with zipfile.ZipFile(stream, 'w', zipfile.ZIP_STORED) as archive:
                for name, value in sorted(data.items()):
                    archive.writestr(zipfile.ZipInfo(ROOT + name, (1980,1,1,0,0,0)), value)
            stream.flush()
            verify(output)
        except Exception:
            stream.close()
            output.unlink(missing_ok=True)
            raise
    return hashlib.sha256(output.read_bytes()).hexdigest()

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output')
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    print(verify(args.output) if args.verify else build(args.output))
