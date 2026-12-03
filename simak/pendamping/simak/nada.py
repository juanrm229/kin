"""Tinggi nada suara (F0) per bingkai dengan autokorelasi ternormalisasi.

Dipakai untuk memisahkan dua orang yang duduk di arah 'cermin' terhadap garis mikrofon,
dan sebagai ciri kedua saat dua orang duduk berdekatan.
"""
import numpy as np

F0_MIN, F0_MAX = 70.0, 400.0
VOICED_MIN = 0.45


def f0_bingkai(x, fs):
    x = x - np.mean(x)
    if np.max(np.abs(x)) < 1:
        return np.nan
    n = len(x)
    spec = np.fft.rfft(x * np.hanning(n), 2 * n)
    ac = np.fft.irfft(np.abs(spec) ** 2)[:n]
    if ac[0] <= 0:
        return np.nan
    ac = ac / ac[0]
    lo = int(fs / F0_MAX)
    hi = min(int(fs / F0_MIN), n - 2)
    seg = ac[lo:hi]
    if len(seg) == 0:
        return np.nan
    i = int(np.argmax(seg))
    if seg[i] < VOICED_MIN:
        return np.nan
    lag = lo + i
    # cegah oktaf terlalu rendah: kalau setengah lag juga kuat, pilih nada yang lebih tinggi
    half = lag // 2
    if half >= lo and ac[half] > 0.85 * ac[lag]:
        lag = half
    a, b, c = ac[lag - 1], ac[lag], ac[lag + 1]
    den = a - 2 * b + c
    frac = 0.5 * (a - c) / den if den != 0 else 0.0
    return float(fs / (lag + frac))


def per_bingkai(mono, fs, aktif=None, win=1024, hop=512):
    n_fr = max(0, (len(mono) - win) // hop + 1)
    out = np.full(n_fr, np.nan)
    x = mono.astype(np.float64)
    for k in range(n_fr):
        if aktif is not None and not aktif[k]:
            continue
        out[k] = f0_bingkai(x[k * hop:k * hop + win], fs)
    return out


def ke_semiton(f0):
    """Hz ke semiton di atas 100 Hz."""
    return 12 * np.log2(np.asarray(f0) / 100.0)
