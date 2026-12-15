"""Build a disposable stock-mod-menu smoke ZIP, not a Seneschal player release."""
import argparse
import binascii
from pathlib import Path
import struct
import zipfile
import zlib

ROOT = "Seneschal-Load-Probe"
TITLE = "Seneschal Load Probe - Menu Test Only"
PROJECT = f"""<?xml version="1.0" encoding="utf-8"?>
<project>
  <PreviewIconFile>preview_icon.png</PreviewIconFile>
  <ModDataPath>.</ModDataPath>
  <Title>{TITLE}</Title>
  <Language>english</Language>
  <ItemDescriptionShort>Checks whether the stock menu lists a local mod.</ItemDescriptionShort>
  <ItemDescription>No game rules, DLLs, inference, or saved data changes.</ItemDescription>
  <Visibility>private</Visibility>
  <UploadMode>dont_submit</UploadMode>
  <VersionMajor>0</VersionMajor>
  <VersionMinor>1</VersionMinor>
  <TargetBuild>0</TargetBuild>
  <Tags />
</project>
""".encode()


def chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data
            + struct.pack(">I", binascii.crc32(kind + data) & 0xffffffff))


def icon():
    """Original 128x128 marker: green cross on a charcoal field."""
    size = 128
    rows = []
    for y in range(size):
        row = bytearray([0])
        for x in range(size):
            lit = (52 <= x < 76 and 26 <= y < 102 or 26 <= x < 102 and 52 <= y < 76)
            row.extend((92, 214, 146) if lit else (24, 31, 36))
        rows.append(row)
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(rows)))
            + chunk(b"IEND", b""))


def build(output):
    if not output.name.endswith(".probe.zip"):
        raise ValueError("Use an output filename ending in .probe.zip")
    with zipfile.ZipFile(output, "x", compression=zipfile.ZIP_STORED) as zip_file:
        zip_file.writestr(zipfile.ZipInfo(f"{ROOT}/project.xml"), PROJECT)
        zip_file.writestr(zipfile.ZipInfo(f"{ROOT}/preview_icon.png"), icon())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build(parser.parse_args().output)
