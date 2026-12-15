import tempfile
import unittest
from pathlib import Path
from tools.game_baseline import inventory


class BaselineTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.steam = self.root / 'Steam'
        self.lib = self.root / 'Library'
        self.game = self.lib / 'steamapps/common/Darkest Dungeon'
        self.manifest = self.lib / 'steamapps/appmanifest_262060.acf'
        self.write(self.steam / 'steamapps/libraryfolders.vdf', '"path" "' + str(self.lib).replace('\\', '\\\\') + '"\n')
        self.data = '"appid" "262060"\n"installdir" "Darkest Dungeon"\n"StateFlags" "4"\n"buildid" "123"\n'
        self.write(self.manifest, self.data)
        self.write(self.game / '_windows/Darkest.exe', 'fixture')
        self.write(self.game / 'heroes/test/test.info.darkest', 'fixture')
        self.write(self.game / 'localization/test.loc2', 'fixture')
        self.write(self.game / 'mods/disabled/heroes/test.info.darkest', 'ignored')

    def write(self, path, data):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(data, encoding='utf-8')

    def test_library_inventory(self):
        result = inventory([self.steam])
        self.assertTrue(result['baseline_present'])
        self.assertTrue(result['installation_indicated'])
        self.assertEqual(result['build_id'], '123')
        self.assertEqual(result['content_counts']['hero_info'], 1)
        self.assertEqual(result['content_counts']['loc2'], 1)
        self.assertEqual(result['executables'][0]['path'], '_windows/Darkest.exe')
        self.assertFalse(result['stock_activation_verified'])

    def test_nested_windows_layout(self):
        (self.game / "_windows/Darkest.exe").unlink()
        self.write(self.game / "_windows/win32/Darkest.exe", "fixture")
        result = inventory([self.steam])
        self.assertTrue(result["baseline_present"])
        self.assertEqual(result["executables"][0]["path"], "_windows/win32/Darkest.exe")

    def test_missing_manifest(self):
        self.manifest.unlink()
        with self.assertRaisesRegex(ValueError, 'found 0'):
            inventory([self.steam])

    def test_bad_app(self):
        self.write(self.manifest, self.data.replace('262060', '1'))
        with self.assertRaisesRegex(ValueError, 'identity mismatch'):
            inventory([self.steam])

    def test_bad_directory(self):
        self.write(self.manifest, self.data.replace('Darkest Dungeon', '../escape'))
        with self.assertRaisesRegex(ValueError, 'Unsafe'):
            inventory([self.steam])

    def test_download_incomplete(self):
        self.write(self.manifest, self.data.replace('"4"', '"2"'))
        self.assertFalse(inventory([self.steam])['installation_indicated'])

    def test_no_executable(self):
        (self.game / '_windows/Darkest.exe').unlink()
        self.assertFalse(inventory([self.steam])['baseline_present'])

    def test_duplicate_install(self):
        second = self.steam / 'steamapps'
        self.write(second / self.manifest.name, self.data)
        (second / 'common/Darkest Dungeon').mkdir(parents=True)
        with self.assertRaisesRegex(ValueError, 'found 2'):
            inventory([self.steam])
