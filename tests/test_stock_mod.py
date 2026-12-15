import tempfile
import unittest
import zipfile
from pathlib import Path
from tools.build_stock_mod import build, verify, SOURCE
from unittest.mock import patch
import shutil

class StockModTests(unittest.TestCase):
    def test_exact_payload(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            p = root / 'Seneschal.stock-preview.zip'
            digest = build(p)
            with zipfile.ZipFile(p) as z:
                expected = {'Seneschal/project.xml', 'Seneschal/preview_icon.png',
                    'Seneschal/modfiles.txt', 'Seneschal/localization/seneschal.string_table.xml'}
                self.assertEqual(set(z.namelist()), expected)
                self.assertIsNone(z.testzip())
                listing = dict(line.rsplit(' ',1) for line in z.read('Seneschal/modfiles.txt').decode().splitlines())
                self.assertEqual(set(listing), {n.removeprefix('Seneschal/') for n in expected if not n.endswith('/modfiles.txt')})
                for name, count in listing.items():
                    self.assertEqual(len(z.read('Seneschal/' + name)), int(count))
            self.assertEqual(build(root / 'other.stock-preview.zip'), digest)
            with self.assertRaises(FileExistsError):
                build(p)

    def test_reject_unexpected_sources(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / 'source'
            shutil.copytree(SOURCE, source)
            output = root / 'candidate.stock-preview.zip'
            with patch('tools.build_stock_mod.SOURCE', source):
                for name in ('runtime.dll', 'launcher.exe', 'unknown.txt'):
                    item = source / name
                    item.write_bytes(b'MZ')
                    with self.assertRaises(ValueError):
                        build(output)
                    self.assertFalse(output.exists())
                    item.unlink()
                item = source / 'localization' / 'unknown.xml'
                item.write_text('<root/>')
                with self.assertRaises(ValueError):
                    build(output)
                self.assertFalse(output.exists())

    def test_reject_tampered_archive(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / 'candidate.stock-preview.zip'
            build(output)
            self.assertTrue(verify(output))
            with zipfile.ZipFile(output, 'a') as z:
                z.writestr('Seneschal/runtime.dll', b'MZ')
            with self.assertRaises(ValueError):
                verify(output)

    def test_reject_activation_and_oversize(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / 'source'
            shutil.copytree(SOURCE, source)
            output = root / 'candidate.stock-preview.zip'
            project = source / 'project.xml'
            original = project.read_bytes()
            with patch('tools.build_stock_mod.SOURCE', source):
                for data in (original.replace(b'dont_submit', b'submit'),
                             original.replace(b'<ModDataPath>.</ModDataPath>', b'<ModDataPath>..</ModDataPath>'),
                             b'<!DOCTYPE project>' + original,
                             b'x' * 65537):
                    project.write_bytes(data)
                    with self.assertRaises(ValueError):
                        build(output)
                    self.assertFalse(output.exists())
