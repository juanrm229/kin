"""Render casing SIMAK: STL ke hardware/stl dan gambar ke docs/gambar.

Butuh OpenSCAD 2021.01 atau lebih baru dan Pillow.
    python hardware/render.py [path/ke/openscad]
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))
SCAD = os.path.join(HERE, "simak.scad")
STL = os.path.join(HERE, "stl")
OUT = os.path.join(os.path.dirname(HERE), "docs", "gambar")
OPENSCAD = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("OPENSCAD", "openscad")

PARTS = ["front", "cover", "cap", "coupon"]
VIEWS = [  # (nama, part, mata kamera, kanvas)
    ("depan", "assembly", (0, -70, -230), (900, 620)),
    ("dalam", "inside", (0, -50, 170), (900, 620)),
    ("urai", "exploded", (-130, -170, 180), (900, 900)),
]


def crop(img, pad=60):
    bg = Image.new(img.mode, img.size, img.getpixel((0, 0)))
    box = ImageChops.difference(img, bg).getbbox()
    l, t, r, b = box
    return img.crop((max(l - pad, 0), max(t - pad, 0), min(r + pad, img.width), min(b + pad, img.height)))


def main():
    os.makedirs(STL, exist_ok=True)
    os.makedirs(OUT, exist_ok=True)
    for p in PARTS:
        subprocess.run([OPENSCAD, "-q", "-D", f'part="{p}"', "-o", os.path.join(STL, f"simak_{p}.stl"), SCAD], check=True)
        print("stl", p)
    tmp = tempfile.mkdtemp()
    for name, part, eye, (cw, ch) in VIEWS:
        raw = os.path.join(tmp, f"{name}.png")
        subprocess.run([OPENSCAD, "-q", "-D", f'part="{part}"', "--imgsize=2400,2400",
                        f"--camera={eye[0]},{eye[1]},{eye[2]},0,0,6", "--viewall", "--autocenter",
                        "--colorscheme=Tomorrow", "--projection=p", "-o", raw, SCAD], check=True)
        img = crop(Image.open(raw).convert("RGB"))
        if eye[2] < 0:   # dilihat dari muka depan: vektor atas +Z OpenSCAD membaliknya
            img = img.rotate(180)
        img.thumbnail((cw, ch), Image.LANCZOS)
        sheet = Image.new("RGB", (cw, ch), img.getpixel((0, 0)))
        sheet.paste(img, ((cw - img.width) // 2, (ch - img.height) // 2))
        sheet.save(os.path.join(OUT, f"simak-{name}.png"), optimize=True)
        print("gambar", name)


if __name__ == "__main__":
    main()
