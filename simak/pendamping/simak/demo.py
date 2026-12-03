"""Rapat tiruan untuk mencoba SIMAK tanpa perangkat: tiga suara sintetis dari tiga arah, dua mikrofon.

Budi dan Andi duduk di arah yang sama (kasus 'cermin'), dan hanya tinggi nadanya yang membedakan.
Transkripnya ditulis tangan, karena suara sintetis bukan ucapan sungguhan yang bisa didengar Whisper.
"""
import json
import os
import time

import numpy as np

from .audio import tulis_wav

FS = 16000
# nama, f0 Hz, TDOA sampel (positif = kiri), kekerasan
ORANG = [("Budi", 112, 1.6, 1.0), ("Rina", 212, -1.3, 0.8), ("Andi", 168, 1.6, 0.9)]

NASKAH = [
    (0, "Halo semua, saya Budi. Kita mulai rapat peluncuran produk ya.", 5.0, 0.6),
    (1, "Hai, saya Rina dari tim pemasaran.", 3.2, 0.5),
    (2, "Saya Andi, bagian produksi.", 2.8, 0.7),
    (0, "Oke. Agenda pertama soal tanggal peluncuran. Andi, produksinya bagaimana?", 5.5, 0.6),
    (2, "Eh, jadi kayak gini, batch pertama lima ratus unit selesai tanggal 20. Anu, casingnya masih dicek.", 7.5, 0.5),
    (1, "Kalau tanggal 20 selesai, peluncuran bisa tanggal 27. Iklannya butuh seminggu.", 6.0, 0.0),
    (0, "Oke, kita putuskan peluncuran tanggal 27 Desember.", 4.0, 0.5),
    (1, "Sepakat.", 1.4, 0.6),
    (0, "Tolong Rina siapkan materi iklan sebelum Jumat.", 4.0, 0.5),
    (1, "Siap. Nanti saya kirim drafnya besok pagi.", 3.6, 0.8),
    (2, "Harga jualnya masih belum pasti, nanti kita cek lagi biaya casing ke pemasok.", 5.5, 0.6),
    (0, "Simak, catat: anggaran iklan maksimal lima belas juta.", 4.6, 0.7),
    (2, "Saya yang urus pengiriman ke gudang hari Senin.", 4.0, 0.6),
    (1, "Satu lagi, foto produknya perlu diambil ulang karena warnanya kurang pas di kamera.", 6.0, 0.5),
    (0, "Baik, terima kasih semua. Kita tutup di sini.", 3.6, 0.0),
]
TANDA = [(11, 3.5, "penting"), (8, 3.0, "tugas")]   # (baris naskah, detik setelah mulai baris, jenis)


def _suara(f0, dur, rng):
    n = int(dur * FS)
    t = np.arange(n) / FS
    out = np.zeros(n)
    # suku kata ±4,5 per detik
    pos = 0.0
    while pos < dur - 0.1:
        sl = rng.uniform(0.14, 0.28)
        a, b = int(pos * FS), int(min(dur, pos + sl) * FS)
        if b - a < 200:
            break
        tt = t[a:b]
        f = f0 * (1 + 0.04 * np.sin(2 * np.pi * rng.uniform(3, 6) * tt) + rng.uniform(-0.06, 0.06)) * (1 - 0.08 * pos / dur)
        ph = 2 * np.pi * np.cumsum(f) / FS
        F1, F2 = rng.uniform(300, 800), rng.uniform(900, 2300)
        seg = np.zeros(b - a)
        for k in range(1, int(3400 / f0)):
            fk = k * f0
            amp = (1 / k) * (1 + 3 * np.exp(-((fk - F1) / 120) ** 2) + 2 * np.exp(-((fk - F2) / 180) ** 2))
            seg += amp * np.sin(k * ph)
        env = np.sin(np.pi * np.linspace(0, 1, b - a)) ** 0.7
        out[a:b] += seg * env
        if rng.random() < 0.3:      # desis konsonan
            c = min(b, a + int(0.05 * FS))
            out[a:c] += rng.normal(0, 0.6, c - a) * np.hanning(c - a)
        pos += sl + rng.uniform(0.02, 0.09)
    return out / (np.max(np.abs(out)) + 1e-9)


def _tunda(x, d):
    """Tunda x sebesar d sampel (pecahan) lewat geser fase."""
    n = len(x) + 64
    X = np.fft.rfft(x, n)
    f = np.fft.rfftfreq(n)
    return np.fft.irfft(X * np.exp(-2j * np.pi * f * d), n)[:len(x)]


def buat(folder, seed=7):
    """Tulis R00001.wav, R00001.jsonl, dan R00001.transkrip.json ke folder. Kembalikan path WAV."""
    os.makedirs(folder, exist_ok=True)
    rng = np.random.default_rng(seed)
    times = []
    t = 1.2
    for spk, teks, dur, gap in NASKAH:
        times.append((t, t + dur))
        t += dur + gap
    total = t + 1.5
    n = int(total * FS)
    L = np.zeros(n)
    R = np.zeros(n)
    for (spk, teks, dur, _), (a, b) in zip(NASKAH, times):
        _, f0, tau, loud = ORANG[spk]
        s = _suara(f0, dur, rng) * loud * 5000
        i = int(a * FS)
        L[i:i + len(s)] += s
        R[i:i + len(s)] += _tunda(s, tau)
        # pantulan dinding: tiba dari arah lain, lebih lemah dan terlambat
        echo = _tunda(s, 0) * 0.18
        k = i + int(0.011 * FS)
        L[k:k + len(echo)] += echo[: max(0, min(len(echo), n - k))]
        R[k:k + len(echo)] += _tunda(echo, -tau * 0.6)[: max(0, min(len(echo), n - k))]
    L += rng.normal(0, 40, n)
    R += rng.normal(0, 40, n)
    hum = 25 * np.sin(2 * np.pi * 50 * np.arange(n) / FS)
    L += hum
    R += hum
    wav = os.path.join(folder, "R00001.wav")
    tulis_wav(wav, FS, np.stack([L, R], axis=1))

    mulai = int(time.time() - total)
    ev = [{"v": 1, "jenis": "mulai", "epoch": mulai, "waktu_pasti": True, "fs": FS, "kanal": 2, "jarak_mm": 54,
           "tukar": False, "fw": "demo", "bat": 3.95, "pemicu": "suara"}]
    for line, after, jenis in TANDA:
        ev.append({"jenis": "tanda", "s": round(times[line][0] + after, 2), "k": jenis})
    jeda_s = round(times[13][1] + 0.2, 2)    # jeda privasi 42 detik setelah Rina bicara soal foto
    ev.append({"jenis": "jeda", "s": jeda_s})
    ev.append({"jenis": "lanjut", "s": jeda_s, "dur": 42.0})
    ev.append({"jenis": "selesai", "s": round(total, 2), "alasan": "hening"})
    with open(os.path.join(folder, "R00001.jsonl"), "w", encoding="utf-8") as f:
        f.write("\n".join(json.dumps(e) for e in ev) + "\n")

    seg = []
    for (spk, teks, dur, _), (a, b) in zip(NASKAH, times):
        words = teks.split()
        weights = np.array([len(w) + 2 for w in words], float)
        edges = a + 0.1 + np.concatenate([[0], np.cumsum(weights)]) / weights.sum() * (dur - 0.2)
        seg.append({"a": round(a, 2), "b": round(b, 2), "teks": teks,
                    "kata": [{"a": round(edges[i], 2), "b": round(edges[i + 1], 2), "w": " " + w} for i, w in enumerate(words)]})
    tr = os.path.join(folder, "R00001.transkrip.json")
    with open(tr, "w", encoding="utf-8") as f:
        json.dump({"bahasa": "id", "model": "naskah demo", "segmen": seg}, f, ensure_ascii=False, indent=1)
    return wav, tr, times
