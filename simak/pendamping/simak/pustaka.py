"""Pustaka rapat di laptop: impor dari drive SIMAK, indeks, tugas lintas rapat, pencarian.

Susunan:
  <pustaka>/rekaman/R00007.wav + .jsonl     salinan dari perangkat
  <pustaka>/rapat/2026-12-03_1400_R00007/   laporan.html, catatan.md, data.json, audio.wav
  <pustaka>/selesai.json                    tugas yang sudah dicentang lewat `simak selesai`
"""
import glob
import json
import os
import shutil
import time

DEFAULT = os.path.join(os.path.expanduser("~"), "SIMAK")


def jalur(root):
    for sub in ("rekaman", "rapat"):
        os.makedirs(os.path.join(root, sub), exist_ok=True)
    return os.path.join(root, "rekaman"), os.path.join(root, "rapat")


def cari_drive():
    """Cari drive yang berisi folder REKAMAN dan berkas simak.txt (Windows: D:..Z:, lainnya: /media, /Volumes)."""
    calon = []
    if os.name == "nt":
        calon = [f"{c}:\\" for c in "DEFGHIJKLMNOPQRSTUVWXYZ"]
    else:
        for base in ("/Volumes", "/media", f"/media/{os.environ.get('USER', '')}", "/run/media"):
            calon += glob.glob(os.path.join(base, "*"))
    for c in calon:
        if os.path.isdir(os.path.join(c, "REKAMAN")) and os.path.exists(os.path.join(c, "simak.txt")):
            return c
    return None


def impor(drive, root, hapus=False, log=print):
    """Salin rekaman baru dari drive. Kembalikan daftar WAV baru di pustaka."""
    rek, _ = jalur(root)
    baru = []
    for wav in sorted(glob.glob(os.path.join(drive, "REKAMAN", "R*.wav"))):
        name = os.path.basename(wav)
        dst = os.path.join(rek, name)
        side = os.path.splitext(wav)[0] + ".jsonl"
        if os.path.exists(dst) and os.path.getsize(dst) == os.path.getsize(wav):
            continue
        if os.path.getsize(wav) < 44 + 16000 * 4:      # < 1 detik stereo: sisa yang gagal
            continue
        log(f"  salin {name} ({os.path.getsize(wav) / 1e6:.1f} MB)")
        shutil.copyfile(wav, dst + ".part")
        os.replace(dst + ".part", dst)
        if os.path.exists(side):
            shutil.copyfile(side, os.path.splitext(dst)[0] + ".jsonl")
        baru.append(dst)
        if hapus and os.path.getsize(dst) == os.path.getsize(wav):
            os.remove(wav)
            if os.path.exists(side):
                os.remove(side)
    # setel jam perangkat: dibaca saat perangkat menyala ulang setelah dicabut
    try:
        with open(os.path.join(drive, "jam.txt"), "w") as f:
            f.write(f"{int(time.time())}\n")
    except OSError as e:
        log(f"  jam.txt tidak bisa ditulis: {e}")
    return baru


def semua_rapat(root):
    _, rap = jalur(root)
    out = []
    for p in sorted(glob.glob(os.path.join(rap, "*", "data.json"))):
        try:
            with open(p, encoding="utf-8") as f:
                d = json.load(f)
            d["_folder"] = os.path.dirname(p)
            out.append(d)
        except (OSError, json.JSONDecodeError):
            continue
    return out


def _selesai(root):
    p = os.path.join(root, "selesai.json")
    if os.path.exists(p):
        with open(p, encoding="utf-8") as f:
            return set(json.load(f))
    return set()


def tugas_terbuka(root, kecuali=None, batas=5):
    """Tugas dari rapat-rapat terakhir yang belum ditandai selesai."""
    done = _selesai(root)
    out = []
    for d in semua_rapat(root)[-batas - 1:]:
        if d["id"] == kecuali:
            continue
        for i, t in enumerate(d["notulen"].get("tugas", [])):
            tid = f"{d['id']}#{i + 1}"
            if tid not in done:
                out.append({"id": tid, "isi": t["isi"], "pemilik": t.get("pemilik"), "rapat": d["mulai"][:10]})
    return out


def tandai_selesai(root, ids):
    done = _selesai(root) | set(ids)
    with open(os.path.join(root, "selesai.json"), "w", encoding="utf-8") as f:
        json.dump(sorted(done), f, indent=1)


def cari(root, kata):
    kata_l = kata.lower()
    hasil = []
    for d in semua_rapat(root):
        nama = [p["nama"] for p in d["pembicara"]]
        for u in d["ucapan"]:
            if kata_l in u["teks"].lower():
                hasil.append((d, u, nama[u["pembicara"]]))
    return hasil


def konteks_tanya(root, batas_karakter=400_000):
    """Teks transkrip rapat terbaru dulu, sampai batas karakter."""
    blok = []
    total = 0
    for d in reversed(semua_rapat(root)):
        nama = [p["nama"] for p in d["pembicara"]]
        lines = [f"[{int(u['mulai'] // 60):02d}:{int(u['mulai'] % 60):02d}] {nama[u['pembicara']]}: {u['teks']}"
                 for u in d["ucapan"]]
        b = f"## Rapat {d['mulai'].replace('T', ' ')} · {d['notulen']['judul']}\n" + "\n".join(lines)
        if total + len(b) > batas_karakter:
            break
        blok.append(b)
        total += len(b)
    return "\n\n".join(reversed(blok))
