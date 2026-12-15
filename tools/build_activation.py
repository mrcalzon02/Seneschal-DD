"""Build the stock-game discovery test, not an autonomous release.
No scripts, executable or model are claimed as player payload. No overwrite.
"""
import argparse
import hashlib
import json
import struct
import xml.etree.ElementTree as ET
import zipfile
import zlib
from pathlib import Path

from tools.game_baseline import locate_game, regular

ROOT = 'Seneschal'
TITLE = 'Seneschal - activation test (no AI)'


def icon():
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    rows = bytearray()
    for y in range(128):
        rows.append(0)
        for x in range(128):
            color = (21, 17, 18)
            if 5 <= x < 123 and 5 <= y < 123 and min(x-5,122-x,y-5,122-y) < 3:
                color = (153, 115, 61)
            if 31 <= x <= 96 and 29 <= y <= 98 and (y < 41 or 57 <= y < 69 or y > 86 or (x < 43 and y < 69) or (x > 84 and y >= 57)):
                color = (178, 45, 42)
            rows.extend(color)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB',128,128,8,2,0,0,0)) + chunk(b'IDAT',zlib.compress(rows,9)) + chunk(b'IEND',b'')


def payload(mod_path='.'):
    project = ET.Element('project')
    for k,v in [('PreviewIconFile','preview_icon.png'),('ItemDescriptionShort','Stock mod discovery test. Autonomous runtime is not active.'),('ModDataPath',str(mod_path)),('Title',TITLE),('Language','english'),('UpdateDetails','Development activation test only.'),('Visibility','private'),('UploadMode','dont_submit'),('VersionMajor','0'),('VersionMinor','25'),('TargetBuild','0'),('ItemDescription','Seneschal activation test. No gameplay changes, native activation or autonomous play.')]:
        ET.SubElement(project,k).text=v
    ET.SubElement(ET.SubElement(project,'Tags'),'Tags').text='Utilities'
    ET.indent(project)
    files = {'project.xml':ET.tostring(project,encoding='utf-8',xml_declaration=True)+b'\n','preview_icon.png':icon()}
    files['modfiles.txt'] = ''.join(f'{name} {len(data)}\n' for name,data in sorted(files.items())).encode('ascii')
    return files


def build(output):
    output=Path(output)
    if not output.name.endswith('.activation-test.zip'):
        raise ValueError('Use .activation-test.zip to distinguish this from a release')
    with output.open('xb') as stream:
        try:
            with zipfile.ZipFile(stream,'w',zipfile.ZIP_STORED) as z:
                for name,data in sorted(payload().items()):
                    z.writestr(zipfile.ZipInfo(ROOT+'/'+name,(1980,1,1,0,0,0)),data)
        except Exception:
            stream.close();output.unlink(missing_ok=True);raise
    return hashlib.sha256(output.read_bytes()).hexdigest()


def install(roots):
    game, flags, build_id=locate_game(roots)
    if not int(flags)&4:
        raise ValueError('Steam installation incomplete')
    mods=game/'mods'
    if not mods.exists():
        mods.mkdir()
    if not regular(mods,True):
        raise ValueError('Invalid or linked mods directory')
    target=mods/ROOT
    # Never overwrite or remove an existing mod. Only these known files are created.
    target.mkdir(exist_ok=False)
    files=payload(target)
    written=[]
    try:
        for name,data in files.items():
            with (target/name).open('xb') as stream:
                written.append(target/name);stream.write(data)
    except Exception:
        for path in written:
            path.unlink(missing_ok=True)
        target.rmdir();raise
    return {'build_id':build_id,'test_only':True,'folder':str(target),'files':{n:hashlib.sha256(d).hexdigest() for n,d in files.items()},'autonomous':False}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest='mode',required=True)
    sub.add_parser('zip').add_argument('output')
    sub.add_parser('install').add_argument('steam_roots',nargs='+')
    args=parser.parse_args()
    if args.mode=='zip':
        print(json.dumps({'sha256':build(args.output),'test_only':True}))
    else:
        print(json.dumps(install(args.steam_roots),sort_keys=True))
    return 0


if __name__=='__main__':
    raise SystemExit(main())
