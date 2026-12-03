"""Ringkasan rapat. Dengan Claude bila ada kunci API, tanpa internet bila tidak.

Opsional dan dimatikan dengan --tanpa-ai. Yang dikirim hanya teks transkrip, bukan audio.
Kredensial dibaca SDK dari ANTHROPIC_API_KEY atau profil `ant auth login`.
"""
import json

MODEL = "claude-opus-5-5"

SKEMA = {
    "type": "object",
    "properties": {
        "judul": {"type": "string", "description": "judul rapat, maksimal 8 kata"},
        "ringkasan": {"type": "string", "description": "3-5 kalimat"},
        "poin": {"type": "array", "items": {"type": "string"}},
        "keputusan": {"type": "array", "items": {
            "type": "object",
            "properties": {"isi": {"type": "string"}, "detik": {"type": "number"}},
            "required": ["isi", "detik"], "additionalProperties": False}},
        "tugas": {"type": "array", "items": {
            "type": "object",
            "properties": {"isi": {"type": "string"}, "pemilik": {"type": ["string", "null"]},
                           "tenggat": {"type": ["string", "null"]}, "detik": {"type": "number"}},
            "required": ["isi", "pemilik", "tenggat", "detik"], "additionalProperties": False}},
        "pertanyaan_terbuka": {"type": "array", "items": {"type": "string"}},
    },
    "required": ["judul", "ringkasan", "poin", "keputusan", "tugas", "pertanyaan_terbuka"],
    "additionalProperties": False,
}

SISTEM = """Kamu notulis rapat yang teliti. Kamu menerima transkrip otomatis (bisa ada salah dengar) dengan \
label pembicara dan waktu dalam detik. Tulis dalam bahasa Indonesia yang ringkas dan lugas.

- keputusan: hanya hal yang benar-benar disepakati, bukan usulan.
- tugas: pekerjaan konkret yang harus dilakukan setelah rapat. pemilik = nama orang bila jelas dari transkrip, \
null bila tidak. tenggat = kata-kata waktu dari transkrip (misalnya "Jumat"), null bila tidak disebut.
- detik: waktu ucapan sumbernya di transkrip.
- Butir yang ditandai peserta (TANDA) hampir pasti penting: masukkan ke poin, keputusan, atau tugas.
- Jangan mengarang nama, angka, atau tanggal yang tidak ada di transkrip."""


def _fmt(s):
    return f"{int(s // 60):02d}:{int(s % 60):02d}"


def teks_transkrip(ucapan, nama):
    return "\n".join(f"[{u['mulai']:.0f}s {_fmt(u['mulai'])}] {nama[u['pembicara']]}: {u['teks']}" for u in ucapan)


def dengan_claude(ucapan, nama, temuan, log=print):
    import anthropic

    tanda = []
    for jenis in ("penting", "tugas", "keputusan"):
        for b in temuan.get(jenis, []):
            tanda.append(f"- {jenis.upper()} @{b['s']:.0f}s ({b['sumber']}): {b['isi']}")
    prompt = ("<transkrip>\n" + teks_transkrip(ucapan, nama) + "\n</transkrip>\n\n"
              "<tanda>\n" + ("\n".join(tanda) or "(tidak ada)") + "\n</tanda>\n\n"
              "Susun notulen rapat ini.")
    client = anthropic.Anthropic()
    log(f"  meringkas dengan {MODEL}...")
    resp = client.beta.messages.create(
        model=MODEL,
        max_tokens=16000,
        betas=["server-side-fallback-2026-07-01"],
        fallbacks="default",
        system=SISTEM,
        output_config={"effort": "medium", "format": {"type": "json_schema", "schema": SKEMA}},
        messages=[{"role": "user", "content": prompt}],
    )
    if resp.stop_reason == "refusal":
        raise RuntimeError("Claude menolak meringkas transkrip ini")
    if resp.stop_reason == "max_tokens":
        raise RuntimeError("ringkasan terpotong (max_tokens)")
    text = next(b.text for b in resp.content if b.type == "text")
    return json.loads(text)


def tanpa_ai(ucapan, nama, temuan, tanggal):
    """Ringkasan sederhana dari perintah suara dan tanda tombol."""
    poin = [b["isi"] for b in temuan.get("penting", [])]
    n_kata = sum(len(u["teks"].split()) for u in ucapan)
    hadir = sorted({nama[u["pembicara"]] for u in ucapan})
    ringkasan = (f"Rapat dengan {len(hadir)} pembicara ({', '.join(hadir)}), sekitar {n_kata} kata. "
                 f"{len(temuan.get('keputusan', []))} keputusan dan {len(temuan.get('tugas', []))} tugas "
                 "ditemukan dari perintah suara dan tombol.") if ucapan else "Belum ada transkrip."
    return {
        "judul": f"Rapat {tanggal}",
        "ringkasan": ringkasan,
        "poin": poin,
        "keputusan": [{"isi": b["isi"], "detik": b["s"]} for b in temuan.get("keputusan", [])],
        "tugas": [{"isi": b["isi"], "pemilik": b.get("pemilik"), "tenggat": b.get("tenggat"), "detik": b["s"]}
                  for b in temuan.get("tugas", [])],
        "pertanyaan_terbuka": [b["isi"] for b in temuan.get("pertanyaan", [])],
    }


def tanya(pertanyaan, konteks, log=print):
    """Jawab pertanyaan dari banyak rapat sekaligus. konteks: teks transkrip berlabel rapat."""
    import anthropic

    client = anthropic.Anthropic()
    log(f"  bertanya ke {MODEL}...")
    resp = client.beta.messages.create(
        model=MODEL,
        max_tokens=16000,
        betas=["server-side-fallback-2026-07-01"],
        fallbacks="default",
        system=("Kamu menjawab pertanyaan tentang rapat-rapat pengguna hanya dari transkrip yang diberikan. "
                "Sebut rapat dan menit sumbernya, misalnya (Rapat 2026-12-03, 14:32). "
                "Bila jawabannya tidak ada di transkrip, katakan begitu. Bahasa Indonesia, singkat."),
        output_config={"effort": "medium"},
        messages=[{"role": "user", "content": f"<rapat>\n{konteks}\n</rapat>\n\nPertanyaan: {pertanyaan}"}],
    )
    if resp.stop_reason == "refusal":
        raise RuntimeError("Claude menolak pertanyaan ini")
    return "".join(b.text for b in resp.content if b.type == "text")
