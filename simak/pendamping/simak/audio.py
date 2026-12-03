"""Baca dan tulis WAV 16 bit tanpa pustaka tambahan, dan sidecar .jsonl dari perangkat."""
import json
import os
import wave

import numpy as np


def baca_wav(path):
    """Kembalikan (fs, larik int16 berbentuk [n, kanal])."""
    with wave.open(path, "rb") as w:
        if w.getsampwidth() != 2:
            raise ValueError(f"{path}: hanya WAV 16 bit yang didukung")
        fs = w.getframerate()
        ch = w.getnchannels()
        n = w.getnframes()
        raw = w.readframes(n)
    # Rekaman yang terputus (baterai habis) bisa punya byte ganjil di ujung
    usable = len(raw) - len(raw) % (2 * ch)
    data = np.frombuffer(raw[:usable], dtype="<i2").reshape(-1, ch)
    return fs, data


def tulis_wav(path, fs, data):
    data = np.asarray(data)
    if data.ndim == 1:
        data = data[:, None]
    data = np.clip(data, -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(data.shape[1])
        w.setsampwidth(2)
        w.setframerate(fs)
        w.writeframes(data.tobytes())


def baca_sidecar(path):
    """Baca berkas .jsonl dari perangkat. Baris rusak (listrik putus saat menulis) dilewati."""
    events = []
    if not os.path.exists(path):
        return events
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            try:
                events.append(json.loads(line))
            except json.JSONDecodeError:
                continue
    return events


def info_mulai(events):
    for e in events:
        if e.get("jenis") == "mulai":
            return e
    return {}


def tanda(events):
    """Tanda tombol: [(detik, 'penting' | 'tugas')]"""
    return [(float(e["s"]), e.get("k", "penting")) for e in events if e.get("jenis") == "tanda" and "s" in e]


def jeda(events):
    """Jeda privasi: [(detik audio saat jeda, lama jeda sebenarnya dalam detik)]"""
    out = []
    for e in events:
        if e.get("jenis") == "lanjut" and "s" in e:
            out.append((float(e["s"]), float(e.get("dur", 0))))
    return out
