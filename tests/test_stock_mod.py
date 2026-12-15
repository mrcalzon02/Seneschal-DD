import tempfile
import unittest
import zipfile
from pathlib import Path
from tools.build_stock_mod import build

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
