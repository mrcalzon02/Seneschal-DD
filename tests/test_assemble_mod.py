import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import assemble_mod as a, package_mod as p


class AssemblyTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.stage = self.root / 'staging'
        self.stage.mkdir()
        self.lock = self.root / 'components.json'
        self.output = self.root / 'Seneschal.candidate.zip'
        # Deliberately synthetic bytes; these are not a runtime or model.
        self.rows = []
        for name, roles in [('project.xml', ['game_metadata']),
                            ('effects/seneschal.effects.darkest', ['content']),
                            ('localization/seneschal.string_table.xml', ['localization']),
                            ('preview_icon.png', ['assets']), ('LICENSE.txt', ['licenses'])]:
            file = self.stage / name
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_bytes(name.encode())
            self.rows.append({'path': name, 'roles': roles, 'sha256': hashlib.sha256(file.read_bytes()).hexdigest()})
        self.save_lock()

    def save_lock(self):
        self.lock.write_text(json.dumps({'schema': 1, 'files': self.rows}), encoding='utf-8')

    def assemble(self):
        return a.assemble(self.stage, self.lock, self.output)

    def blocked(self, pattern):
        with self.assertRaisesRegex(p.PackageError, pattern):
            self.assemble()
        self.assertFalse(self.output.exists())
        self.assertFalse(list(self.root.glob('.sen-candidate-*')))

    def test_reproducible(self):
        result = self.assemble()
        before = self.output.read_bytes()
        self.output.unlink()
        self.rows.reverse()
        for row in self.rows:
            row['roles'].reverse()
        self.save_lock()
        self.assertEqual(self.assemble(), result)
        self.assertEqual(self.output.read_bytes(), before)
        self.assertEqual(p.check_package(self.output), result)

    def test_no_overwrite(self):
        self.output.write_bytes(b'prior')
        with self.assertRaisesRegex(p.PackageError, 'already exists'):
            self.assemble()
        self.assertEqual(self.output.read_bytes(), b'prior')

    def test_missing_component(self):
        (self.stage / 'effects/seneschal.effects.darkest').unlink()
        self.blocked('Missing staged')

    def test_changed_component(self):
        (self.stage / 'effects/seneschal.effects.darkest').write_bytes(b'changed')
        self.blocked('hash mismatch')

    def test_unlisted(self):
        (self.stage / 'notes.txt').write_bytes(b'x')
        self.blocked('Unlisted staged')

    def test_invalid_roles(self):
        self.rows[0]['roles'] = ['assets']
        self.save_lock()
        self.blocked('Missing component roles')

    def test_symlink(self):
        path = self.stage / 'project.xml'
        path.unlink()
        path.symlink_to(self.lock)
        self.blocked('Non-regular')

    def test_bad_path(self):
        self.rows[0]['path'] = '../outside'
        self.save_lock()
        self.blocked('Unsafe')

    def test_runtime_library_rejected(self):
        path = self.stage / 'runtime.dll'
        path.write_bytes(b'not permitted')
        self.rows.append({'path': 'runtime.dll', 'roles': ['content'], 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
        self.save_lock()
        self.blocked('forbidden')

    def test_release_name_refused(self):
        self.output = self.root / 'Seneschal.zip'
        self.blocked('candidate.zip')

    def test_publish_race(self):
        def race(source, target):
            Path(target).write_bytes(b'other build')
            raise FileExistsError('racing publisher')
        with patch.object(a.os, 'link', side_effect=race):
            with self.assertRaises(FileExistsError):
                self.assemble()
        self.assertEqual(self.output.read_bytes(), b'other build')
        self.assertFalse(list(self.root.glob('.sen-candidate-*')))


if __name__ == '__main__':
    unittest.main()
