"""Perintah suara yang dibaca dari transkrip, tanpa wake word di perangkat.

Perangkat cukup merekam. Kalimat seperti "Simak, catat: ..." atau "Tolong Rina kirim proposalnya
Jumat" ditemukan setelah rekaman ditranskrip. Tidak ada biaya perangkat keras sama sekali,
dan tetap berfungsi walau perintahnya diucapkan sambil lalu.

Bahasa Indonesia sehari-hari dan sedikit bahasa Inggris kantor.
"""
import re

_PENTING = [
    r"\b(simak|kin)\W{0,3}catat\b", r"\bcatat (ini|itu|ya)\b", r"\b(tolong )?dicatat\b",
    r"\bini penting\b", r"\bpenting nih\b", r"\bnote (this|that)\b",
]
_TUGAS = [
    r"\b(simak|kin)\W{0,3}tugas\b", r"\baction item\b", r"\bto ?do\b",
    r"\btolong [A-Za-z]", r"\b(yang|siapa) (urus|pegang|handle|kerjakan|follow ?up)\b",
    r"\btugas(nya)? (untuk|buat|ke) \w+", r"\b(saya|aku|gue|gw) yang (urus|pegang|handle|kerjakan|bikin|kirim|follow ?up)\b",
    r"\bnanti (saya|aku|gue|gw) (kirim|bikin|cek|siapkan|urus)\b", r"\bjangan lupa\b", r"\bpr(nya)? (untuk|buat)\b",
]
_KEPUTUSAN = [
    r"\b(simak|kin)\W{0,3}keputusan\b", r"\bkita putuskan\b", r"\bkeputusan(nya)?\b", r"\bsepakat\b",
    r"\bdisepakati\b", r"\b(deal|fix|final) ya\b", r"\boke,? kita (pakai|ambil|jalan|pilih|lanjut)\b",
    r"\bjadi kita (pakai|ambil|pilih|lanjut)\b", r"\bwe (decided|agree)\b",
]
_PERTANYAAN = [r"\bbelum (tahu|jelas|pasti|ada jawaban)\b", r"\bnanti kita (cek|bahas|pastikan)\b",
               r"\bmasih (ragu|bingung|dicek)\b", r"\bperlu dicek\b"]

_TENGGAT = re.compile(
    r"\b(hari ini|nanti sore|nanti malam|besok( pagi| siang| sore)?|lusa|minggu depan|bulan depan|"
    r"akhir (minggu|bulan|pekan)|(hari )?(senin|selasa|rabu|kamis|jum'?at|sabtu|minggu)( depan)?|"
    r"tanggal \d{1,2}( \w+)?|sebelum \w+|jam \d{1,2}([.:]\d{2})?)\b", re.I)

_BUKAN_NAMA = {
    "kita", "kami", "saya", "aku", "gue", "gw", "dong", "ya", "nanti", "semua", "teman", "temen", "kalian",
    "kamu", "anda", "bapak", "ibu", "pak", "bu", "mas", "mbak", "kak", "bang", "dicek", "cek", "kirim",
    "bantu", "ingatkan", "catat", "simak", "jangan", "segera", "minta", "siapkan", "pastikan", "bikin",
    "buat", "dibuat", "ini", "itu", "yang", "untuk", "sama",
}
_SAPAAN = r"(?i:(?:pak|bu|mas|mbak|kak|bang|bro|sis)\s+)?"

# kata pengenal tidak peka huruf besar, nama harus berhuruf besar (Whisper menulis nama dengan kapital)
_KENAL = re.compile(
    r"(?i:\b(?:nama saya|perkenalkan,? saya|saya|aku|gue|gw|i'?m|my name is))\s+"
    r"(?i:(?:pak|bu|mas|mbak|kak|bang|bro|sis)\s+)?([A-Z][a-z]{1,14})\b")


def _cocok(pola, teks):
    return any(re.search(p, teks, re.I) for p in pola)


def _pemilik(teks, pembicara):
    m = re.search(r"(?i:\btolong)\s+" + _SAPAAN + r"([A-Z][a-z]{1,14})\b", teks)
    if m and m.group(1).lower() not in _BUKAN_NAMA:
        return m.group(1)
    m = re.search(r"(?i:\btugas(?:nya)?\s+(?:untuk|buat|ke))\s+" + _SAPAAN + r"([A-Z][a-z]{1,14})\b", teks)
    if m and m.group(1).lower() not in _BUKAN_NAMA:
        return m.group(1)
    m = re.search(r"\b" + _SAPAAN + r"([A-Z][a-z]{1,14})\s+yang\s+(?:urus|pegang|handle|kerjakan|bikin|kirim)", teks)
    if m and m.group(1).lower() not in _BUKAN_NAMA:
        return m.group(1)
    if re.search(r"\b(saya|aku|gue|gw) yang\b|\bnanti (saya|aku|gue|gw)\b", teks, re.I):
        return pembicara   # orang yang bicara sendiri
    return None


def _bersihkan(teks):
    t = re.sub(r"^\W*(simak|kin)\W{0,3}(catat|tugas|keputusan)\w*\W*", "", teks, flags=re.I)
    t = t.strip(" ,.:;-")
    return t[:1].upper() + t[1:] if t else teks


def temukan(ucapan, nama=None):
    """ucapan: [{mulai, selesai, pembicara, teks}]. nama: {indeks: nama}.

    Kembalikan dict daftar: penting, tugas, keputusan, pertanyaan. Tiap butir punya s (detik) dan isi.
    """
    nama = nama or {}
    out = {"penting": [], "tugas": [], "keputusan": [], "pertanyaan": []}
    for u in ucapan:
        teks = u.get("teks", "").strip()
        if not teks:
            continue
        siapa = nama.get(u["pembicara"], f"S{u['pembicara'] + 1}")
        base = {"s": round(u["mulai"], 2), "isi": _bersihkan(teks), "oleh": siapa, "sumber": "suara"}
        if _cocok(_TUGAS, teks):
            item = dict(base, pemilik=_pemilik(teks, siapa))
            m = _TENGGAT.search(teks)
            item["tenggat"] = m.group(0) if m else None
            out["tugas"].append(item)
        elif _cocok(_KEPUTUSAN, teks):
            out["keputusan"].append(base)
        elif _cocok(_PENTING, teks):
            out["penting"].append(base)
        if _cocok(_PERTANYAAN, teks):
            out["pertanyaan"].append(base)
    return out


def tanda_tombol(tanda, ucapan, nama=None):
    """Ubah tanda tombol (detik, jenis) menjadi butir dengan kalimat yang sedang/baru diucapkan.

    Orang biasanya menekan tombol SETELAH mendengar hal penting, jadi diambil ucapan yang
    berlangsung pada saat itu, atau yang berakhir paling dekat sebelumnya.
    """
    nama = nama or {}
    out = {"penting": [], "tugas": []}
    for s, jenis in tanda:
        best = None
        for u in ucapan:
            if u["mulai"] <= s + 0.5 and u["selesai"] >= s - 15:
                if best is None or u["mulai"] > best["mulai"]:
                    best = u
        if best:
            siapa = nama.get(best["pembicara"], f"S{best['pembicara'] + 1}")
            item = {"s": round(best["mulai"], 2), "isi": _bersihkan(best["teks"]), "oleh": siapa, "sumber": "tombol"}
        else:
            item = {"s": round(max(0.0, s - 10), 2), "isi": f"Ditandai pada {int(s // 60)}:{int(s % 60):02d}",
                    "oleh": None, "sumber": "tombol"}
        if jenis == "tugas":
            item.setdefault("pemilik", None)
            item.setdefault("tenggat", None)
        out["tugas" if jenis == "tugas" else "penting"].append(item)
    return out


def perkenalan(ucapan, batas_detik=300):
    """'Halo, saya Budi' di 5 menit pertama memberi nama pada pembicara itu.

    Nama dipakai hanya bila satu pembicara menyebut satu nama, dan nama itu tidak diklaim orang lain.
    """
    klaim = {}
    for u in ucapan:
        if u["mulai"] > batas_detik:
            break
        m = _KENAL.search(u.get("teks", "").strip()[:80])
        if m and m.group(1).lower() not in _BUKAN_NAMA:
            klaim.setdefault(u["pembicara"], set()).add(m.group(1))
    hasil = {}
    dipakai = {}
    for spk, names in klaim.items():
        if len(names) == 1:
            n = next(iter(names))
            dipakai.setdefault(n, []).append(spk)
    for n, spks in dipakai.items():
        if len(spks) == 1:
            hasil[spks[0]] = n
    return hasil


def gabung(suara, tombol):
    """Satukan temuan suara dan tanda tombol. Ucapan yang sama cukup muncul sekali, bertanda keduanya."""
    out = {k: list(v) for k, v in suara.items()}
    for jenis, items in tombol.items():
        for b in items:
            twin = None
            for k in ("tugas", "keputusan", "penting"):
                for a in out.get(k, []):
                    if abs(a["s"] - b["s"]) < 0.05 and a["isi"] == b["isi"]:
                        twin = a
            if twin:
                twin["sumber"] = "suara+tombol"
            else:
                out.setdefault(jenis, []).append(b)
    for k in out:
        out[k].sort(key=lambda b: b["s"])
    return out
