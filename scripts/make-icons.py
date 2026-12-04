#!/usr/bin/env python3
"""Generate the Windows (.ico) and macOS (.icns) app icons from resources/icons/app.svg.

    scripts/make-icons.py            # writes resources/icons/app.ico and app.icns

Needs rsvg-convert (librsvg). Both formats are written here (PNG entries only), so no
platform tool (iconutil, ImageMagick) is involved and the output is reproducible. Run it
again after changing app.svg and commit the results.
"""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SVG = ROOT / "resources/icons/app.svg"

# Windows: Explorer, the taskbar and the installer pick from these.
ICO_SIZES = [16, 20, 24, 32, 40, 48, 64, 96, 128, 256]
# macOS: OSType -> pixel size (the @2x types are the same images as the next size up).
ICNS_TYPES = [
    (b"icp4", 16), (b"icp5", 32), (b"ic11", 32), (b"ic12", 64),
    (b"ic07", 128), (b"ic13", 256), (b"ic08", 256), (b"ic14", 512),
    (b"ic09", 512), (b"ic10", 1024),
]


def render(size: int, tmp: Path) -> bytes:
    out = tmp / f"{size}.png"
    if not out.exists():
        subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size), "-o", str(out), str(SVG)],
                       check=True)
    return out.read_bytes()


def write_ico(path: Path, tmp: Path) -> None:
    images = [(size, render(size, tmp)) for size in ICO_SIZES]
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = len(header) + 16 * len(images)
    entries, data = b"", b""
    for size, png in images:
        dim = 0 if size >= 256 else size  # 0 means 256
        entries += struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(png), offset + len(data))
        data += png
    path.write_bytes(header + entries + data)


def write_icns(path: Path, tmp: Path) -> None:
    body = b"".join(ostype + struct.pack(">I", 8 + len(png)) + png
                    for ostype, png in ((t, render(s, tmp)) for t, s in ICNS_TYPES))
    path.write_bytes(b"icns" + struct.pack(">I", 8 + len(body)) + body)


def main() -> int:
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        write_ico(SVG.with_suffix(".ico"), tmp)
        write_icns(SVG.with_suffix(".icns"), tmp)
    print(f"wrote {SVG.with_suffix('.ico')} and {SVG.with_suffix('.icns')}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
