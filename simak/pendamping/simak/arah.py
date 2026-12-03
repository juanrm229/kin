"""Arah datang suara dari dua mikrofon (GCC-PHAT).

Dua INMP441 berjarak d. Suara dari samping kiri tiba di mikrofon kiri lebih dulu.
Selisih waktunya (TDOA) paling besar d / c, yaitu ±157 µs untuk 54 mm, atau ±2,5 sampel pada 16 kHz.
Satu sampel terlalu kasar, jadi korelasi silang diinterpolasi 8 kali lewat zero-padding di domain frekuensi.

Batasan jujur: dua mikrofon dalam satu garis tidak bisa membedakan depan dan belakang.
Orang di seberang meja yang posisinya cermin terhadap garis mikrofon menghasilkan TDOA yang sama.
pembicara.py memecah kasus ini dengan tinggi nada suara.
"""
import numpy as np

C = 343.0          # kecepatan suara, m/s
INTERP = 8
WIN = 1024         # 64 ms
HOP = 512          # 32 ms
BAND = (300.0, 3400.0)


def gcc_phat(left, right, fs, max_tau):
    """TDOA satu bingkai dalam detik (positif = tiba di kiri lebih dulu) dan kekuatan puncaknya."""
    n = 2 * len(left)
    L = np.fft.rfft(left, n)
    R = np.fft.rfft(right, n)
    X = L * np.conj(R)
    X /= np.abs(X) + 1e-12
    f = np.fft.rfftfreq(n, 1 / fs)
    X[(f < BAND[0]) | (f > BAND[1])] = 0
    cc = np.fft.irfft(X, n * INTERP)
    m = int(np.ceil(max_tau * fs * INTERP)) + 1
    cc = np.concatenate((cc[-m:], cc[:m + 1]))      # lag -m .. +m
    i = int(np.argmax(cc))
    peak = cc[i]
    # parabola di sekitar puncak untuk sub-bin
    if 0 < i < len(cc) - 1:
        a, b, c = cc[i - 1], cc[i], cc[i + 1]
        den = a - 2 * b + c
        frac = 0.5 * (a - c) / den if den != 0 else 0.0
    else:
        frac = 0.0
    lag = (i - m + frac) / (fs * INTERP)
    # cc[k] = sum l[n+k] r[n]. Bila kanan tertinggal D sampel, puncak ada di k = -D. TDOA = D.
    tau = -lag
    # kekuatan: puncak dibanding rata-rata nilai mutlak di jendela, 1 = datar
    strength = float(peak / (np.mean(np.abs(cc)) + 1e-12))
    return float(tau), strength


def per_bingkai(stereo, fs, aktif=None, jarak_m=0.054):
    """Hitung TDOA untuk setiap bingkai HOP. aktif: larik bool per bingkai (bicara) atau None.

    Kembalikan dict larik: t (detik tengah bingkai), tau (detik, NaN bila dilewati), kuat.
    """
    left = stereo[:, 0].astype(np.float64)
    right = stereo[:, 1].astype(np.float64)
    max_tau = jarak_m / C
    n_fr = max(0, (len(left) - WIN) // HOP + 1)
    t = (np.arange(n_fr) * HOP + WIN / 2) / fs
    tau = np.full(n_fr, np.nan)
    kuat = np.zeros(n_fr)
    hann = np.hanning(WIN)
    for k in range(n_fr):
        if aktif is not None and not aktif[k]:
            continue
        s = k * HOP
        lw = left[s:s + WIN] * hann
        rw = right[s:s + WIN] * hann
        if np.max(np.abs(lw)) < 1 or np.max(np.abs(rw)) < 1:
            continue
        tau[k], kuat[k] = gcc_phat(lw, rw, fs, max_tau)
    return {"t": t, "tau": tau, "kuat": kuat, "max_tau": max_tau}


def ke_sudut(tau, jarak_m=0.054):
    """TDOA ke sudut dari garis tengah perangkat (derajat, -90 kiri .. +90 kanan)."""
    s = np.clip(np.asarray(tau) * C / jarak_m, -1, 1)
    return -np.degrees(np.arcsin(s))
