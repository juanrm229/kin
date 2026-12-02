"""Render the KIN Kartu build steps for docs/15-rakit-kartu.md.

Needs OpenSCAD 2021.01 or newer and Pillow. Writes docs/gambar/rakit-kartu/langkah-*.png and the
docs/gambar/kartu-*.png overview renders used by docs/13-edisi-kartu.md.
    python scripts/render-langkah-kartu.py [path/to/openscad]
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCAD = os.path.join(ROOT, "hardware", "case", "kin_kartu.scad")
OUT = os.path.join(ROOT, "docs", "gambar", "rakit-kartu")
OPENSCAD = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("OPENSCAD", "openscad")

# colours match the preview modules in kin_kartu.scad
LEGEND = {
    "case": ("#e8e6df", "baki depan"),
    "cap": ("#555555", "tutup tombol"),
    "tact": ("#333333", "tactile 6x6x4,3"),
    "epd": ("#e6e6e6", "e-paper (kaca menghadap jendela)"),
    "esp": ("#222222", "ESP32-C3 SuperMini, USB-C ke atas"),
    "tp": ("#3366cc", "TP4056"),
    "rtc": ("#22aa66", "PCF8563"),
    "acc": ("#aa3333", "ADXL345"),
    "sw": ("#999999", "sakelar geser"),
    "bat": ("#cc8844", "LiPo 502030"),
    "res": ("#e9d8a6", "pull-up 100 kΩ, rebah di samping soket"),
    "small": ("#e9d8a6", "komponen kecil di zona Z1–Z4"),
    "cover": ("#cfcabe", "tutup baki 0,8 mm"),
    "sleeve": ("#d9d6cc", "slot kartu"),
    "screw": ("#888888", "sekrup M2x8"),
}
STEPS = [
    (1, "Baki kosong, dilihat dari belakang", ["case"], (0, -70, 200)),
    (2, "Tombol: tutup tombol dulu, lalu tactile", ["cap", "tact", "res"], (0, -70, 200)),
    (3, "E-paper masuk di antara dua rel", ["epd"], (0, -70, 200)),
    (4, "Modul ditempel dengan double tape", ["esp", "tp", "rtc", "acc", "sw", "small"], (0, -70, 200)),
    (5, "Baterai terakhir, tidak di atas modul", ["bat"], (0, -70, 200)),
    (6, "Tutup baki di ceruknya, bantalannya menahan tombol", ["cover"], (0, -70, 200)),
    (7, "Slot kartu dan dua sekrup", ["sleeve", "screw"], (-60, -90, 170)),
]


def font(size, bold=False):
    for name in (["arialbd.ttf", "DejaVuSans-Bold.ttf"] if bold else ["arial.ttf", "DejaVuSans.ttf"]):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def crop(img, pad=30):
    bg = Image.new(img.mode, img.size, img.getpixel((0, 0)))
    box = ImageChops.difference(img, bg).getbbox()
    l, t, r, b = box
    return img.crop((max(l - pad, 0), max(t - pad, 0), min(r + pad, img.width), min(b + pad, img.height)))


OVERVIEW = [  # docs/gambar/kartu-*.png for docs/13-edisi-kartu.md: (name, part, camera eye, canvas)
    ("depan", "assembly", (0, -60, -220), (900, 700)),
    ("belakang", "assembly", (0, -60, 220), (900, 700)),
    ("dalam", "inside", (0, -20, 220), (900, 700)),
    ("urai", "exploded", (-120, -160, 170), (900, 900)),
]


def render_overview(tmp):
    for name, part, eye, (cw, ch) in OVERVIEW:
        raw = os.path.join(tmp, f"o-{name}.png")
        cam = f"{eye[0]},{eye[1]},{eye[2]},0,0,6"
        subprocess.run([OPENSCAD, "-q", "-D", f'part="{part}"', "--imgsize=2400,2400", f"--camera={cam}", "--viewall",
                        "--autocenter", "--colorscheme=Tomorrow", "--projection=p", "-o", raw, SCAD], check=True)
        img = crop(Image.open(raw).convert("RGB"), pad=60)
        if eye[2] < 0:   # seen from the front face: OpenSCAD's +Z up vector turns it upside down
            img = img.rotate(180)
        img.thumbnail((cw, ch), Image.LANCZOS)
        sheet = Image.new("RGB", (cw, ch), img.getpixel((0, 0)))
        sheet.paste(img, ((cw - img.width) // 2, (ch - img.height) // 2))
        sheet.save(os.path.join(ROOT, "docs", "gambar", f"kartu-{name}.png"), optimize=True)
        print("kartu", name)


def main():
    os.makedirs(OUT, exist_ok=True)
    tmp = tempfile.mkdtemp()
    render_overview(tmp)
    for n, title, keys, eye in STEPS:
        raw = os.path.join(tmp, f"s{n}.png")
        cam = f"{eye[0]},{eye[1]},{eye[2]},0,0,4"
        subprocess.run([OPENSCAD, "-q", "-D", 'part="step"', "-D", f"step={n}", "--imgsize=2400,1650",
                        f"--camera={cam}", "--viewall", "--autocenter", "--colorscheme=Tomorrow",
                        "--projection=p", "-o", raw, SCAD], check=True)
        img = crop(Image.open(raw).convert("RGB"))
        w = 1400
        img = img.resize((w, round(img.height * w / img.width)), Image.LANCZOS)
        head, row = 70, 46
        rows = (len(keys) + 1) // 2
        sheet = Image.new("RGB", (w, head + img.height + rows * row + 24), "#f7f7f7")
        d = ImageDraw.Draw(sheet)
        d.text((28, 20), f"Langkah {n}. {title}", fill="#1c1c1c", font=font(32, True))
        sheet.paste(img, (0, head))
        y0 = head + img.height + 8
        for i, k in enumerate(keys):
            col, name = LEGEND[k]
            x, y = 28 + (i % 2) * (w // 2), y0 + (i // 2) * row
            d.rounded_rectangle((x, y + 6, x + 30, y + 36), 6, fill=col, outline="#777")
            d.text((x + 44, y + 6), name, fill="#1c1c1c", font=font(26))
        if n == 1:
            d.text((w - 28, 20), "layar di kanan atas, tombol di bawahnya", fill="#666", font=font(24), anchor="ra")
        sheet.save(os.path.join(OUT, f"langkah-{n}.png"), optimize=True)
        print("langkah", n)


if __name__ == "__main__":
    main()
