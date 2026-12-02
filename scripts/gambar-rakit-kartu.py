"""Draw the KIN Kartu build-guide illustrations (SVG) for docs/15-rakit-kartu.md.

    python scripts/gambar-rakit-kartu.py          # writes docs/gambar/rakit-kartu/*.svg
    python scripts/gambar-rakit-kartu.py --tabel  # also prints the wire table as Markdown

Every position is in millimetres, seen from the BACK with the tray open (the way you work on it):
the e-paper is on the right, the screws and keyring hole on the left. The numbers follow
hardware/case/kin_kartu.scad mirrored in X. Pin orders follow docs/04-pengawatan.md; boards from
other sellers can differ, so the guide always says to follow the silkscreen.
"""
import html
import math
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "gambar", "rakit-kartu")
FONT = "Segoe UI, Helvetica, Arial, sans-serif"
INK, MUTED, PAPER, LINE = "#1c1c1c", "#5f5f5f", "#fbfaf7", "#d9d5cc"

# net -> colour, name in the guide
NET = {
    "5V": ("#f08c00", "oranye"),
    "VBAT": ("#7048e8", "ungu"),
    "3V3": ("#e03131", "merah"),
    "GND": ("#212529", "hitam"),
    "SDA": ("#d4a000", "kuning"),
    "SCL": ("#2f9e44", "hijau"),
    "INT": ("#0c8599", "toska"),
    "SPI": ("#1971c2", "biru"),
    "BTN": ("#868e96", "abu-abu"),
    "ADC": ("#c2255c", "merah muda"),
}


# ------------------------------------------------------------------ svg helper
class Svg:
    def __init__(self, w, h, title=None, sub=None):
        self.w, self.h, self.items = w, h, []
        self.rect(0, 0, w, h, PAPER, LINE, rx=14)
        if title:
            self.text(28, 44, title, 26, weight=700)
        if sub:
            self.text(28, 72, sub, 15, fill=MUTED)

    def add(self, s):
        self.items.append(s)

    def rect(self, x, y, w, h, fill="none", stroke="none", sw=1.5, rx=0, extra=""):
        self.add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{rx}" fill="{fill}" '
                 f'stroke="{stroke}" stroke-width="{sw}" {extra}/>')

    def circle(self, x, y, r, fill="none", stroke="none", sw=1.5, extra=""):
        self.add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>')

    def line(self, x1, y1, x2, y2, stroke=INK, sw=1.5, extra=""):
        self.add(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{stroke}" stroke-width="{sw}" '
                 f'stroke-linecap="round" {extra}/>')

    def path(self, d, stroke=INK, sw=1.5, fill="none", extra=""):
        self.add(f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" stroke-linecap="round" '
                 f'stroke-linejoin="round" {extra}/>')

    def poly(self, pts, fill="none", stroke=INK, sw=1.5):
        p = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
        self.add(f'<polygon points="{p}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round"/>')

    def text(self, x, y, s, size=14, fill=INK, weight=400, anchor="start", extra=""):
        self.add(f'<text x="{x:.1f}" y="{y:.1f}" font-family="{FONT}" font-size="{size}" font-weight="{weight}" '
                 f'fill="{fill}" text-anchor="{anchor}" {extra}>{html.escape(str(s))}</text>')

    def lines(self, x, y, rows, size=14, gap=1.45, **kw):
        for i, r in enumerate(rows):
            self.text(x, y + i * size * gap, r, size, **kw)
        return y + len(rows) * size * gap

    def badge(self, x, y, n, fill="#c92a2a", r=12):
        self.circle(x, y, r, fill)
        self.text(x, y + 5, n, 14, "#fff", 700, "middle")

    def arrow(self, x1, y1, x2, y2, stroke=INK, sw=1.6):
        self.line(x1, y1, x2, y2, stroke, sw)
        a = math.atan2(y2 - y1, x2 - x1)
        p = [(x2, y2), (x2 - 10 * math.cos(a - 0.4), y2 - 10 * math.sin(a - 0.4)),
             (x2 - 10 * math.cos(a + 0.4), y2 - 10 * math.sin(a + 0.4))]
        self.poly(p, stroke, stroke, 1)

    def save(self, name):
        body = "\n".join(self.items)
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" '
               f'viewBox="0 0 {self.w} {self.h}">\n{body}\n</svg>\n')
        with open(os.path.join(OUT, name), "w", encoding="utf-8", newline="\n") as f:
            f.write(svg)
        print("wrote", name)


def legend(s, x, y, nets, cols=5, colw=170):
    for i, n in enumerate(nets):
        cx, cy = x + (i % cols) * colw, y + (i // cols) * 26
        s.line(cx, cy, cx + 30, cy, NET[n][0], 5)
        s.text(cx + 40, cy + 5, f"{n} ({NET[n][1]})", 13)


# ------------------------------------------------------------------ layout (mm, back view)
TRAY = (-47.4, -31.4, 47.4, 31.4)
BODY = (-49, -33, 49, 33)

# Copied from the LAYOUT lines that `openscad hardware/case/kin_kartu.scad` prints (already mirrored).
BOXES = {  # name: (x0, y0, x1, y1, render colour, label)
    "epd": (13.8, -18.4, 46.8, 29.6, "#e6e6e6", "E-paper (belakang papan)"),
    "esp": (-6.1, 8.58, 11.9, 31.1, "#2b2b2b", "ESP32-C3"),
    "tp": (-18.6, -29.62, 10.4, -12.12, "#3366cc", "TP4056"),
    "rtc": (-31.1, -10.62, 11.9, 7.38, "#22aa66", "PCF8563 (papan panjang)"),
    "acc": (-40.1, -29.62, -19.6, -13.62, "#aa3333", "ADXL345"),
    "bat": (-39.1, 10.1, -7.1, 31.1, "#cc8844", "LiPo 502030"),
    "sw": (-47.2, 5.7, -43.6, 14.3, "#999999", ""),
}
BUTTONS = {"A": 42.3, "B": 30.3, "C": 18.3}
BTN_Y = -25
RES = {b: (x - 7.3, -28.5, x - 4.7, -21.5) for b, x in BUTTONS.items()}   # 100k pull-ups, laid flat
ZONES = {
    "Z1": (-39.9, -10.62, -32.1, -1.62, "MCP1700 + 2 x 1 µF"),
    "Z2": (-47, -20.1, -41.4, -4.3, "elko 220 µF"),
    "Z3": (-39.9, -0.62, -32.1, 7.38, "1M + 1M + 100 nF"),
    "Z4": (-47, 15.1, -40.1, 20.1, "SS14"),
}
SCREWS = (-44.2, 23)
PEGS = (43.5, 31.5)
RAIL = (12.4, -12.4, 13.6, 23.6)
USB_X = 2.9

P = {}
for i, n in enumerate(["5V", "GND", "3V3", "4", "3", "2", "1", "0"]):
    P[f"esp.{n}"] = (-4.8, 27.4 - 2.54 * i)
for i, n in enumerate(["5", "6", "7", "8", "9", "10", "20", "21"]):
    P[f"esp.{n}"] = (10.6, 27.4 - 2.54 * i)
for i, n in enumerate(["VCC", "GND", "SDA", "SCL", "CS", "DC", "RES", "BUSY"]):
    P[f"epd.{n}"] = (21.4 + 2.54 * i, -16.0)
P.update({"tp.OUT+": (-17.6, -13.6), "tp.B+": (-17.6, -18.9), "tp.B-": (-17.6, -23.2), "tp.OUT-": (-17.6, -28.2),
          "tp.IN+": (8.2, -13.6), "tp.IN-": (8.2, -28.2)})
for i, n in enumerate(["VCC", "GND", "SDA", "SCL", "INT"]):
    P[f"rtc.{n}"] = (10.6, 3.46 - 2.54 * i)
for i, n in enumerate(["GND", "VCC", "CS", "INT1", "INT2", "SDO", "SDA", "SCL"]):
    P[f"acc.{n}"] = (-38.7 + 2.54 * i, -14.97)
P.update({"sw.1": (-43.0, 12.0), "sw.2": (-43.0, 10.0), "sw.3": (-43.0, 8.0)})
for b, x in BUTTONS.items():
    P[f"{b}.sig"] = (x - 3.25, BTN_Y + 2.25)   # leg a
    P[f"{b}.gnd"] = (x + 3.25, BTN_Y - 2.25)   # leg d, diagonal from a
    P[f"{b}.pu"] = (x - 6, BTN_Y - 3.0)        # far end of the 100k pull-up
P.update({"mcp.GND": (-37.2, -2.6), "mcp.VIN": (-36, -2.6), "mcp.VOUT": (-34.8, -2.6),
          "elko.+": (-43.0, -5.4), "elko.-": (-45.4, -5.4),
          "div.top": (-37.6, 6.6), "div.mid": (-36.0, 0.2), "div.bot": (-34.4, 6.6),
          "d.A": (-41.0, 17.6), "d.K": (-46.2, 17.6),
          "bat.+": (-7.9, 13.2), "bat.-": (-7.9, 11.4)})

# (id, from, to, net, group, note)
WIRES = [
    ("D1", "esp.5V", "d.A", "5V", 1, "anoda SS14 (sisi tanpa garis)"),
    ("D2", "d.K", "tp.IN+", "5V", 1, "katoda SS14 (sisi bergaris)"),
    ("D3", "tp.OUT+", "sw.2", "VBAT", 1, "kaki tengah sakelar"),
    ("D4", "sw.1", "div.top", "VBAT", 1, "kaki pinggir sakelar"),
    ("D5", "sw.1", "mcp.VIN", "VBAT", 1, "dua kabel di kaki yang sama"),
    ("D6", "mcp.VOUT", "esp.3V3", "3V3", 1, ""),
    ("D7", "esp.GND", "tp.OUT-", "GND", 1, "GND utama"),
    ("D8", "tp.OUT-", "mcp.GND", "GND", 1, ""),
    ("D9", "div.mid", "esp.0", "ADC", 1, "titik tengah pembagi"),
    ("D10", "mcp.VOUT", "elko.+", "3V3", 1, ""),
    ("D11", "mcp.GND", "elko.-", "GND", 1, ""),
    ("D12", "div.bot", "elko.-", "GND", 1, ""),
    ("S1", "mcp.VOUT", "rtc.VCC", "3V3", 2, ""),
    ("S2", "mcp.GND", "rtc.GND", "GND", 2, ""),
    ("S3", "rtc.VCC", "acc.VCC", "3V3", 2, ""),
    ("S4", "rtc.GND", "acc.GND", "GND", 2, ""),
    ("S5", "esp.8", "rtc.SDA", "SDA", 2, ""),
    ("S6", "rtc.SDA", "acc.SDA", "SDA", 2, ""),
    ("S7", "esp.9", "rtc.SCL", "SCL", 2, ""),
    ("S8", "rtc.SCL", "acc.SCL", "SCL", 2, ""),
    ("S9", "esp.5", "acc.INT1", "INT", 2, ""),
    ("T1", "esp.2", "A.sig", "BTN", 2, "tombol A"),
    ("T2", "esp.3", "B.sig", "BTN", 2, "tombol B"),
    ("T3", "esp.4", "C.sig", "BTN", 2, "tombol C"),
    ("T4", "tp.OUT-", "C.gnd", "GND", 2, ""),
    ("T5", "C.gnd", "B.gnd", "GND", 2, ""),
    ("T6", "B.gnd", "A.gnd", "GND", 2, ""),
    ("T7", "mcp.VOUT", "C.pu", "3V3", 2, "rel pull-up"),
    ("T8", "C.pu", "B.pu", "3V3", 2, ""),
    ("T9", "B.pu", "A.pu", "3V3", 2, ""),
    ("L1", "esp.3V3", "epd.VCC", "3V3", 3, ""),
    ("L2", "esp.GND", "epd.GND", "GND", 3, ""),
    ("L3", "esp.7", "epd.SDA", "SPI", 3, "DIN / MOSI"),
    ("L4", "esp.6", "epd.SCL", "SPI", 3, "CLK / SCK"),
    ("L5", "esp.10", "epd.CS", "SPI", 3, ""),
    ("L6", "esp.21", "epd.DC", "SPI", 3, ""),
    ("L7", "esp.1", "epd.RES", "SPI", 3, "RST"),
    ("L8", "esp.20", "epd.BUSY", "SPI", 3, ""),
]
JUMPERS = [  # on the module itself, no separate wire run
    ("acc.CS", "acc.VCC", "3V3"), ("acc.SDO", "acc.GND", "GND"),
]
GROUPS = {1: "Daya", 2: "Sensor, jam, dan tombol", 3: "Layar"}


def length(w):
    (x1, y1), (x2, y2) = P[w[1]], P[w[2]]
    raw = abs(x1 - x2) + abs(y1 - y2) + 12   # routed flat, plus a little for stripping and slack
    return int(5 * math.ceil(raw / 5))


def pin_label(k):
    mod, pin = k.split(".")
    names = {"esp": "ESP32", "epd": "e-paper", "tp": "TP4056", "rtc": "PCF8563", "acc": "ADXL345",
             "sw": "sakelar", "mcp": "MCP1700", "elko": "elko", "div": "pembagi", "d": "SS14", "bat": "LiPo"}
    if mod in BUTTONS:
        return {"sig": f"tombol {mod} kaki sinyal", "gnd": f"tombol {mod} kaki GND", "pu": f"pull-up tombol {mod}"}[pin]
    if mod == "esp" and pin.isdigit():
        return f"ESP32 GPIO{pin}"
    if mod == "sw":
        return {"1": "sakelar kaki pinggir", "2": "sakelar kaki tengah", "3": "sakelar kaki pinggir lain"}[pin]
    if mod == "div":
        return {"top": "pembagi atas (VBAT)", "mid": "pembagi tengah", "bot": "pembagi bawah (GND)"}[pin]
    if mod == "d":
        return {"A": "SS14 anoda", "K": "SS14 katoda"}[pin]
    return f"{names[mod]} {pin}"


# ------------------------------------------------------------------ tray drawing
class Tray:
    def __init__(self, s, ox, oy, k):
        self.s, self.ox, self.oy, self.k = s, ox, oy, k

    def p(self, x, y):
        return self.ox + (x - BODY[0]) * self.k, self.oy + (BODY[3] - y) * self.k

    def box(self, x0, y0, x1, y1, **kw):
        a, b = self.p(x0, y1)
        c, d = self.p(x1, y0)
        self.s.rect(a, b, c - a, d - b, **kw)
        return a, b, c, d

    def draw(self, faded=False, zones=False, dims=False, labels=True):
        s, k = self.s, self.k
        op = 0.35 if faded else 1
        a, b = self.p(BODY[0], BODY[3])
        s.rect(a, b, (BODY[2] - BODY[0]) * k, (BODY[3] - BODY[1]) * k, "#efece4", "#a8a294", 2, rx=5 * k)
        self.box(*TRAY, fill="#f6f4ee", stroke="#c9c3b5", sw=1.2, rx=3.4 * k)
        # bosses, ring, pegs, rails, usb opening
        for y in (SCREWS[1], -SCREWS[1]):
            x, yy = self.p(SCREWS[0], y)
            s.circle(x, yy, 2.3 * k, "#e2ddd1", "#a8a294")
            s.circle(x, yy, 0.85 * k, "#fff", "#a8a294", 1)
        x, yy = self.p(SCREWS[0], 0)
        s.circle(x, yy, 3.7 * k, "#e2ddd1", "#a8a294")
        s.circle(x, yy, 2.1 * k, "#fff", "#a8a294", 1)
        for y in (PEGS[1], -PEGS[1]):
            x, yy = self.p(PEGS[0], y)
            s.circle(x, yy, 1.55 * k, "#e2ddd1", "#a8a294", 1)
            s.circle(x, yy, 0.75 * k, "#fff", "#a8a294", 1)
        self.box(*RAIL, fill="#d6d0c2")
        self.box(47.0, RAIL[1], TRAY[2], RAIL[3], fill="#d6d0c2")
        self.box(USB_X - 4.8, TRAY[3], USB_X + 4.8, BODY[3], fill="#fff", stroke="#a8a294", sw=1)
        # modules
        for n, (x0, y0, x1, y1, col, lab) in BOXES.items():
            fill = col
            a, b, c, d = self.box(x0, y0, x1, y1, fill=fill, stroke="#555", sw=1, rx=0.6 * k,
                                  extra=f'fill-opacity="{0.55 * op if n == "epd" else 0.85 * op}"')
            if labels:
                dark = n in ("esp", "tp", "acc", "rtc")
                ty = (b + d) / 2 + 5 if n not in ("esp", "epd") else b + 22
                s.text((a + c) / 2, ty, lab, 13, "#fff" if dark else INK, 700, "middle",
                       extra=f'opacity="{max(op, 0.6)}"')
        self.box(USB_X - 4.47, TRAY[3] - 7.35, USB_X + 4.47, TRAY[3], fill="#9aa0a6", stroke="#555", sw=1, rx=1.5 * k,
                 extra=f'opacity="{op}"')
        for b_, x in BUTTONS.items():
            a, bb, c, d = self.box(x - 4.15, BTN_Y - 4.15, x + 4.15, BTN_Y + 4.15, fill="#e2ddd1", stroke="#a8a294", sw=1)
            self.box(x - 3, BTN_Y - 3, x + 3, BTN_Y + 3, fill="#333", stroke="#111", sw=1, rx=2,
                     extra=f'fill-opacity="{op}"')
            cx, cy = self.p(x, BTN_Y)
            s.circle(cx, cy, 1.7 * k, "#555", "none", extra=f'opacity="{op}"')
            s.text(cx, cy + 5, b_, 14, "#fff", 700, "middle")
        for r in RES.values():
            self.box(*r, fill="#e9d8a6", stroke="#8a6d1f", sw=1, rx=1.2 * k, extra=f'opacity="{max(op, 0.6)}"')
        if zones:
            for z, (x0, y0, x1, y1, lab) in ZONES.items():
                self.box(x0, y0, x1, y1, fill="#fff3bf", stroke="#e67700", sw=1.4,
                         extra='stroke-dasharray="5 3" fill-opacity="0.9"')
                cx, cy = self.p((x0 + x1) / 2, (y0 + y1) / 2)
                s.text(cx, cy + 5, z, 13, "#a34700", 700, "middle")

    def pin(self, k, net=None, r=3.2, label=False):
        x, y = self.p(*P[k])
        self.s.circle(x, y, r, "#fff" if net is None else NET[net][0], "#333", 1.2)
        mod, name = k.split(".")
        if not label or mod not in BOXES:
            return
        x0, y0, x1, y1 = BOXES[mod][:4]
        cx, cy = self.p((x0 + x1) / 2, (y0 + y1) / 2)
        dark = mod in ("esp", "tp", "acc", "rtc")
        col = "#fff" if dark else INK
        name = {"OUT-": "OUT−", "B-": "B−", "IN-": "IN−"}.get(name, name)
        if mod == "esp" and name.isdigit():
            name = "G" + name
        if abs(cx - x) * (y1 - y0) > abs(cy - y) * (x1 - x0):   # pin on a left/right edge
            self.s.text(x + (8 if cx > x else -8), y + 4, name, 10, col, 700, "start" if cx > x else "end")
        else:
            self.s.text(x, y + (16 if cy > y else -8), name, 10, col, 700, "middle",
                        extra=f'transform="rotate(-50 {x:.1f} {y + (16 if cy > y else -8):.1f})"' if mod in ("epd", "acc") else "")

    def wire(self, w, bold=True):
        wid, a, b, net, _, _ = w
        (x1, y1), (x2, y2) = self.p(*P[a]), self.p(*P[b])
        col = NET[net][0]
        dx, dy = x2 - x1, y2 - y1
        # gentle S-curve so parallel wires stay apart
        c1 = (x1 + dx * 0.15 - dy * 0.12, y1 + dy * 0.45 + dx * 0.05)
        c2 = (x2 - dx * 0.15 + dy * 0.12, y2 - dy * 0.45 - dx * 0.05)
        d = f"M{x1:.1f},{y1:.1f} C{c1[0]:.1f},{c1[1]:.1f} {c2[0]:.1f},{c2[1]:.1f} {x2:.1f},{y2:.1f}"
        self.s.path(d, "#fff", 6 if bold else 3, extra='opacity="0.9"')
        self.s.path(d, col, 3.2 if bold else 1.6, extra='' if bold else 'opacity="0.35"')
        if bold:
            # label at the curve's midpoint
            t = 0.5
            mx = (1 - t) ** 3 * x1 + 3 * (1 - t) ** 2 * t * c1[0] + 3 * (1 - t) * t ** 2 * c2[0] + t ** 3 * x2
            my = (1 - t) ** 3 * y1 + 3 * (1 - t) ** 2 * t * c1[1] + 3 * (1 - t) * t ** 2 * c2[1] + t ** 3 * y2
            wl = 9 + 8 * len(wid)
            self.s.rect(mx - wl / 2, my - 10, wl, 19, "#fff", col, 1.5, rx=9)
            self.s.text(mx, my + 4.5, wid, 12, col if net != "SDA" else "#8a6800", 700, "middle")


# ------------------------------------------------------------------ sheets
def sheet_layout():
    s = Svg(1240, 990, "Tata letak di baki",
            "Dilihat dari belakang, tutup dibuka. Skala 1:1 dalam milimeter (1 mm = 11 px). Zona kuning = tempat komponen kecil.")
    t = Tray(s, 70, 110, 11)
    t.draw(zones=True)
    # dimensions
    a, b = t.p(BODY[0], BODY[1])
    c, _ = t.p(BODY[2], BODY[1])
    s.line(a, b + 22, c, b + 22, MUTED, 1)
    s.text((a + c) / 2, b + 40, "98 mm", 14, MUTED, anchor="middle")
    _, top = t.p(BODY[2], BODY[3])
    s.line(c + 22, top, c + 22, b, MUTED, 1)
    s.text(c + 30, (top + b) / 2, "66 mm", 14, MUTED)
    x, y = t.p(USB_X, BODY[3])
    s.text(x, y - 8, "lubang USB-C (dinding atas)", 13, MUTED, anchor="middle")
    x, y = t.p(-49, 10)
    s.text(x - 6, y + 4, "sakelar", 13, MUTED, anchor="end")
    x, y = t.p(-49, SCREWS[1])
    s.text(x - 6, y + 4, "sekrup", 13, MUTED, anchor="end")
    x, y = t.p(-49, 0)
    s.text(x - 6, y + 4, "ring", 13, MUTED, anchor="end")
    x, y = t.p(49, PEGS[1])
    s.text(x + 6, y + 4, "pasak", 13, MUTED)
    # zone legend
    y = 950
    s.text(70, y - 26, "Zona komponen kecil (kotak cokelat muda di samping tombol: resistor 100 kΩ, direbahkan)", 15, weight=700)
    for i, (z, (*_, lab)) in enumerate(ZONES.items()):
        x = 70 + i * 290
        s.rect(x, y - 12, 34, 20, "#fff3bf", "#e67700", 1.4, rx=3, extra='stroke-dasharray="5 3"')
        s.text(x + 17, y + 3, z, 12, "#a34700", 700, "middle")
        s.text(x + 44, y + 3, lab, 13)
    s.save("tata-letak.svg")


def sheet_wiring(group):
    names = {1: "kabel-1-daya.svg", 2: "kabel-2-sensor-tombol.svg", 3: "kabel-3-layar.svg"}
    ws = [w for w in WIRES if w[4] == group]
    nets = sorted({w[3] for w in ws}, key=list(NET).index)
    s = Svg(1240, 1076, f"Kabel {group} dari 3: {GROUPS[group]}",
            "Dilihat dari belakang. Lengkung hanya untuk kejelasan: rutekan kabel rata di dasar baki dan potong pas.")
    t = Tray(s, 70, 100, 11)
    t.draw(faded=True, zones=True, labels=True)
    for w in WIRES:
        if w[4] < group:
            t.wire(w, bold=False)
    for w in ws:
        t.wire(w)
    used = {k for w in ws for k in (w[1], w[2])}
    for w in ws:
        for k in (w[1], w[2]):
            t.pin(k, w[3], label=True)
    if group == 2:
        for a, b, net in JUMPERS:
            (x1, y1), (x2, y2) = t.p(*P[a]), t.p(*P[b])
            s.path(f"M{x1:.1f},{y1:.1f} Q{(x1 + x2) / 2:.1f},{y1 - 16:.1f} {x2:.1f},{y2:.1f}", NET[net][0], 2.4)
            t.pin(a, net)
        for b_, x in BUTTONS.items():
            (x1, y1), (x2, y2) = t.p(x - 6, RES[b_][3]), t.p(*P[f"{b_}.sig"])
            s.path(f"M{x1:.1f},{y1:.1f} L{x1:.1f},{y2:.1f} L{x2:.1f},{y2:.1f}", "#8a6d1f", 2.4)
            x3, y3 = t.p(x - 6, BTN_Y + 0.6)
            s.text(x3 + 4, y3, "100k", 10, "#8a6d1f", 700, "middle", extra=f'transform="rotate(-90 {x3 + 4:.1f} {y3:.1f})"')
    if group == 1:
        (x, y), (x2, _) = t.p(*P["d.A"]), t.p(*P["d.K"])
        s.rect(x2 + 4, y - 7, x - x2 - 8, 14, "#3b3b3b", "#111", 1, rx=2)
        s.rect(x2 + 7, y - 7, 5, 14, "#ddd")   # band = cathode
        (xt, yt), (xm, ym), (xb, yb) = t.p(*P["div.top"]), t.p(*P["div.mid"]), t.p(*P["div.bot"])
        for xx, ya in ((xt, yt), (xb, yb)):
            s.rect(xx - 4, ya + 5, 8, ym - ya - 14, "#e9d8a6", "#8a6d1f", 1, rx=3)
        s.path(f"M{xt:.1f},{ym - 9:.1f} L{xt:.1f},{ym:.1f} L{xb:.1f},{ym:.1f} L{xb:.1f},{ym - 9:.1f}", "#8a6d1f", 2)
        for k_ in ("div.top", "div.mid", "div.bot", "mcp.GND", "mcp.VIN", "mcp.VOUT", "elko.+", "elko.-"):
            if k_ not in used:
                t.pin(k_)
        x, y = t.p(*P["bat.+"])
        for k_, col in (("bat.+", "#e03131"), ("bat.-", "#212529")):
            (x1, y1), (x2, y2) = t.p(*P[k_]), t.p(*P["tp.B+" if k_ == "bat.+" else "tp.B-"])
            s.path(f"M{x1:.1f},{y1:.1f} C{x1:.1f},{y1 + 30:.1f} {x2 - 20:.1f},{y2:.1f} {x2:.1f},{y2:.1f}", col, 3)
            t.pin("tp.B+" if k_ == "bat.+" else "tp.B-", "3V3" if k_ == "bat.+" else "GND")
        x, y = t.p(-9, 16)
        s.text(x, y, "kabel LiPo ke B+ / B−", 12, MUTED, anchor="end")
    # table under the drawing
    y0 = 100 + (BODY[3] - BODY[1]) * 11 + 34
    legend(s, 70, y0, nets, cols=6, colw=180)
    y = y0 + 40
    colw = 370
    per = math.ceil(len(ws) / 3)
    for i, w in enumerate(ws):
        x, yy = 70 + (i // per) * colw, y + (i % per) * 22
        s.text(x, yy, w[0], 13, NET[w[3]][0] if w[3] != "SDA" else "#8a6800", 700)
        s.text(x + 42, yy, f"{pin_label(w[1])} → {pin_label(w[2])}", 12)
        s.text(x + colw - 30, yy, f"{length(w)} mm", 12, MUTED, anchor="end")
    s.save(names[group])


def pcb(s, x, y, w, h, col, k, rx=0.6):
    s.rect(x, y, w * k, h * k, col, "#1f1f1f", 1.5, rx=rx * k)


def hole(s, x, y, k, net=None, label=None, side="left", sub=None):
    s.circle(x, y, 0.75 * k, "#d8b25a", "#7a5c12", 1.2)
    s.circle(x, y, 0.38 * k, "#222")
    if label:
        dx = -1 if side == "left" else 1
        lx = x + dx * 1.6 * k
        s.line(x + dx * 0.8 * k, y, lx + dx * 34, y, "#999", 1)
        tx = lx + dx * 40
        if net:
            s.line(tx, y, tx + dx * 26, y, NET[net][0], 5)
            tx += dx * 34
        s.text(tx, y + 5, label, 14, INK, 700, "end" if dx < 0 else "start")
        if sub:
            s.text(tx + dx * (9 * len(label) + 8), y + 5, sub, 12, MUTED, anchor="end" if dx < 0 else "start")


def notes(s, x, y, items, width_chars=48, size=14, start=1):
    import textwrap
    for i, t in enumerate(items, start):
        s.badge(x + 12, y - 5, str(i))
        rows = textwrap.wrap(t, width_chars)
        y = s.lines(x + 34, y, rows, size) + 10
    return y


def sheet_esp32():
    s = Svg(1240, 720, "ESP32-C3 SuperMini", "Otak KIN. 18 × 22,5 mm. Dilihat dari sisi komponen, USB-C di atas. Ikuti tulisan di papanmu.")
    k, x0, y0 = 16, 470, 150
    pcb(s, x0, y0, 18, 22.5, "#1e2731", k)
    s.rect(x0 + 4.5 * k, y0 - 0.8 * k, 9 * k, 7.4 * k, "#b9bec4", "#555", 1.5, rx=1.6 * k)
    s.rect(x0 + 6.4 * k, y0 + 9 * k, 5.2 * k, 5.2 * k, "#111", "#444", 1.5, rx=4)
    s.text(x0 + 9 * k, y0 + 11.9 * k, "ESP32-C3", 11, "#bbb", anchor="middle")
    s.rect(x0 + 5 * k, y0 + 18.3 * k, 8 * k, 2.4 * k, "#2a4d7a", "#555", 1, rx=3)
    s.text(x0 + 9 * k, y0 + 19.9 * k, "antena", 11, "#cfe", anchor="middle")
    for (bx, lab) in ((3.0, "BOOT"), (13.6, "RST")):
        s.rect(x0 + bx * k, y0 + 7.6 * k, 1.6 * k, 1.1 * k, "#ddd", "#888", 1, rx=2)
        s.text(x0 + (bx + 0.8) * k, y0 + 7.3 * k, lab, 10, "#ddd", anchor="middle")
    s.rect(x0 + 2.6 * k, y0 + 15.6 * k, 1.2 * k, 0.7 * k, "#ff5a5a")
    s.rect(x0 + 14.2 * k, y0 + 15.6 * k, 1.2 * k, 0.7 * k, "#4dabf7")
    left = [("5V", "5V", "D1 → SS14"), ("GND", "GND", "D7, L2"), ("3V3", "3V3", "D6, L1"), ("4", "BTN", "T3 tombol C"),
            ("3", "BTN", "T2 tombol B"), ("2", "BTN", "T1 tombol A"), ("1", "SPI", "L7 e-paper RES"), ("0", "ADC", "D9 pembagi")]
    right = [("5", "INT", "S9 ADXL INT1"), ("6", "SPI", "L4 e-paper CLK"), ("7", "SPI", "L3 e-paper DIN"), ("8", "SDA", "S5 SDA"),
             ("9", "SCL", "S7 SCL"), ("10", "SPI", "L5 e-paper CS"), ("20", "SPI", "L8 e-paper BUSY"), ("21", "SPI", "L6 e-paper DC")]
    for i, (n, net, to) in enumerate(left):
        y = y0 + (2.0 + i * 2.54) * k
        hole(s, x0 + 1.3 * k, y, k, net, n if not n.isdigit() else f"GPIO{n}", "left")
        s.text(x0 - 250, y + 5, to, 13, MUTED, anchor="end")
    for i, (n, net, to) in enumerate(right):
        y = y0 + (2.0 + i * 2.54) * k
        hole(s, x0 + 16.7 * k, y, k, net, f"GPIO{n}", "right")
        s.text(x0 + 18 * k + 250, y + 5, to, 13, MUTED)
    # callouts
    s.badge(x0 + 3.2 * k, y0 + 17.4 * k, "1")
    s.badge(x0 + 14.8 * k, y0 + 17.4 * k, "2")
    s.badge(x0 + 6.0 * k, y0 + 8.2 * k, "3")
    s.badge(x0 + 9 * k, y0 - 1.8 * k, "4")
    notes(s, 60, 590, [
        "LED merah daya: lepas dengan solder (hemat ±1 mA). Posisinya beda-beda tiap penjual.",
        "LED biru ada di GPIO8 (SDA). Boleh dibiarkan; lepas kalau mau paling hemat.",
    ], 60)
    notes(s, 640, 590, [
        "BOOT = GPIO9. Tahan BOOT, colok USB, lepas: masuk mode flash kalau upload gagal.",
        "Jangan pasang header. Kabel 30 AWG disolder langsung di lubang pin, dari sisi ini.",
    ], 60, start=3)
    s.save("esp32.svg")


def sheet_epaper():
    s = Svg(1240, 760, "E-paper WeAct 1,54\" (SSD1681, 200 × 200)", "Papan 33 × 48 mm. Kiri: sisi depan (kaca). Kanan: sisi belakang, tempat kabel disolder.")
    k = 8
    # front
    x0, y0 = 70, 130
    pcb(s, x0, y0, 33, 48, "#222", k)
    s.rect(x0 + 0.6 * k, y0 + 1.0 * k, 31.8 * k, 37.3 * k, "#f1f1ec", "#999", 1)
    s.rect(x0 + 2.7 * k, y0 + 3.2 * k, 27.6 * k, 27.6 * k, "#fff", "#c9c9c9", 1, extra='stroke-dasharray="4 3"')
    s.text(x0 + 16.5 * k, y0 + 17.5 * k, "area tampil 27,6 mm", 13, MUTED, anchor="middle")
    s.text(x0 + 16.5 * k, y0 + 51 * k, "DEPAN: menghadap jendela", 14, INK, 700, "middle")
    s.rect(x0 + 10 * k, y0 + 38.3 * k, 13 * k, 2.4 * k, "#d9a441", "#8a6d1f", 1)
    s.text(x0 + 16.5 * k, y0 + 44 * k, "pita FPC: jangan ditekuk tajam", 12, "#ddd", anchor="middle")
    # back
    k = 11
    x1, y1 = 470, 110
    pcb(s, x1, y1, 33, 48, "#1b1b1b", k)
    s.rect(x1 + 9 * k, y1 + 9 * k, 15 * k, 12 * k, "none", "#444", 1, extra='stroke-dasharray="4 3"')
    s.text(x1 + 16.5 * k, y1 + 15.5 * k, "komponen papan", 13, "#888", anchor="middle")
    s.text(x1 + 16.5 * k, y1 + 30 * k, "BELAKANG: menghadap kamu", 15, "#ddd", 700, "middle")
    pins = [("VCC", "3V3", "L1"), ("GND", "GND", "L2"), ("SDA", "SPI", "L3 DIN"), ("SCL", "SPI", "L4 CLK"),
            ("CS", "SPI", "L5"), ("DC", "SPI", "L6"), ("RES", "SPI", "L7"), ("BUSY", "SPI", "L8")]
    for i, (n, net, w) in enumerate(pins):
        x = x1 + (7.6 + i * 2.54) * k
        y = y1 + 45.4 * k
        s.circle(x, y, 0.75 * k, "#d8b25a", "#7a5c12", 1.2)
        s.circle(x, y, 0.38 * k, "#222")
        s.line(x, y + 0.9 * k, x, y + 4.5 * k, NET[net][0], 4)
        s.text(x, y - 1.3 * k, n, 12, "#eee", 700, "middle", extra=f'transform="rotate(-60 {x:.1f} {y - 1.3 * k:.1f})"')
        s.text(x, y + 5.9 * k, w, 11, MUTED, anchor="middle", extra=f'transform="rotate(50 {x:.1f} {y + 5.9 * k:.1f})"')
    s.badge(x1 + 5 * k, y1 + 45.4 * k, "1")
    notes(s, 940, 150, [
        "Lepas header: potong plastiknya dengan tang potong, lalu cabut pin satu per satu sambil dipanaskan.",
        "Bersihkan lubang dengan solder wick atau penyedot timah.",
        "Solder kabel dari sisi belakang ini. Sisa kabel jangan menonjol lebih dari 1 mm.",
        "Tutup barisan sambungan dengan kapton.",
        "Urutan pin di papanmu bisa berbeda: ikuti tulisan di papan, bukan gambar ini.",
    ], 30, 14)
    s.save("epaper.svg")


def sheet_small_module(name, title, sub, size, col, pins, extras, note_items, fname, row="top", k=16):
    s = Svg(1240, 640, title, sub)
    w, h = size
    x0, y0 = 120, 140
    pcb(s, x0, y0, w, h, col, k)
    for kind, *a in extras:
        if kind == "chip":
            cx, cy, cw, ch, lab = a
            s.rect(x0 + cx * k, y0 + cy * k, cw * k, ch * k, "#151515", "#444", 1, rx=2)
            s.text(x0 + (cx + cw / 2) * k, y0 + (cy + ch / 2) * k + 4, lab, 11, "#aaa", anchor="middle")
        elif kind == "xtal":
            cx, cy = a
            s.rect(x0 + cx * k, y0 + cy * k, 3 * k, 1.4 * k, "#cfd3d8", "#666", 1, rx=6)
        elif kind == "cap":
            cx, cy = a
            s.rect(x0 + cx * k, y0 + cy * k, 1.2 * k, 0.7 * k, "#c8a46a")
        elif kind == "coin":
            cx, cy, r = a
            s.circle(x0 + cx * k, y0 + cy * k, r * k, "#d0d4d9", "#c92a2a", 3, extra='stroke-dasharray="8 5"')
            s.line(x0 + (cx - r * .6) * k, y0 + (cy - r * .6) * k, x0 + (cx + r * .6) * k, y0 + (cy + r * .6) * k, "#c92a2a", 4)
            s.line(x0 + (cx - r * .6) * k, y0 + (cy + r * .6) * k, x0 + (cx + r * .6) * k, y0 + (cy - r * .6) * k, "#c92a2a", 4)
        elif kind == "badge":
            cx, cy, n = a
            s.badge(x0 + cx * k, y0 + cy * k, n)
    for (px, py, lab, net, to) in pins:
        x, y = x0 + px * k, y0 + py * k
        s.circle(x, y, 0.75 * k, "#d8b25a", "#7a5c12", 1.2)
        s.circle(x, y, 0.38 * k, "#222")
        if row == "top":
            ly = y - 2.0 * k
            s.text(x, ly, lab, 13, INK, 700, "start", extra=f'transform="rotate(-55 {x:.1f} {ly:.1f})"')
        else:
            s.text(x - 1.3 * k, y + 5, lab, 13, "#fff", 700, "end")
    # connection table
    tx, ty = 120 + w * k + 90, 150
    s.text(tx, ty, "Sambungan", 16, weight=700)
    for i, (px, py, lab, net, to) in enumerate(pins):
        y = ty + 30 + i * 28
        if net:
            s.line(tx, y - 5, tx + 30, y - 5, NET[net][0], 5)
        else:
            s.text(tx + 15, y, "–", 14, MUTED, anchor="middle")
        s.text(tx + 42, y, lab, 14, weight=700)
        s.text(tx + 120, y, to, 14, MUTED)
    notes(s, tx, ty + 60 + len(pins) * 28, note_items, 56)
    s.save(fname)


def sheet_tp4056():
    s = Svg(1240, 700, "TP4056 Type-C dengan proteksi (DW01)", "Pengisi baterai, ±28 × 17 mm (29 mm dengan USB-C). Ujung USB-C ke kanan, ujung baterai ke kiri (sesuai posisi di baki).")
    k = 18
    x0, y0 = 90, 140
    w, h = 28, 17
    pcb(s, x0, y0, w, h, "#1f4fae", k)
    s.rect(x0 + (w - 6.8) * k, y0 + 4.6 * k, 7.4 * k, 8.8 * k, "#b9bec4", "#555", 1.5, rx=1.2 * k)
    s.text(x0 + (w - 3.1) * k, y0 + 9.2 * k, "USB-C", 11, "#444", anchor="middle",
           extra=f'transform="rotate(90 {x0 + (w - 3.1) * k:.1f} {y0 + 9.2 * k:.1f})"')
    s.rect(x0 + 11 * k, y0 + 5.6 * k, 4.8 * k, 4 * k, "#151515", "#444", 1, rx=2)
    s.text(x0 + 13.4 * k, y0 + 7.9 * k, "TP4056", 11, "#aaa", anchor="middle")
    s.rect(x0 + 5 * k, y0 + 4.2 * k, 3 * k, 3 * k, "#151515", "#444", 1, rx=2)
    s.text(x0 + 6.5 * k, y0 + 6 * k, "DW01", 10, "#aaa", anchor="middle")
    s.rect(x0 + 5 * k, y0 + 9.6 * k, 3.4 * k, 3 * k, "#151515", "#444", 1, rx=2)
    s.text(x0 + 6.7 * k, y0 + 11.4 * k, "8205A", 10, "#aaa", anchor="middle")
    # R_PROG and LEDs
    rx, ry = x0 + 12.4 * k, y0 + 11.4 * k
    s.rect(rx, ry, 1.6 * k, 0.8 * k, "#111", "#f08c00", 2.5)
    s.text(rx + 0.8 * k, ry + 2.1 * k, "R_PROG", 12, "#ffd8a8", 700, "middle")
    for i, c in enumerate(("#ff6b6b", "#4dabf7")):
        s.rect(x0 + (17.4 + i * 1.8) * k, y0 + 2.2 * k, 1.1 * k, 0.6 * k, c)
    s.badge(rx + 0.8 * k, ry - 0.9 * k, "1")
    s.badge(x0 + 18.4 * k, y0 + 1.2 * k, "2")
    s.badge(x0 + 6.5 * k, y0 + 2.8 * k, "3")
    pads = [(1.3, 2.2, "OUT+", "VBAT", "D3 → sakelar tengah"), (1.3, 6.6, "B+", None, "kabel merah LiPo"),
            (1.3, 10.4, "B−", None, "kabel hitam LiPo"), (1.3, 15.0, "OUT−", "GND", "D7, D8, T4 (GND)"),
            (w - 1.1, 2.2, "IN+", "5V", "D2 dari katoda SS14"), (w - 1.1, 15.0, "IN−", None, "biasanya tidak perlu kabel (cek 3)")]
    for px, py, lab, net, to in pads:
        x, y = x0 + px * k, y0 + py * k
        s.rect(x - 0.8 * k, y - 0.7 * k, 1.6 * k, 1.4 * k, "#d8b25a", "#7a5c12", 1.2, rx=3)
        s.text(x + (1.3 if px < 5 else -1.3) * k, y + 5, lab, 13, "#fff", 700, "start" if px < 5 else "end")
    tx, ty = 640, 150
    s.text(tx, ty, "Sambungan", 16, weight=700)
    for i, (_, _, lab, net, to) in enumerate(pads):
        y = ty + 30 + i * 28
        if net:
            s.line(tx, y - 5, tx + 30, y - 5, NET[net][0], 5)
        elif lab.startswith("B"):
            s.line(tx, y - 5, tx + 30, y - 5, "#e03131" if lab == "B+" else "#212529", 5)
        s.text(tx + 42, y, lab, 14, weight=700)
        s.text(tx + 110, y, to, 14, MUTED)
    notes(s, 90, 520, [
        "Ganti R_PROG (bertanda 122 = 1,2 kΩ) dengan 10 kΩ (tanda 103). Arus isi turun dari 1 A ke ±120 mA, aman untuk LiPo 250 mAh. Tidak bisa? Minta tukang servis HP.",
        "Lepas dua LED (merah dan biru). Status isi daya nanti tampil di layar KIN.",
    ], 64, 14)
    s.badge(652, 515, "3")
    s.lines(674, 520, ["Ukur IN− ke OUT− dengan multimeter. Kalau 0 Ω (di kebanyakan",
                       "modul begitu), IN− tidak perlu kabel. Kalau tidak, sambung", "IN− ke OUT− dengan kabel pendek."], 14)
    s.text(674, 600, "USB-C milik TP4056 tidak dipakai: isi daya lewat USB-C ESP32.", 14, MUTED)
    s.save("tp4056.svg")


def sheet_power():
    s = Svg(1240, 820, "Jalur daya dan komponen kecil", "USB hanya mengisi baterai. Baterai selalu menyuplai KIN lewat sakelar dan MCP1700.")
    y = 200

    def blk(x, y, w, h, lab, sub=None, col="#fff"):
        s.rect(x, y, w, h, col, "#555", 1.5, rx=10)
        s.text(x + w / 2, y + h / 2 + (0 if sub else 5), lab, 15, INK, 700, "middle")
        if sub:
            s.text(x + w / 2, y + h / 2 + 20, sub, 12, MUTED, anchor="middle")

    blk(40, y - 30, 150, 60, "ESP32 5V", "dari USB-C")
    blk(270, y - 22, 90, 44, "SS14", "garis → kanan")
    blk(440, y - 30, 170, 60, "TP4056", "IN+  ·  B+/B−  ·  OUT+")
    blk(440, y + 110, 170, 60, "LiPo 250 mAh", "dengan PCM", "#f5e1cf")
    blk(690, y - 30, 120, 60, "Sakelar", "kaki tengah")
    blk(890, y - 30, 140, 60, "MCP1700", "VIN → VOUT")
    blk(1080, y - 30, 120, 60, "3V3", "semua modul", "#ffe3e3")
    for (x1, x2, net) in ((190, 270, "5V"), (360, 440, "5V"), (610, 690, "VBAT"), (810, 890, "VBAT"), (1030, 1080, "3V3")):
        s.arrow(x1, y, x2 - 4, y, NET[net][0], 4)
    s.line(500, y + 30, 500, y + 110, "#e03131", 4)
    s.line(550, y + 30, 550, y + 110, "#212529", 4)
    s.text(470, y + 75, "B+", 13, "#e03131", 700, "end")
    s.text(560, y + 75, "B−", 13, INK, 700)
    # divider
    s.line(850, y, 850, y + 70, NET["VBAT"][0], 3)
    s.rect(838, y + 70, 24, 50, "#e9d8a6", "#8a6d1f", 1.2, rx=4)
    s.text(870, y + 100, "1 MΩ", 13)
    s.line(850, y + 120, 850, y + 150, NET["ADC"][0], 3)
    s.circle(850, y + 150, 5, NET["ADC"][0])
    s.line(850, y + 150, 760, y + 150, NET["ADC"][0], 3)
    s.text(755, y + 155, "GPIO0", 14, NET["ADC"][0], 700, "end")
    s.rect(838, y + 160, 24, 50, "#e9d8a6", "#8a6d1f", 1.2, rx=4)
    s.text(870, y + 190, "1 MΩ", 13)
    s.line(880, y + 150, 930, y + 150, NET["ADC"][0], 2)
    s.text(938, y + 155, "100 nF ke GND", 13)
    s.line(850, y + 210, 850, y + 240, INK, 3)
    s.line(835, y + 240, 865, y + 240, INK, 3)
    s.text(850, y + 262, "GND", 13, anchor="middle")
    s.text(960, y + 75, "di VIN: 1 µF ke GND", 13, MUTED)
    s.text(1080, y + 50, "di VOUT: 1 µF dan", 13, MUTED)
    s.text(1080, y + 68, "elko 220 µF ke GND", 13, MUTED)
    # parts close-ups
    yy = 520
    s.text(40, yy - 70, "Kenali kakinya", 18, weight=700)
    # MCP1700 TO-92
    x = 90
    s.path(f"M{x},{yy + 60} L{x},{yy} A40,40 0 0 1 {x + 80},{yy} L{x + 80},{yy + 60} Z", INK, 1.5, "#2b2b2b")
    s.text(x + 40, yy + 35, "1700", 12, "#bbb", anchor="middle")
    s.text(x + 40, yy + 52, "sisi datar", 11, "#999", anchor="middle")
    for i, (lab, net) in enumerate((("1 GND", "GND"), ("2 VIN", "VBAT"), ("3 VOUT", "3V3"))):
        lx = x + 8 + i * 32
        s.line(lx, yy + 60, lx, yy + 110, "#999", 4)
        s.text(lx, yy + 130 + (i % 2) * 20, lab, 13, NET[net][0], 700, "middle")
    s.text(x + 40, yy + 183, "MCP1700, sisi datar menghadapmu", 13, MUTED, anchor="middle")
    # SS14
    x = 330
    s.rect(x, yy + 20, 90, 44, "#2b2b2b", "#111", 1.5, rx=4)
    s.rect(x + 72, yy + 20, 10, 44, "#ddd")
    s.text(x - 10, yy + 48, "anoda", 13, NET["5V"][0], 700, "end")
    s.text(x + 100, yy + 48, "katoda", 13, NET["5V"][0], 700)
    s.text(x + 45, yy + 100, "SS14: garis putih = katoda,", 13, MUTED, anchor="middle")
    s.text(x + 45, yy + 118, "menghadap TP4056 IN+", 13, MUTED, anchor="middle")
    # SS12D00
    x = 600
    s.rect(x, yy + 20, 120, 40, "#c0c4c8", "#555", 1.5, rx=3)
    s.rect(x + 30, yy + 2, 26, 18, "#555", "#333", 1, rx=2)
    for i, lab in enumerate(("pinggir", "tengah", "pinggir")):
        lx = x + 20 + i * 40
        s.line(lx, yy + 60, lx, yy + 95, "#999", 4)
        s.text(lx, yy + 115 + (i % 2) * 20, lab, 13, INK if i != 1 else NET["VBAT"][0], 700, "middle")
    s.text(x + 60, yy + 165, "SS12D00: tengah ← TP4056 OUT+,", 13, MUTED, anchor="middle")
    s.text(x + 60, yy + 183, "satu pinggir → MCP1700 VIN", 13, MUTED, anchor="middle")
    # elko
    x = 880
    s.rect(x, yy + 22, 110, 50, "#2d4f8a", "#16294a", 1.5, rx=24)
    s.rect(x, yy + 22, 110, 12, "#d0d7e2", extra='opacity="0.8"')
    s.text(x + 55, yy + 31, "− − − − −", 12, "#16294a", 700, "middle")
    s.line(x + 110, yy + 40, x + 150, yy + 40, "#999", 3)
    s.line(x + 110, yy + 56, x + 150, yy + 56, "#999", 3)
    s.text(x + 158, yy + 44, "− (pita)", 12, INK, 700)
    s.text(x + 158, yy + 60, "+ (kaki panjang)", 12, NET["3V3"][0], 700)
    s.text(x + 90, yy + 110, "elko 220 µF 6,3 V, diameter ≤5 mm,", 13, MUTED, anchor="middle")
    s.text(x + 90, yy + 128, "direbahkan di zona Z2", 13, MUTED, anchor="middle")
    s.save("daya.svg")


def sheet_buttons():
    s = Svg(1240, 780, "Tombol: tactile 6 × 6 × 4,3 mm",
            "Tanpa papan tombol. Kaki ditekuk rata, kabel disolder langsung di kaki, pull-up 100 kΩ rebah di samping soket.")
    k = 26
    x0, y0 = 110, 170
    s.rect(x0, y0, 6 * k, 6 * k, "#2b2b2b", "#111", 2, rx=6)
    s.circle(x0 + 3 * k, y0 + 3 * k, 1.75 * k, "#5a5a5a", "#111", 2)
    legs = {(-1, -1): "a", (1, -1): "b", (-1, 1): "c", (1, 1): "d"}
    for (sx, sy), lab in legs.items():
        lx = x0 + 3 * k + sx * 3.25 * k
        ly = y0 + 3 * k + sy * 2.25 * k
        s.rect(lx - (0 if sx > 0 else 1.2 * k), ly - 0.35 * k, 1.2 * k, 0.7 * k, "#c9ccd1", "#666", 1)
        s.text(lx + sx * 1.9 * k, ly + 5, lab, 15, INK, 700, "middle")
    s.path(f"M{x0 - 1.6 * k},{y0 + 0.75 * k} C{x0 + 3 * k},{y0 - 1.4 * k} {x0 + 3 * k},{y0 - 1.4 * k} {x0 + 7.6 * k},{y0 + 0.75 * k}",
           "#2f9e44", 2.5, extra='stroke-dasharray="6 4"')
    s.text(x0 + 3 * k, y0 - 1.1 * k, "a dan b selalu tersambung", 13, "#2f9e44", 700, "middle")
    s.text(x0 + 3 * k, y0 + 8.4 * k, "Tombol dilihat dari belakang.", 13, MUTED, anchor="middle")
    s.text(x0 + 3 * k, y0 + 9.1 * k, "Saat ditekan: a/b tersambung ke c/d.", 13, MUTED, anchor="middle")
    s.text(x0 + 3 * k, y0 + 9.8 * k, "Pakai dua kaki diagonal: a (sinyal) dan d (GND).", 13, MUTED, anchor="middle")

    # cross-section through one button, front face at the top
    cx, fy, q = 640, 190, 26
    X = lambda x: cx + x * q
    Z = lambda z: fy + z * q
    s.text(X(-8), fy - 60, "Penampang satu tombol (diperbesar, 1 mm = 26 px)", 15, weight=700)
    case, edge = "#e8e6df", "#a8a294"
    for a, b in ((-8, -2.6), (2.6, 8)):
        s.rect(X(a), Z(0), (b - a) * q, 1.2 * q, case, edge, 1)
    for sgn in (-1, 1):
        a, b = sorted((sgn * 3.15, sgn * 4.15))
        s.rect(X(a), Z(2.7), (b - a) * q, 2.2 * q, case, edge, 1)
        a, b = sorted((sgn * 3.8, sgn * 4.15))
        s.rect(X(a), Z(1.2), (b - a) * q, 1.5 * q, case, edge, 1)
    s.rect(X(-2.4), Z(-0.8), 4.8 * q, 2.0 * q, "#555", "#222", 1, rx=4)
    s.rect(X(-3.5), Z(1.2), 7.0 * q, 0.6 * q, "#555", "#222", 1)
    s.rect(X(-1.75), Z(1.9), 3.5 * q, 0.8 * q, "#6a6a6a", "#222", 1)
    s.rect(X(-3), Z(2.7), 6 * q, 3.5 * q, "#2b2b2b", "#111", 1.5, rx=3)
    for sgn in (-1, 1):
        s.path(f"M{X(sgn * 3)},{Z(5.9)} L{X(sgn * 3.4)},{Z(6.35)} L{X(sgn * 5.6)},{Z(6.35)}", "#9aa0a6", 4)
        s.circle(X(sgn * 5.0), Z(6.6), 0.4 * q, "#c0c4c8", "#777", 1)
    s.path(f"M{X(5.0)},{Z(6.8)} C{X(6)},{Z(6.9)} {X(7)},{Z(6.9)} {X(8)},{Z(6.9)}", NET["GND"][0], 4)
    s.path(f"M{X(-5.0)},{Z(6.8)} C{X(-6)},{Z(6.9)} {X(-7)},{Z(6.9)} {X(-8)},{Z(6.9)}", NET["BTN"][0], 4)
    # pull-up lying on the floor beside the socket, its lead up to leg a
    s.circle(X(-6), Z(2.45), 1.25 * q, "#e9d8a6", "#8a6d1f", 1.2)
    s.path(f"M{X(-6)},{Z(3.7)} L{X(-6)},{Z(6.35)} L{X(-5.4)},{Z(6.35)}", "#8a6d1f", 2.2)
    s.rect(X(-1.5), Z(6.3), 3 * q, 1.1 * q, "#cfcabe", edge, 1)
    s.rect(X(-8), Z(7.4), 16 * q, 0.8 * q, "#cfcabe", edge, 1)
    labels = [
        (2.4, -0.4, "tutup tombol, menonjol 0,8 mm"),
        (5, 0.6, "pelat depan 1,2 mm"),
        (3.0, 1.5, "flens tutup tombol 0,6 mm"),
        (0, 2.3, "celah 0,1 mm: tombol tidak tertekan sendiri"),
        (2.5, 4.4, "badan tactile, duduk di bibir soket"),
        (5.6, 6.35, "kaki ditekuk rata + kabel (≤1 mm)"),
        (1.0, 6.85, "bantalan tutup baki menahan tombol"),
        (6.5, 7.8, "tutup baki 0,8 mm"),
    ]
    lx = X(8) + 40
    for i, (fx, fz, text) in enumerate(labels):
        ly = fy - 20 + i * 30
        s.line(X(fx), Z(fz), lx - 6, ly - 4, MUTED, 1)
        s.circle(X(fx), Z(fz), 2.5, MUTED)
        s.text(lx, ly, text, 13, INK)
    s.text(X(-6), Z(8.2) + 34, "resistor 100 kΩ rebah", 13, "#8a6d1f", 700, "middle")
    s.text(X(-6), Z(8.2) + 52, "di lantai baki", 13, "#8a6d1f", 700, "middle")
    notes(s, 110, 560, [
        "Sebelum dipotong: cek dengan multimeter bahwa kaki a dan d tersambung hanya saat tombol ditekan. Ada tactile yang susunan kakinya lain.",
        "Potong kaki b dan c rata dengan badan. Tekuk kaki a dan d rata ke samping, potong sisa ±2 mm, beri timah.",
        "Solder resistor 100 kΩ (1/4 W, badan ≤2,5 mm) ke kaki a, lalu tekuk sehingga badannya rebah di lantai baki di celah ke tombol berikutnya (lihat tata letak).",
        "Tengah punggung tombol harus bebas: di situ bantalan tutup baki menahan tombol saat ditekan. Kabel lewat di pinggir.",
        "Solder kabel dan resistor di luar casing, baru masukkan tombol ke soket. Panas solder bisa melelehkan soket PETG.",
    ], 120, 14)
    s.save("tombol.svg")


def sheet_parts():
    s = Svg(1240, 1080, "Semua komponen KIN Kartu", "Digambar dengan skala sama (1 mm = 4 px), kecuali casing dan kartu pelacak. Nomor sesuai daftar belanja.")
    k = 4

    def card(x, y, w, h, n, name, size, draw):
        s.rect(x, y, w, h, "#fff", LINE, 1.2, rx=10)
        s.badge(x + 20, y + 22, str(n), "#343a40", 13)
        s.text(x + 40, y + 27, name, 14, weight=700)
        s.text(x + 14, y + h - 14, size, 12, MUTED)
        draw(x + w / 2, y + 45 + (h - 80) / 2)

    def board(cx, cy, w, h, col, chips=(), pins=0, pin_side="b"):
        x, y = cx - w * k / 2, cy - h * k / 2
        s.rect(x, y, w * k, h * k, col, "#111", 1.2, rx=3)
        for (a, b, cw, ch) in chips:
            s.rect(x + a * k, y + b * k, cw * k, ch * k, "#151515")
        for i in range(pins):
            px = x + (w - (pins - 1) * 2.54) / 2 * k + i * 2.54 * k
            py = y + (h - 1.4) * k if pin_side == "b" else y + 1.4 * k
            s.circle(px, py, 3, "#d8b25a", "#7a5c12", 0.8)

    cw, ch, gx, gy = 280, 330, 20, 20
    items = [
        (1, "ESP32-C3 SuperMini", "18 × 22,5 mm · Rp21.000", lambda cx, cy: (
            board(cx, cy, 18, 22.5, "#1e2731", ((6.4, 9, 5.2, 5.2),)),
            s.rect(cx - 4.5 * k, cy - 11.25 * k - 3, 9 * k, 7 * k, "#b9bec4", "#555", 1, rx=4))),
        (2, "E-paper WeAct 1,54\"", "33 × 48 mm · Rp121.000", lambda cx, cy: (
            board(cx, cy, 33, 48, "#222", pins=8),
            s.rect(cx - 15.9 * k, cy - 23 * k, 31.8 * k, 37.3 * k, "#f1f1ec", "#999", 1))),
        (3, "GY-291 ADXL345", "20 × 15,5 mm · Rp24.500", lambda cx, cy: board(cx, cy, 20, 15.5, "#5b3f8c", ((8, 6, 3, 3),), 8, "t")),
        (4, "RTC PCF8563", "±43 × 18 mm · Rp19.700", lambda cx, cy: (
            board(cx, cy, 43, 18, "#1d5fa8", ((29, 6.5, 4, 4),)),
            s.circle(cx - 12 * k, cy, 7.5 * k, "#d0d4d9", "#c92a2a", 1.5, extra='stroke-dasharray="4 3"'))),
        (5, "TP4056 Type-C + proteksi", "±28 × 17 mm · Rp6.500", lambda cx, cy: (
            board(cx, cy, 28, 17, "#1f4fae", ((11, 5.6, 4.8, 4), (5, 4.2, 3, 3), (5, 9.6, 3.4, 3))),
            s.rect(cx + 6.6 * k, cy - 4.4 * k, 7.4 * k, 8.8 * k, "#b9bec4", "#555", 1, rx=4))),
        (6, "LiPo 502030 250 mAh", "maks 32 × 21 × 5,2 mm · Rp20.000", lambda cx, cy: (
            s.rect(cx - 15 * k, cy - 10 * k, 30 * k, 20 * k, "#c9ccd1", "#777", 1.2, rx=4),
            s.rect(cx + 10 * k, cy - 10 * k, 5 * k, 20 * k, "#e7d27c", "#777", 1),
            s.text(cx - 2.5 * k, cy + 4, "3,7 V 250 mAh", 11, MUTED, anchor="middle"),
            s.line(cx + 15 * k, cy - 3 * k, cx + 23 * k, cy - 3 * k, "#e03131", 2.5),
            s.line(cx + 15 * k, cy + 3 * k, cx + 23 * k, cy + 3 * k, "#212529", 2.5))),
        (7, "MCP1700-3302E", "TO-92 · Rp19.900", lambda cx, cy: (
            s.path(f"M{cx - 2.3 * k},{cy} L{cx - 2.3 * k},{cy - 3 * k} A{2.3 * k},{2.3 * k} 0 0 1 {cx + 2.3 * k},{cy - 3 * k} L{cx + 2.3 * k},{cy} Z", INK, 1, "#2b2b2b"),
            [s.line(cx + (i - 1) * 1.27 * k, cy, cx + (i - 1) * 1.27 * k, cy + 12 * k, "#999", 2) for i in range(3)])),
        (8, "Kapasitor, resistor, dioda", "1 set · Rp5.000", lambda cx, cy: (
            s.rect(cx - 95, cy - 30, 26, 46, "#2d4f8a", "#16294a", 1, rx=12), s.text(cx - 82, cy + 36, "220µF", 10, MUTED, anchor="middle"),
            s.rect(cx - 55, cy - 12, 14, 10, "#c8a46a"), s.text(cx - 48, cy + 36, "1µF", 10, MUTED, anchor="middle"),
            s.rect(cx - 25, cy - 12, 12, 9, "#c8a46a"), s.text(cx - 19, cy + 36, "100nF", 10, MUTED, anchor="middle"),
            s.rect(cx + 8, cy - 14, 30, 11, "#e9d8a6", "#8a6d1f", 1, rx=5), s.text(cx + 23, cy + 36, "1M/100k", 10, MUTED, anchor="middle"),
            s.rect(cx + 55, cy - 14, 22, 13, "#2b2b2b"), s.rect(cx + 70, cy - 14, 4, 13, "#ddd"),
            s.text(cx + 66, cy + 36, "SS14", 10, MUTED, anchor="middle"))),
        (9, "Tactile 6×6×4,3 (×3)", "6 × 6 × 4,3 mm · Rp300/buah", lambda cx, cy: [(
            s.rect(cx + i * 45 - 15 - 45, cy - 15, 30, 30, "#2b2b2b", "#111", 1, rx=3),
            s.circle(cx + i * 45 - 45, cy, 8.5, "#5a5a5a")) for i in range(3)]),
        (10, "Sakelar geser SS12D00G3", "8,6 × 3,6 mm, tuas 3 mm · Rp400", lambda cx, cy: (
            s.rect(cx - 4.3 * k, cy - 1.8 * k, 8.6 * k, 3.6 * k, "#c0c4c8", "#555", 1, rx=2),
            s.rect(cx - 1.5 * k, cy - 3.6 * k, 2.5 * k, 1.8 * k, "#555"),
            [s.line(cx + (i - 1) * 2 * k, cy + 1.8 * k, cx + (i - 1) * 2 * k, cy + 5 * k, "#999", 2) for i in range(3)])),
        (11, "Kabel silikon 30 AWG", "3 m · Rp12.600", lambda cx, cy: [
            s.path(f"M{cx - 110},{cy - 20 + i * 12} C{cx - 40},{cy - 50 + i * 12} {cx + 20},{cy + 10 + i * 12} {cx + 110},{cy - 20 + i * 12}",
                   c, 3) for i, c in enumerate(("#e03131", "#212529", "#d4a000", "#2f9e44", "#1971c2"))]),
        (12, "Sekrup M2×8 (×2)", "Rp600/buah", lambda cx, cy: [(
            s.rect(cx + d - 4 * k / 2, cy - 22, 4 * k, 6, "#9aa0a6", "#555", 1, rx=2),
            s.rect(cx + d - 1 * k, cy - 16, 2 * k, 8 * k, "#b9bec4", "#555", 1)) for d in (-30, 30)]),
        (13, "Ring gantungan kunci", "±25 mm · Rp6.000", lambda cx, cy: (
            s.circle(cx, cy, 12.5 * k * 0.8, "none", "#868e96", 4), s.circle(cx, cy, 12.5 * k * 0.8 - 5, "none", "#ced4da", 2))),
        (14, "Casing cetak PETG", "5 file STL · ±Rp25.000", lambda cx, cy: (
            s.rect(cx - 49 * k * 0.5, cy - 33 * k * 0.5, 98 * k * 0.5, 66 * k * 0.5, "#e8e6df", "#a8a294", 1.5, rx=8),
            s.rect(cx - 45 * k * 0.5, cy - 28 * k * 0.5, 29 * k * 0.5, 29 * k * 0.5, "#fff", "#a8a294", 1, rx=3),
            s.text(cx, cy + 4, "(skala 1:2)", 11, MUTED, anchor="middle"))),
        (15, "Kapton + double tape tipis", "Rp8.000", lambda cx, cy: (
            s.circle(cx - 45, cy, 30, "#e3a43b", "#b07a1f", 1.5), s.circle(cx - 45, cy, 14, PAPER, "#b07a1f", 1),
            s.circle(cx + 45, cy, 30, "#f1f3f5", "#adb5bd", 1.5), s.circle(cx + 45, cy, 14, PAPER, "#adb5bd", 1))),
        (16, "Opsional: kartu pelacak", "85,6 × 54 mm, ≤2 mm · ±Rp174.000", lambda cx, cy: (
            s.rect(cx - 85.6 * k * 0.225, cy - 54 * k * 0.225, 85.6 * k * 0.45, 54 * k * 0.45, "#343a40", "#111", 1, rx=6),
            s.text(cx, cy + 4, "(skala 1:2,2)", 11, "#ccc", anchor="middle"))),
        (17, "Opsional: stiker NFC anti-logam", "Ø25 mm · Rp19.600 isi 6", lambda cx, cy: (
            s.circle(cx, cy, 12.5 * k, "#f8f9fa", "#495057", 1.5), s.circle(cx, cy, 8 * k, "none", "#adb5bd", 1),
            s.text(cx, cy + 4, "NFC", 12, MUTED, 700, "middle"))),
    ]
    cols = 4
    for i, (n, name, size, fn) in enumerate(items):
        x = 30 + (i % cols) * (cw + gx) - 10
        y = 100 + (i // cols) * (ch - 50 + gy) - 10
        hh = ch - 50
        if n in (2,):
            pass
        card(x, y, cw, hh, n, name, size, fn)
    s.h = 100 + math.ceil(len(items) / cols) * (ch - 50 + gy) + 10
    s.items[0] = f'<rect x="0" y="0" width="{s.w}" height="{s.h}" rx="14" fill="{PAPER}" stroke="{LINE}" stroke-width="1.5"/>'
    s.save("komponen.svg")


def sheet_tools():
    s = Svg(1240, 560, "Alat yang dibutuhkan", "Tidak ikut dihitung di modal. Kalau belum punya, makerspace atau tukang servis HP biasanya punya semuanya.")
    tools = [
        ("Solder 30–60 W", "ujung lancip (tipe I/B), suhu 320–350 °C"), ("Timah 0,5–0,8 mm", "dengan flux di dalam (60/40 atau 63/37)"),
        ("Flux pasta", "sedikit saja, bersihkan dengan alkohol"), ("Solder wick / penyedot", "untuk melepas header dan LED"),
        ("Multimeter", "cek tegangan, tahanan, dan tombol"), ("Tang potong kecil", "potong kaki dan header"),
        ("Pinset", "memegang kabel 30 AWG"), ("Pengupas kabel", "atau cutter: kupas 2 mm"),
        ("Penjepit / helping hand", "atau ganjal dengan selotip"), ("Obeng plus kecil", "untuk sekrup M2"),
        ("Alkohol 70–99% + kuas", "bersihkan sisa flux"), ("Kacamata + ruang berangin", "asap flux, potongan kaki terbang"),
    ]
    for i, (name, sub) in enumerate(tools):
        x = 30 + (i % 4) * 300
        y = 100 + (i // 4) * 145
        s.rect(x, y, 285, 130, "#fff", LINE, 1.2, rx=10)
        cx, cy = x + 56, y + 62
        icon(s, i, cx, cy)
        s.text(x + 110, y + 50, name, 15, weight=700)
        import textwrap
        s.lines(x + 110, y + 74, textwrap.wrap(sub, 22), 12, fill=MUTED)
    s.save("alat.svg")


def icon(s, i, cx, cy):
    g = "#495057"
    if i == 0:
        s.rect(cx - 40, cy - 6, 50, 12, "#343a40", rx=5); s.rect(cx + 10, cy - 3, 22, 6, "#adb5bd"); s.line(cx + 32, cy, cx + 44, cy, g, 2)
    elif i == 1:
        s.circle(cx, cy, 26, "#ced4da", g); s.circle(cx, cy, 9, PAPER, g); s.line(cx + 22, cy + 10, cx + 40, cy + 30, "#adb5bd", 2)
    elif i == 2:
        s.rect(cx - 20, cy - 18, 40, 36, "#ffe8a3", g, rx=6); s.text(cx, cy + 5, "FLUX", 10, g, 700, "middle")
    elif i == 3:
        s.circle(cx, cy, 22, "#e3a43b", g); s.circle(cx, cy, 9, PAPER, g); s.path(f"M{cx + 18},{cy + 10} L{cx + 38},{cy + 26}", "#c98a2b", 6)
    elif i == 4:
        s.rect(cx - 24, cy - 32, 48, 64, "#f6c344", g, rx=6); s.rect(cx - 17, cy - 25, 34, 16, "#dfe7d1", g, 1)
        s.circle(cx, cy + 12, 10, "#343a40")
    elif i == 5:
        s.path(f"M{cx - 30},{cy + 26} L{cx},{cy} L{cx - 4},{cy - 26}", "#e03131", 6); s.path(f"M{cx + 30},{cy + 26} L{cx},{cy} L{cx + 4},{cy - 26}", "#e03131", 6)
    elif i == 6:
        s.path(f"M{cx - 4},{cy + 30} L{cx - 2},{cy - 30}", "#adb5bd", 4); s.path(f"M{cx + 4},{cy + 30} L{cx + 2},{cy - 30}", "#adb5bd", 4)
    elif i == 7:
        s.path(f"M{cx - 30},{cy + 24} L{cx},{cy - 4} L{cx - 2},{cy - 28}", "#1971c2", 6); s.path(f"M{cx + 30},{cy + 24} L{cx},{cy - 4} L{cx + 2},{cy - 28}", "#1971c2", 6)
    elif i == 8:
        s.rect(cx - 30, cy + 20, 60, 10, g, rx=3); s.line(cx, cy + 20, cx, cy - 10, g, 3); s.line(cx, cy - 10, cx - 24, cy - 26, g, 3)
        s.line(cx, cy - 10, cx + 24, cy - 26, g, 3); s.circle(cx - 24, cy - 26, 5, "#e03131"); s.circle(cx + 24, cy - 26, 5, "#212529")
    elif i == 9:
        s.rect(cx - 6, cy - 30, 12, 34, "#e03131", rx=4); s.line(cx, cy + 4, cx, cy + 30, "#adb5bd", 4)
    elif i == 10:
        s.rect(cx - 14, cy - 26, 28, 52, "#d0ebff", g, rx=6); s.text(cx, cy + 4, "IPA", 10, g, 700, "middle")
    elif i == 11:
        s.path(f"M{cx - 34},{cy} Q{cx - 17},{cy - 18} {cx},{cy} Q{cx + 17},{cy - 18} {cx + 34},{cy}", g, 3)
        s.circle(cx - 17, cy + 2, 13, "#e7f5ff", g); s.circle(cx + 17, cy + 2, 13, "#e7f5ff", g)


def sheet_solder():
    s = Svg(1240, 640, "Teknik menyolder kabel 30 AWG", "Sambungan yang baik: mengkilap, berbentuk kerucut kecil, dan kabel tidak bisa ditarik lepas.")
    steps = [
        ("Kupas 2 mm", "Kupas ujung kabel, pilin serabutnya."),
        ("Beri timah", "Panaskan kabel, sentuhkan timah sampai serabut terbalut tipis."),
        ("Timah di lubang", "Beri sedikit timah di lubang pin modul dulu."),
        ("Tempel, 2 detik", "Tempel kabel, panaskan 2 detik sampai timah menyatu, tahan diam sampai dingin."),
        ("Potong, tutup", "Potong sisa kabel di sisi lain, tutup sambungan dengan kapton."),
    ]
    for i, (t, sub) in enumerate(steps):
        x, y = 30 + i * 240, 110
        s.rect(x, y, 225, 300, "#fff", LINE, 1.2, rx=10)
        s.badge(x + 22, y + 24, str(i + 1), "#343a40")
        s.text(x + 42, y + 30, t, 15, weight=700)
        import textwrap
        s.lines(x + 16, y + 230, textwrap.wrap(sub, 28), 12, fill=MUTED)
        cx, cy = x + 112, y + 130
        if i == 0:
            s.rect(cx - 90, cy - 6, 110, 12, "#e03131", rx=6); s.path(f"M{cx + 20},{cy - 3} L{cx + 55},{cy - 4} M{cx + 20},{cy} L{cx + 55},{cy} M{cx + 20},{cy + 3} L{cx + 55},{cy + 4}", "#c98a2b", 1.4)
            s.line(cx + 20, cy + 22, cx + 55, cy + 22, MUTED, 1); s.text(cx + 37, cy + 40, "2 mm", 12, MUTED, anchor="middle")
        elif i == 1:
            s.rect(cx - 90, cy - 6, 110, 12, "#e03131", rx=6); s.rect(cx + 20, cy - 4, 35, 8, "#c0c4c8", "#888", 1, rx=4)
            s.line(cx + 40, cy - 50, cx + 40, cy - 8, "#343a40", 6); s.line(cx + 70, cy - 40, cx + 52, cy - 6, "#adb5bd", 3)
        elif i == 2:
            s.rect(cx - 80, cy + 10, 160, 18, "#1e2731", rx=3); s.circle(cx, cy + 10, 10, "#d8b25a", "#7a5c12")
            s.path(f"M{cx - 10},{cy + 10} Q{cx},{cy - 4} {cx + 10},{cy + 10} Z", "#9aa0a6", 1, "#c0c4c8")
            s.line(cx + 30, cy - 50, cx + 8, cy + 2, "#343a40", 6)
        elif i == 3:
            s.rect(cx - 80, cy + 10, 160, 18, "#1e2731", rx=3); s.circle(cx, cy + 10, 10, "#d8b25a", "#7a5c12")
            s.path(f"M{cx - 12},{cy + 10} Q{cx},{cy - 8} {cx + 12},{cy + 10} Z", "#9aa0a6", 1, "#c0c4c8")
            s.rect(cx - 100, cy - 10, 96, 10, "#e03131", rx=5); s.line(cx + 30, cy - 50, cx + 8, cy, "#343a40", 6)
            s.text(cx + 40, cy - 56, "2 detik", 13, "#c92a2a", 700)
        else:
            s.rect(cx - 80, cy + 10, 160, 18, "#1e2731", rx=3); s.rect(cx - 30, cy - 6, 60, 40, "#e3a43b", extra='opacity="0.75"')
            s.rect(cx - 100, cy - 10, 80, 10, "#e03131", rx=5)
    s.text(30, 450, "Masalah yang sering muncul", 16, weight=700)
    probs = [
        ("Sambungan kusam, bergumpal", "kurang panas: panaskan lagi dengan sedikit flux."),
        ("Timah tidak mau menempel", "ujung solder kotor: bersihkan di spons basah, beri timah baru."),
        ("Dua pin tersambung timah", "sedot dengan solder wick, lalu ulangi lebih sedikit timah."),
        ("Isolasi kabel meleleh mundur", "terlalu lama: kabel silikon tahan panas, tapi tetap cukup 2–3 detik."),
    ]
    for i, (a, b) in enumerate(probs):
        x, y = 30 + (i % 2) * 600, 485 + (i // 2) * 60
        s.text(x, y, a, 14, weight=700)
        s.text(x, y + 22, b, 13, fill=MUTED)
    s.save("solder.svg")


def main():
    os.makedirs(OUT, exist_ok=True)
    sheet_parts()
    sheet_tools()
    sheet_solder()
    sheet_esp32()
    sheet_epaper()
    sheet_small_module(
        "acc", "GY-291 ADXL345 (akselerometer)", "20 × 15,5 mm. Mencatat langkah, ketukan Soul Link dan Temu, dan gerak saat mode hilang.",
        (20, 15.5), "#5b3f8c",
        [(1.4 + i * 2.54, 1.3, n, net, to) for i, (n, net, to) in enumerate([
            ("GND", "GND", "S4"), ("VCC", "3V3", "S3"), ("CS", "3V3", "jumper ke VCC (mode I2C)"),
            ("INT1", "INT", "S9 → GPIO5"), ("INT2", None, "tidak disambung"), ("SDO", "GND", "jumper ke GND (alamat 0x53)"),
            ("SDA", "SDA", "S6"), ("SCL", "SCL", "S8")])],
        [("chip", 8.5, 6.5, 3, 3, "345"), ("cap", 4, 9), ("cap", 14, 9), ("badge", 6.6, 4.2, "1")],
        ["Jumper CS–VCC dan SDO–GND dibuat dengan potongan kaki resistor langsung di lubang modul, bukan kabel panjang.",
         "Tempel modul rata dengan double tape tipis. Kalau goyang, ketukan Soul Link dan Temu tidak terbaca."],
        "adxl345.svg")
    sheet_small_module(
        "rtc", "Modul RTC PCF8563 (jam)", "Papan panjang ±43 × 18 mm (Fortuna Jogja). Menjaga jam saat KIN tidur. Urutan pin ikuti tulisan di papan.",
        (43, 18), "#1d5fa8",
        [(41.6, 3.9 + i * 2.54, n, net, to) for i, (n, net, to) in enumerate([
            ("VCC", "3V3", "S1, S3"), ("GND", "GND", "S2, S4"), ("SDA", "SDA", "S5, S6"), ("SCL", "SCL", "S7, S8"),
            ("INT", None, "tidak disambung")])],
        [("chip", 29, 6.5, 4, 3.6, "8563"), ("xtal", 22, 7.5), ("coin", 9.5, 9, 7.5), ("badge", 9.5, 1.2, "1")],
        ["Lepas dudukan baterai koin (1): terlalu tebal untuk baki. Jam tetap jalan dari LiPo selama sakelar ON.",
         "Papan tidak perlu dipotong. Baki dibuat untuk papan sampai 43 × 18 mm. Kalau papanmu lebih besar, ubah pcf_size di kin_kartu.scad: pemeriksaan ukuran memberi tahu kalau tidak muat.",
         "Lepas LED kalau ada. Kristal (silinder perak) jangan ditekan atau dipanaskan lama."],
        "pcf8563.svg", row="right", k=12)
    sheet_tp4056()
    sheet_power()
    sheet_buttons()
    sheet_layout()
    for g in (1, 2, 3):
        sheet_wiring(g)
    if "--tabel" in sys.argv:
        print()
        print("| Kabel | Dari | Ke | Warna | Panjang |")
        print("|---|---|---|---|---:|")
        for w in WIRES:
            note = f" ({w[5]})" if w[5] else ""
            print(f"| {w[0]} | {pin_label(w[1])} | {pin_label(w[2])}{note} | {NET[w[3]][1]} | {length(w)} mm |")
        print(f"\ntotal {sum(length(w) for w in WIRES)} mm")


if __name__ == "__main__":
    main()
