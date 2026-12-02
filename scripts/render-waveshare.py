"""Render the KIN Kartu Waveshare case: STLs in hardware/case/stl and the pictures in docs/gambar.

Needs OpenSCAD 2021.01 or newer and Pillow.
    python scripts/render-waveshare.py [path/to/openscad]
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCAD = os.path.join(ROOT, "hardware", "case", "kin_waveshare.scad")
STL = os.path.join(ROOT, "hardware", "case", "stl")
OPENSCAD = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("OPENSCAD", "openscad")

PARTS = ["front", "cover", "buttons", "coupon"]
VIEWS = [  # (name, part, camera eye, canvas)
    ("depan", "assembly", (0, -60, -220), (900, 650)),
    ("belakang", "assembly", (0, -60, 220), (900, 650)),
    ("dalam", "inside", (0, -40, 160), (900, 650)),
    ("urai", "exploded", (-120, -160, 170), (900, 900)),
]


def crop(img, pad=60):
    bg = Image.new(img.mode, img.size, img.getpixel((0, 0)))
    l, t, r, b = ImageChops.difference(img, bg).getbbox()
    return img.crop((max(l - pad, 0), max(t - pad, 0), min(r + pad, img.width), min(b + pad, img.height)))


def main():
    for p in PARTS:
        out = os.path.join(STL, f"kin_waveshare_{p}.stl")
        subprocess.run([OPENSCAD, "-q", "-D", f'part="{p}"', "-o", out, SCAD], check=True)
        print("stl", p)
    tmp = tempfile.mkdtemp()
    for name, part, eye, (cw, ch) in VIEWS:
        raw = os.path.join(tmp, f"{name}.png")
        subprocess.run([OPENSCAD, "-q", "-D", f'part="{part}"', "--imgsize=2400,2400",
                        f"--camera={eye[0]},{eye[1]},{eye[2]},0,0,6", "--viewall", "--autocenter",
                        "--colorscheme=Tomorrow", "--projection=p", "-o", raw, SCAD], check=True)
        img = crop(Image.open(raw).convert("RGB"))
        if eye[2] < 0:   # seen from the front face: OpenSCAD's +Z up vector turns it upside down
            img = img.rotate(180)
        img.thumbnail((cw, ch), Image.LANCZOS)
        sheet = Image.new("RGB", (cw, ch), img.getpixel((0, 0)))
        sheet.paste(img, ((cw - img.width) // 2, (ch - img.height) // 2))
        sheet.save(os.path.join(ROOT, "docs", "gambar", f"waveshare-{name}.png"), optimize=True)
        print("gambar", name)


if __name__ == "__main__":
    main()
