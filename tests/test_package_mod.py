import hashlib
import json
import stat
import tempfile
import unittest
import warnings
import zipfile
from pathlib import Path
from unittest.mock import patch

from tools import package_mod as p


class PackageTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / 'fixture.zip'
        # Synthetic payloads deliberately are not game binaries or neural weights.
        self.payload = {'project.xml': (b'metadata', ['game_metadata']),
                        'native/runtime.dll': (b'fixture', ['runtime', 'bridge', 'inference', 'memory', 'skills', 'ui']),
                        'models/policy.bin': (b'weights', ['weights']),
                        'models/tokenizer.json': (b'tokenizer', ['tokenizer']),
                        'LICENSE.txt': (b'license', ['licenses'])}

    def build(self, change=lambda m: None, extra=(), corrupt=None):
        manifest = {'schema': 1, 'files': [
            {'path': name, 'roles': roles, 'sha256': hashlib.sha256(data).hexdigest()}
            for name, (data, roles) in self.payload.items()]}
        change(manifest)
        with zipfile.ZipFile(self.path, 'w', zipfile.ZIP_DEFLATED) as z:
            for name, (data, _) in self.payload.items():
                z.writestr('Seneschal/' + name, b'changed' if name == corrupt else data)
            z.writestr(p.MANIFEST, json.dumps(manifest))
            for name, data in extra:
                z.writestr(name, data)
        return self.path

    def rejects(self, pattern, **kwargs):
        with self.assertRaisesRegex(p.PackageError, pattern):
            p.check_package(self.build(**kwargs))

    def test_valid_layout(self):
        result = p.check_package(self.build())
        self.assertEqual(result['payload_files'], 5)
        self.assertEqual(result['declared_weight_bytes'], 7)
        self.assertEqual(result['zip_bytes'], self.path.stat().st_size)

    def test_extra_root(self):
        self.rejects('one Seneschal', extra=[('Other/x', b'x')])

    def test_traversal(self):
        self.rejects('Unsafe', extra=[('Seneschal/../escape', b'x')])

    def test_case_collision(self):
        self.rejects('Case-colliding', extra=[('Seneschal/Models/x', b'x')])

    def test_unlisted_file(self):
        self.rejects('Unlisted', extra=[('Seneschal/extra.txt', b'x')])

    def test_installer(self):
        self.rejects('forbidden', extra=[('Seneschal/setup.exe', b'x')])

    def test_symlink(self):
        info = zipfile.ZipInfo('Seneschal/link'); info.create_system = 3
        info.external_attr = (stat.S_IFLNK | 0o777) << 16
        self.rejects('Non-regular', extra=[(info, b'target')])

    def test_missing_role(self):
        self.payload.pop('models/tokenizer.json')
        self.rejects('Missing component roles')

    def test_wrong_hash(self):
        self.rejects('integrity mismatch', corrupt='models/policy.bin')

    def test_weight_boundary(self):
        with patch.object(p, 'WEIGHT_LIMIT', 7):
            self.rejects('strictly below')
        with patch.object(p, 'WEIGHT_LIMIT', 8):
            self.assertEqual(p.check_package(self.build())['declared_weight_bytes'], 7)

    def test_multiple_weight_files_counted(self):
        self.payload['models/extra.bin'] = (b'123', ['weights'])
        with patch.object(p, 'WEIGHT_LIMIT', 10):
            self.rejects('strictly below')

    def test_duplicate_member(self):
        with warnings.catch_warnings():
            warnings.simplefilter('ignore', UserWarning)
            self.rejects('Duplicate archive path', extra=[('Seneschal/project.xml', b'x')])

    def test_reserved_windows_name(self):
        self.rejects('Unsafe', extra=[('Seneschal/CON.txt', b'x')])

    def test_manifest_missing_file(self):
        self.rejects('Unlisted', change=lambda m: m['files'].pop())

    def test_unknown_role(self):
        self.rejects('Unknown', change=lambda m: m['files'][0]['roles'].append('downloader'))

    def test_file_parent(self):
        self.rejects('parent directory', extra=[('Seneschal/project.xml/extra', b'x')])


if __name__ == '__main__':
    unittest.main()
