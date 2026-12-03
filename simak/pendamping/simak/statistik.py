"""Dinamika rapat: siapa paling banyak bicara, siapa memotong, berapa banyak 'eh... anu...'."""
import math
import re

_PENGISI = ["eh", "em", "emm", "hmm", "anu", "apa namanya", "kayak", "gitu loh", "um", "uh", "ehm",
            "terus terus", "basically", "literally"]
_PENGISI_RE = re.compile(r"\b(" + "|".join(re.escape(p) for p in _PENGISI) + r")\b", re.I)

MEMOTONG = 0.12   # detik: mulai bicara kurang dari ini setelah suara terakhir orang lain = memotong


def hitung(giliran, durasi, ucapan=None, n_pembicara=None):
    """giliran: [(mulai, selesai, pembicara)]. ucapan: [{pembicara, teks, mulai, selesai}] atau None."""
    n = n_pembicara or (max((g[2] for g in giliran), default=-1) + 1)
    per = [{"bicara": 0.0, "giliran": 0, "terpanjang": 0.0, "memotong": 0, "dipotong": 0,
            "kata": 0, "pengisi": 0, "pengisi_contoh": {}} for _ in range(n)]
    for i, (a, b, s) in enumerate(giliran):
        d = b - a
        p = per[s]
        p["bicara"] += d
        p["giliran"] += 1
        p["terpanjang"] = max(p["terpanjang"], d)
        if i > 0:
            pa, pb, ps = giliran[i - 1]
            if ps != s and a - pb < MEMOTONG and pb - pa > 1.0:
                p["memotong"] += 1
                per[ps]["dipotong"] += 1
    if ucapan:
        for u in ucapan:
            if u["pembicara"] >= n:
                continue
            p = per[u["pembicara"]]
            p["kata"] += len(u.get("teks", "").split())
            for m in _PENGISI_RE.finditer(u.get("teks", "")):
                w = m.group(1).lower()
                p["pengisi"] += 1
                p["pengisi_contoh"][w] = p["pengisi_contoh"].get(w, 0) + 1
    total = sum(p["bicara"] for p in per) or 1.0
    for p in per:
        p["bagian"] = p["bicara"] / total
        p["kpm"] = round(p["kata"] / (p["bicara"] / 60), 1) if p["bicara"] > 5 and p["kata"] else None
        p["rata_giliran"] = p["bicara"] / p["giliran"] if p["giliran"] else 0.0
        p["bicara"] = round(p["bicara"], 1)
        p["terpanjang"] = round(p["terpanjang"], 1)
        p["rata_giliran"] = round(p["rata_giliran"], 1)
    # keseimbangan: entropi bagian bicara dinormalkan, 100 = semua sama rata
    shares = [p["bagian"] for p in per if p["bagian"] > 0]
    if len(shares) > 1:
        h = -sum(s * math.log(s) for s in shares)
        seimbang = round(100 * h / math.log(len(shares)))
    else:
        seimbang = None
    bicara_total = sum(b - a for a, b, _ in giliran)
    return {
        "durasi": round(durasi, 1),
        "hening": round(max(0.0, 1 - bicara_total / durasi), 3) if durasi > 0 else 0,
        "keseimbangan": seimbang,
        "pergantian": sum(1 for i in range(1, len(giliran)) if giliran[i][2] != giliran[i - 1][2]),
        "pembicara": per,
    }


def saran(st, nama):
    """Tiga kalimat pelatih rapat, bukan penilaian. nama: daftar nama sesuai indeks."""
    out = []
    per = st["pembicara"]
    if not per:
        return out
    if st["keseimbangan"] is not None and len(per) > 2:
        top = max(range(len(per)), key=lambda i: per[i]["bagian"])
        low = min(range(len(per)), key=lambda i: per[i]["bagian"])
        if per[top]["bagian"] > 0.55:
            out.append(f"{nama[top]} bicara {per[top]['bagian']:.0%} dari waktu. Rapat berikutnya, coba minta "
                       f"{nama[low]} bicara lebih dulu.")
    pot = max(range(len(per)), key=lambda i: per[i]["memotong"])
    if per[pot]["memotong"] >= 3:
        out.append(f"{nama[pot]} memotong {per[pot]['memotong']} kali. Beri jeda satu tarikan napas sebelum menjawab.")
    mono = max(range(len(per)), key=lambda i: per[i]["terpanjang"])
    if per[mono]["terpanjang"] > 180:
        out.append(f"Giliran terpanjang {nama[mono]}: {per[mono]['terpanjang'] / 60:.1f} menit tanpa jeda. "
                   "Pecah menjadi poin-poin dan beri ruang tanya.")
    fill = max(range(len(per)), key=lambda i: per[i]["pengisi"] / max(per[i]["kata"], 1))
    if per[fill]["kata"] > 100 and per[fill]["pengisi"] / per[fill]["kata"] > 0.04:
        out.append(f"{nama[fill]} memakai kata pengisi {per[fill]['pengisi']} kali "
                   f"({per[fill]['pengisi'] / per[fill]['kata']:.0%} kata).")
    if st["hening"] > 0.45 and st["durasi"] > 300:
        out.append(f"{st['hening']:.0%} rekaman adalah hening. Agenda tertulis bisa memangkas waktu rapat.")
    return out
