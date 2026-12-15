import tempfile
import unittest
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile
from tools import build_load_probe as probe


class LoadProbeTest(unittest.TestCase):
    def test_exact_inert_single_folder(self):
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "seneschal.probe.zip"
            probe.build(path)
            with zipfile.ZipFile(path) as z:
                self.assertEqual(set(z.namelist()), {
                    f"{probe.ROOT}/project.xml", f"{probe.ROOT}/preview_icon.png"})
                self.assertIsNone(z.testzip())
                project = ET.fromstring(z.read(f"{probe.ROOT}/project.xml"))
                self.assertEqual(project.findtext("Title"), probe.TITLE)
                self.assertEqual(project.findtext("UploadMode"), "dont_submit")
                self.assertEqual(project.findtext("Visibility"), "private")
                self.assertTrue(z.read(f"{probe.ROOT}/preview_icon.png").startswith(b"\x89PNG"))

    def test_repeatable_and_never_overwrites(self):
        with tempfile.TemporaryDirectory() as work:
            a, b = (Path(work) / (n + ".probe.zip") for n in ("a", "b"))
            probe.build(a)
            probe.build(b)
            self.assertEqual(a.read_bytes(), b.read_bytes())
            with self.assertRaises(FileExistsError):
                probe.build(a)
            with self.assertRaises(ValueError):
                probe.build(Path(work) / "release.zip")
