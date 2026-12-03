"""Siapa bicara kapan: kelompokkan bingkai menurut arah datang, lalu tinggi nada.

Tanpa model saraf, tanpa internet, berjalan di laptop mana pun dalam hitungan detik.
1. Histogram TDOA dari bingkai yang yakin. Tiap puncak = satu arah duduk.
2. Satu arah yang tinggi nadanya terbelah dua (beda >= 5 semiton) dipecah menjadi dua orang.
   Ini menangani orang di posisi 'cermin' dan dua orang yang duduk berdekatan.
3. Bingkai tanpa arah yakin diisi dari tetangganya, lalu dihaluskan dan dipotong menjadi giliran.
"""
import numpy as np

from . import nada

BIN = 0.05          # sampel
SIGMA = 0.15        # sampel
PEAK_REL = 0.08     # puncak minimal 8% dari puncak tertinggi
PEAK_SEP = 0.6      # sampel; puncak lebih dekat digabung
SPLIT_ST = 5.0      # semiton
SPLIT_FRAC = 0.2
SMOOTH = 9          # bingkai (±0,14 s)
MIN_TURN = 0.3      # detik
MERGE_GAP = 0.5     # detik


def _puncak(x, lo, hi):
    edges = np.arange(lo, hi + BIN, BIN)
    h, _ = np.histogram(x, edges)
    k = np.arange(-4 * SIGMA, 4 * SIGMA + BIN, BIN)
    g = np.exp(-0.5 * (k / SIGMA) ** 2)
    hs = np.convolve(h.astype(float), g, mode="same")
    centers = (edges[:-1] + edges[1:]) / 2
    peaks = [i for i in range(1, len(hs) - 1) if hs[i] >= hs[i - 1] and hs[i] > hs[i + 1]]
    if not peaks:
        return [float(np.median(x))]
    top = max(hs[i] for i in peaks)
    peaks = [i for i in peaks if hs[i] >= PEAK_REL * top]
    peaks.sort(key=lambda i: -hs[i])
    chosen = []
    for i in peaks:
        if all(abs(centers[i] - centers[j]) >= PEAK_SEP for j in chosen):
            chosen.append(i)
    return sorted(float(centers[i]) for i in chosen)


def _belah_nada(st):
    """2-means pada semiton. Kembalikan (pusat_rendah, pusat_tinggi) atau None bila tidak terbelah."""
    st = np.sort(st[~np.isnan(st)])
    if len(st) < 30:
        return None
    a, b = np.percentile(st, 25), np.percentile(st, 75)
    for _ in range(20):
        mid = (a + b) / 2
        lo, hi = st[st < mid], st[st >= mid]
        if len(lo) == 0 or len(hi) == 0:
            return None
        a, b = lo.mean(), hi.mean()
    frac = min(len(lo), len(hi)) / len(st)
    spread = max(lo.std(), hi.std())
    if b - a >= SPLIT_ST and frac >= SPLIT_FRAC and spread < (b - a) / 2.5:
        return float(a), float(b)
    return None


def kelompokkan(frames, f0, aktif, fs):
    """frames: hasil arah.per_bingkai. f0: Hz per bingkai. aktif: bool per bingkai (bicara).

    Kembalikan (label per bingkai: -1 diam, 0.. pembicara; daftar info pembicara).
    """
    tau_s = frames["tau"] * fs                     # dalam sampel
    kuat = frames["kuat"]
    max_lag = frames["max_tau"] * fs
    n = len(tau_s)
    aktif = np.asarray(aktif[:n], dtype=bool)
    valid = aktif & ~np.isnan(tau_s)
    if not valid.any():
        label = np.where(aktif, 0, -1)
        return label, [{"tau": 0.0, "f0": None}]
    thr = max(3.0, float(np.percentile(kuat[valid], 30)))
    yakin = valid & (kuat >= thr)
    if yakin.sum() < 10:
        yakin = valid

    pusat = _puncak(tau_s[yakin], -max_lag - 0.5, max_lag + 0.5)
    st = nada.ke_semiton(np.where(np.isnan(f0), np.nan, np.maximum(f0, 1)))

    # kelompok arah -> mungkin dibelah nada
    arah = np.argmin(np.abs(tau_s[:, None] - np.array(pusat)[None, :]), axis=1)
    speakers = []       # (indeks arah, pusat semiton atau None)
    for a in range(len(pusat)):
        mask = yakin & (arah == a)
        split = _belah_nada(st[mask])
        if split:
            speakers.append((a, split[0]))
            speakers.append((a, split[1]))
        else:
            speakers.append((a, None))

    label = np.full(n, -2)                         # -2 = bicara tetapi belum tahu siapa
    label[~aktif] = -1
    for k in np.where(yakin)[0]:
        cands = [i for i, (a, _) in enumerate(speakers) if a == arah[k]]
        if len(cands) == 1:
            label[k] = cands[0]
        elif not np.isnan(st[k]):
            label[k] = min(cands, key=lambda i: abs(st[k] - speakers[i][1]))

    label = _isi_dan_haluskan(label, frames["t"])
    info = []
    for i, (a, s) in enumerate(speakers):
        m = label == i
        f = f0[m & ~np.isnan(f0)]
        info.append({"tau": pusat[a] / fs, "f0": float(np.median(f)) if len(f) else None,
                     "bingkai": int(m.sum())})
    return _urutkan(label, info)


def _isi_dan_haluskan(label, t):
    n = len(label)
    known = np.where(label >= 0)[0]
    if len(known) == 0:
        return np.where(label == -1, -1, 0)
    out = label.copy()
    for k in np.where(label == -2)[0]:
        j = np.searchsorted(known, k)
        best = None
        for c in (j - 1, j):
            if 0 <= c < len(known):
                d = abs(known[c] - k)
                if best is None or d < best[0]:
                    best = (d, known[c])
        out[k] = label[best[1]]
    # mayoritas dalam jendela, hanya di bingkai bicara
    sm = out.copy()
    h = SMOOTH // 2
    for k in range(n):
        if out[k] < 0:
            continue
        w = out[max(0, k - h):k + h + 1]
        w = w[w >= 0]
        sm[k] = np.bincount(w).argmax()
    return sm


def _urutkan(label, info):
    """Buang pembicara kosong, beri nomor menurut kemunculan pertama."""
    order = []
    for v in label:
        if v >= 0 and v not in order:
            order.append(int(v))
    remap = {old: new for new, old in enumerate(order)}
    out = np.array([remap.get(int(v), -1) if v >= 0 else -1 for v in label])
    return out, [info[o] for o in order]


def giliran(label, t, hop_s):
    """Potong label per bingkai menjadi giliran bicara [(mulai, selesai, pembicara)]."""
    runs = []
    cur, start = None, None
    for k, v in enumerate(label):
        v = int(v)
        if v != cur:
            if cur is not None and cur >= 0:
                runs.append([start, t[k - 1] + hop_s / 2, cur])
            cur, start = v, t[k] - hop_s / 2
    if cur is not None and cur >= 0 and len(t):
        runs.append([start, t[-1] + hop_s / 2, cur])
    # buang serpihan (ekor gema, napas) dulu, supaya tidak menjembatani dua giliran orang lain
    runs = [r for r in runs if r[1] - r[0] >= 0.2]
    # gabungkan jeda pendek pada orang yang sama
    merged = []
    for r in runs:
        if merged and merged[-1][2] == r[2] and r[0] - merged[-1][1] < MERGE_GAP:
            merged[-1][1] = r[1]
        else:
            merged.append(r)
    # giliran sangat pendek ditempel ke tetangga orang yang sama, atau dibuang
    out = []
    for i, r in enumerate(merged):
        if r[1] - r[0] >= MIN_TURN:
            if out and out[-1][2] == r[2] and r[0] - out[-1][1] < MERGE_GAP * 2:
                out[-1][1] = r[1]
            else:
                out.append(r)
    return [(max(0.0, float(a)), float(b), int(s)) for a, b, s in out]


def rapikan(gil, bersuara_t):
    """Pangkas tiap giliran ke bingkai bersuara pertama dan terakhirnya.

    VAD menahan status 'bicara' 300 ms setelah suara terakhir. Tanpa dipangkas, jeda wajar 200 ms
    antar-orang hilang dan semua pergantian tampak seperti memotong.
    bersuara_t: waktu tengah (detik) bingkai VAD yang bersuara, terurut.
    """
    bt = np.asarray(bersuara_t)
    out = []
    for a, b, s in gil:
        i0, i1 = np.searchsorted(bt, a), np.searchsorted(bt, b, side="right")
        if i1 > i0:
            a2, b2 = max(a, bt[i0] - 0.01), min(b, bt[i1 - 1] + 0.03)
            if b2 - a2 >= 0.15:
                out.append((round(float(a2), 2), round(float(b2), 2), s))
                continue
        out.append((round(a, 2), round(b, 2), s))
    return out
