"""Transkrip lokal dengan faster-whisper (Whisper, offline, gratis, paham bahasa Indonesia).

Hasil disimpan di transkrip.json di samping laporan, jadi proses ulang (ganti nama, ubah ringkasan)
tidak mentranskrip lagi.
"""
import json
import os

import numpy as np


class TidakTersedia(RuntimeError):
    pass


def transkrip(mono_int16, fs, model="small", bahasa="id", cache=None, log=print):
    if cache and os.path.exists(cache):
        with open(cache, encoding="utf-8") as f:
            return json.load(f)
    try:
        from faster_whisper import WhisperModel
    except ImportError as e:
        raise TidakTersedia("faster-whisper belum terpasang: pip install faster-whisper") from e
    if fs != 16000:
        raise ValueError("Whisper butuh 16 kHz")
    audio = mono_int16.astype(np.float32) / 32768.0
    log(f"  transkrip dengan Whisper '{model}' (sekali saja, lalu disimpan)...")
    wm = WhisperModel(model, device="auto", compute_type="int8")
    segments, info = wm.transcribe(audio, language=bahasa or None, word_timestamps=True,
                                   vad_filter=True, condition_on_previous_text=False)
    out = {"bahasa": info.language, "model": model, "segmen": []}
    for seg in segments:
        words = [{"a": round(w.start, 2), "b": round(w.end, 2), "w": w.word} for w in (seg.words or [])]
        out["segmen"].append({"a": round(seg.start, 2), "b": round(seg.end, 2), "teks": seg.text.strip(), "kata": words})
        log(f"    {int(seg.start // 60):02d}:{int(seg.start % 60):02d} {seg.text.strip()[:70]}")
    if cache:
        with open(cache, "w", encoding="utf-8") as f:
            json.dump(out, f, ensure_ascii=False, indent=1)
    return out


def ke_ucapan(tr, label, t, hop_s):
    """Beri pembicara pada tiap kata lewat label bingkai, lalu kelompokkan menjadi ucapan."""
    t = np.asarray(t)
    label = np.asarray(label)
    aktif = np.where(label >= 0)[0]

    def siapa(a, b, prev):
        if len(aktif) == 0:
            return 0
        i0 = np.searchsorted(t, a - hop_s / 2)
        i1 = np.searchsorted(t, b + hop_s / 2)
        w = label[i0:i1]
        w = w[w >= 0]
        if len(w):
            return int(np.bincount(w).argmax())
        mid = (a + b) / 2
        j = aktif[np.argmin(np.abs(t[aktif] - mid))]
        if abs(t[j] - mid) < 0.6:
            return int(label[j])
        return prev if prev is not None else int(label[j])

    ucapan = []
    prev = None
    for seg in tr.get("segmen", []):
        words = seg.get("kata") or [{"a": seg["a"], "b": seg["b"], "w": " " + seg["teks"]}]
        for w in words:
            s = siapa(w["a"], w["b"], prev)
            if ucapan and ucapan[-1]["pembicara"] == s and w["a"] - ucapan[-1]["selesai"] < 1.2:
                ucapan[-1]["teks"] += w["w"]
                ucapan[-1]["selesai"] = w["b"]
            else:
                ucapan.append({"mulai": w["a"], "selesai": w["b"], "pembicara": s, "teks": w["w"]})
            prev = s
    for u in ucapan:
        u["teks"] = " ".join(u["teks"].split())
        u["mulai"] = round(float(u["mulai"]), 2)
        u["selesai"] = round(float(u["selesai"]), 2)
    return [u for u in ucapan if u["teks"]]
