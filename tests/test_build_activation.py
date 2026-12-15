import tempfile
import unittest
import zipfile
import xml.etree.ElementTree as ET
from pathlib import Path
from tools import build_activation as b

class ActivationTests(unittest.TestCase):
    def test_package(self):
        with tempfile.TemporaryDirectory() as tmp:
            z=Path(tmp)/'Seneschal.activation-test.zip'
            digest=b.build(z)
            with zipfile.ZipFile(z) as archive:
                self.assertEqual(set(archive.namelist()),{'Seneschal/project.xml','Seneschal/preview_icon.png','Seneschal/modfiles.txt'})
                self.assertIn('no AI',ET.fromstring(archive.read('Seneschal/project.xml')).findtext('Title'))
                self.assertEqual(archive.read('Seneschal/preview_icon.png')[:8],b'\x89PNG\r\n\x1a\n')
                self.assertIsNone(archive.testzip())
            with self.assertRaises(FileExistsError):b.build(z)
            second=Path(tmp)/'second.activation-test.zip';self.assertEqual(b.build(second),digest)
    def test_install_refuses_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);apps=root/'steamapps';game=apps/'common/DarkestDungeon';game.mkdir(parents=True)
            (apps/'appmanifest_262060.acf').write_text('"appid" "262060"\n"installdir" "DarkestDungeon"\n"StateFlags" "4"\n"buildid" "123"\n')
            result=b.install([root]);self.assertFalse(result['autonomous']);target=game/'mods/Seneschal'
            before={p.name:p.read_bytes() for p in target.iterdir()}
            with self.assertRaises(FileExistsError):b.install([root])
            self.assertEqual(before,{p.name:p.read_bytes() for p in target.iterdir()})
            self.assertTrue(Path(ET.parse(target/'project.xml').findtext('ModDataPath')).samefile(target))
