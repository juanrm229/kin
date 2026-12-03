"""Satu rekaman masuk, satu folder rapat keluar: data.json, catatan.md, laporan.html."""
import datetime as dt
import json
import os
import shutil

import numpy as np

from . import arah, audio, nada, pembicara, perintah, ringkas, statistik, transkrip, vad
from . import laporan

HOP_S = arah.HOP / 16000


def aktif_per_bingkai(mono, fs, kepekaan="sedang"):
    """VAD 20 ms -> (bool per bingkai arah (HOP 32 ms, jendela 64 ms), waktu bingkai VAD yang bersuara)."""
    flags = vad.run(mono.tolist(), kepekaan)
    speech = np.array([s for _, s in flags], dtype=bool)
    voiced = np.array([v for v, _ in flags], dtype=bool)
    voiced_t = (np.where(voiced)[0] * vad.FRAME + vad.FRAME / 2) / fs
    n_fr = max(0, (len(mono) - arah.WIN) // arah.HOP + 1)
    out = np.zeros(n_fr, dtype=bool)
    for k in range(n_fr):
        a = (k * arah.HOP) // vad.FRAME
        b = (k * arah.HOP + arah.WIN) // vad.FRAME
        out[k] = speech[a:b + 1].mean() >= 0.5 if b > a else False
    return out, voiced_t


def _tanggal(info, wav):
    ep = info.get("epoch") or 0
    if ep > 1_600_000_000:
        return dt.datetime.fromtimestamp(ep), bool(info.get("waktu_pasti", True))
    return dt.datetime.fromtimestamp(os.path.getmtime(wav)), False


def proses(wav, keluar_root, nama=None, model="small", ai=True, kepekaan="sedang",
           transkrip_json=None, tugas_lama=None, log=print):
    """Proses satu WAV. Kembalikan path folder rapat."""
    fs, data = audio.baca_wav(wav)
    if data.shape[1] > 2:
        data = data[:, :2]
    if fs != 16000:   # rekaman dari perekam lain: samakan ke 16 kHz (VAD, arah, dan Whisper memakainya)
        n_baru = int(len(data) * 16000 / fs)
        x_lama = np.arange(len(data)) / fs
        x_baru = np.arange(n_baru) / 16000
        data = np.stack([np.interp(x_baru, x_lama, data[:, c]) for c in range(data.shape[1])], axis=1).astype(np.int16)
        log(f"  {fs} Hz diubah ke 16000 Hz")
        fs = 16000
    events = audio.baca_sidecar(os.path.splitext(wav)[0] + ".jsonl")
    info = audio.info_mulai(events)
    if info.get("tukar"):
        data = data[:, ::-1]
    jarak = float(info.get("jarak_mm", 59)) / 1000
    durasi = len(data) / fs
    mulai, pasti = _tanggal(info, wav)
    rid = os.path.splitext(os.path.basename(wav))[0]
    folder = os.path.join(keluar_root, f"{mulai:%Y-%m-%d_%H%M}_{rid}")
    os.makedirs(folder, exist_ok=True)
    log(f"{rid}: {durasi / 60:.1f} menit, {data.shape[1]} kanal, mulai {mulai:%d %b %Y %H:%M}"
        + ("" if pasti else " (jam perangkat belum disetel)"))

    mono = data.mean(axis=1).astype(np.int16) if data.shape[1] > 1 else data[:, 0]
    aktif, bersuara_t = aktif_per_bingkai(mono, fs, kepekaan)
    log(f"  suara {aktif.mean():.0%} dari rekaman")

    if data.shape[1] >= 2:
        fr = arah.per_bingkai(data, fs, aktif, jarak)
        f0 = nada.per_bingkai(mono, fs, aktif)
        label, spk = pembicara.kelompokkan(fr, f0, aktif, fs)
        t = fr["t"]
    else:
        n_fr = len(aktif)
        t = (np.arange(n_fr) * arah.HOP + arah.WIN / 2) / fs
        label = np.where(aktif, 0, -1)
        spk = [{"tau": 0.0, "f0": None}]
    for s in spk:
        s["sudut"] = round(float(arah.ke_sudut(s["tau"], jarak)), 1)
    gil = pembicara.rapikan(pembicara.giliran(label, t, HOP_S), bersuara_t)
    log(f"  {len(spk)} pembicara, {len(gil)} giliran")

    # transkrip
    tr = None
    if transkrip_json:
        with open(transkrip_json, encoding="utf-8") as f:
            tr = json.load(f)
    else:
        try:
            tr = transkrip.transkrip(mono, fs, model=model, cache=os.path.join(folder, "transkrip.json"), log=log)
        except transkrip.TidakTersedia as e:
            log(f"  {e}. Laporan dibuat tanpa transkrip.")
    ucapan = transkrip.ke_ucapan(tr, label, t, HOP_S) if tr else []

    # nama: dari argumen > dari data lama > dari perkenalan "saya Budi"
    lama = {}
    data_path = os.path.join(folder, "data.json")
    if os.path.exists(data_path):
        with open(data_path, encoding="utf-8") as f:
            lama = json.load(f)
    nm = {int(k): v for k, v in perintah.perkenalan(ucapan).items()}
    nm.update({int(k): v for k, v in lama.get("nama_manual", {}).items()})
    manual = {int(k): v for k, v in lama.get("nama_manual", {}).items()}
    for k, v in (nama or {}).items():
        nm[int(k)] = v
        manual[int(k)] = v
    nama_list = [nm.get(i, f"S{i + 1}") for i in range(len(spk))]
    nama_map = dict(enumerate(nama_list))

    temuan = perintah.temukan(ucapan, nama_map)
    temuan = perintah.gabung(temuan, perintah.tanda_tombol(audio.tanda(events), ucapan, nama_map))

    st = statistik.hitung(gil, durasi, ucapan, len(spk))
    tanggal = f"{mulai:%Y-%m-%d %H:%M}"
    notulen = None
    if ai and ucapan:
        try:
            notulen = ringkas.dengan_claude(ucapan, nama_list, temuan, log=log)
            notulen["oleh"] = ringkas.MODEL
        except Exception as e:  # noqa: BLE001 - ringkasan AI tidak boleh menggagalkan laporan
            log(f"  ringkasan AI dilewati: {type(e).__name__}: {e}")
    if notulen is None:
        notulen = ringkas.tanpa_ai(ucapan, nama_list, temuan, tanggal)
        notulen["oleh"] = "tanpa AI"

    # audio untuk diputar di laporan: salin di samping laporan (relatif, tetap jalan bila folder dipindah)
    wav_lokal = os.path.join(folder, "audio.wav")
    if not os.path.exists(wav_lokal) or os.path.getsize(wav_lokal) != os.path.getsize(wav):
        shutil.copyfile(wav, wav_lokal)

    hasil = {
        "versi": 1,
        "id": rid,
        "mulai": mulai.isoformat(timespec="minutes"),
        "waktu_pasti": pasti,
        "durasi": round(durasi, 1),
        "jarak_mm": jarak * 1000,
        "pembicara": [dict(s, nama=nama_list[i], slot=i % len(laporan.WARNA)) for i, s in enumerate(spk)],
        "nama_manual": {str(k): v for k, v in manual.items()},
        "giliran": gil,
        "ucapan": ucapan,
        "tanda": audio.tanda(events),
        "jeda": audio.jeda(events),
        "temuan": temuan,
        "statistik": st,
        "saran": statistik.saran(st, nama_list),
        "notulen": notulen,
        "tugas_lama": tugas_lama or [],
        "transkrip": bool(tr),
    }
    with open(data_path, "w", encoding="utf-8") as f:
        json.dump(hasil, f, ensure_ascii=False, indent=1, default=float)
    with open(os.path.join(folder, "catatan.md"), "w", encoding="utf-8") as f:
        f.write(laporan.markdown(hasil))
    with open(os.path.join(folder, "laporan.html"), "w", encoding="utf-8") as f:
        f.write(laporan.html(hasil))
    log(f"  selesai: {os.path.join(folder, 'laporan.html')}")
    return folder
