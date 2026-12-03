"""python -m simak <perintah>

  impor      salin rekaman baru dari drive SIMAK, lalu proses semuanya
  proses     proses satu WAV (atau semua yang belum diproses)
  demo       buat rapat tiruan dan laporannya, tanpa perangkat
  nama       beri nama pembicara: simak nama R00007 S1=Budi S2=Rina
  tugas      daftar tugas yang belum selesai dari semua rapat
  selesai    tandai tugas selesai: simak selesai R00007#2
  cari       cari kata di semua transkrip
  tanya      tanya apa saja tentang rapat-rapatmu (Claude)
"""
import argparse
import glob
import os
import sys
import webbrowser

from . import demo, proses, pustaka, ringkas


def _rapat_dari_id(root, rid):
    for d in pustaka.semua_rapat(root):
        if d["id"] == rid or os.path.basename(d["_folder"]) == rid:
            return d
    return None


def _proses_satu(args, wav, root, nama=None):
    _, rap = pustaka.jalur(root)
    rid = os.path.splitext(os.path.basename(wav))[0]
    lama = pustaka.tugas_terbuka(root, kecuali=rid)
    return proses.proses(wav, rap, nama=nama, model=args.model, ai=not args.tanpa_ai, kepekaan=args.kepekaan,
                         tugas_lama=lama)


def main(argv=None):
    ap = argparse.ArgumentParser(prog="simak", description="Pendamping perekam rapat SIMAK")
    ap.add_argument("--pustaka", default=os.environ.get("SIMAK_PUSTAKA", pustaka.DEFAULT),
                    help=f"folder pustaka rapat (bawaan {pustaka.DEFAULT})")
    sub = ap.add_subparsers(dest="cmd", required=True)

    def opsi_proses(p):
        p.add_argument("--model", default="small", help="model Whisper: tiny, base, small, medium, large-v3")
        p.add_argument("--tanpa-ai", action="store_true", help="jangan kirim transkrip ke Claude")
        p.add_argument("--kepekaan", default="sedang", choices=["rendah", "sedang", "tinggi"])
        p.add_argument("--buka", action="store_true", help="buka laporan di browser setelah selesai")

    p = sub.add_parser("impor", help="salin dari drive SIMAK lalu proses")
    p.add_argument("drive", nargs="?", help="huruf drive atau folder, misalnya E:\\ (dicari otomatis)")
    p.add_argument("--hapus", action="store_true", help="hapus dari perangkat setelah tersalin utuh")
    opsi_proses(p)
    p = sub.add_parser("proses", help="proses WAV")
    p.add_argument("wav", nargs="*", help="berkas WAV; kosong = semua di pustaka yang belum diproses")
    p.add_argument("--transkrip", help="pakai transkrip JSON ini (format transkrip.json)")
    opsi_proses(p)
    p = sub.add_parser("demo", help="rapat tiruan tanpa perangkat")
    p.add_argument("--ai", action="store_true", help="ringkas naskah demo dengan Claude")
    p.add_argument("--buka", action="store_true")
    p = sub.add_parser("nama", help="beri nama pembicara")
    p.add_argument("rapat")
    p.add_argument("pasangan", nargs="+", help="S1=Budi S2=Rina")
    opsi_proses(p)
    sub.add_parser("tugas", help="tugas terbuka")
    p = sub.add_parser("selesai", help="tandai tugas selesai")
    p.add_argument("id", nargs="+")
    p = sub.add_parser("cari", help="cari di transkrip")
    p.add_argument("kata")
    p = sub.add_parser("tanya", help="tanya tentang rapat")
    p.add_argument("pertanyaan")
    args = ap.parse_args(argv)
    root = args.pustaka

    if args.cmd == "demo":
        rek, rap = pustaka.jalur(root)
        wav, tr, _ = demo.buat(os.path.join(root, "demo"))
        folder = proses.proses(wav, rap, ai=args.ai, transkrip_json=tr)
        _buka(folder, args.buka)
    elif args.cmd == "impor":
        drive = args.drive or pustaka.cari_drive()
        if not drive:
            sys.exit("Drive SIMAK tidak ditemukan. Colokkan perangkat ke USB, atau sebut drivenya: simak impor E:\\")
        print(f"Impor dari {drive}")
        baru = pustaka.impor(drive, root, hapus=args.hapus)
        print(f"{len(baru)} rekaman baru. Jam perangkat disetel.")
        folder = None
        for wav in baru:
            folder = _proses_satu(args, wav, root)
        if folder:
            _buka(folder, args.buka)
    elif args.cmd == "proses":
        rek, rap = pustaka.jalur(root)
        wavs = args.wav or [w for w in sorted(glob.glob(os.path.join(rek, "R*.wav")))
                            if not _rapat_dari_id(root, os.path.splitext(os.path.basename(w))[0])]
        if not wavs:
            print("Tidak ada rekaman yang belum diproses.")
        folder = None
        for wav in wavs:
            if args.transkrip:
                folder = proses.proses(wav, rap, model=args.model, ai=not args.tanpa_ai, kepekaan=args.kepekaan,
                                       transkrip_json=args.transkrip,
                                       tugas_lama=pustaka.tugas_terbuka(root, kecuali=os.path.splitext(os.path.basename(wav))[0]))
            else:
                folder = _proses_satu(args, wav, root)
        if folder:
            _buka(folder, args.buka)
    elif args.cmd == "nama":
        d = _rapat_dari_id(root, args.rapat)
        if not d:
            sys.exit(f"Rapat {args.rapat} tidak ditemukan")
        nama = {}
        for pair in args.pasangan:
            k, _, v = pair.partition("=")
            if not k.upper().startswith("S") or not k[1:].isdigit() or not v:
                sys.exit(f"Format salah: {pair}. Contoh: S1=Budi")
            nama[int(k[1:]) - 1] = v
        wav = os.path.join(d["_folder"], "audio.wav")
        rek, _ = pustaka.jalur(root)
        src = os.path.join(rek, d["id"] + ".wav")
        tr = os.path.join(d["_folder"], "transkrip.json")
        if not os.path.exists(src):
            demo_src = os.path.join(root, "demo", d["id"] + ".wav")
            src = demo_src if os.path.exists(demo_src) else wav
            demo_tr = os.path.join(root, "demo", d["id"] + ".transkrip.json")
            if os.path.exists(demo_tr):
                tr = demo_tr
        folder = proses.proses(src, os.path.dirname(d["_folder"]), nama=nama, model=args.model, ai=not args.tanpa_ai,
                               kepekaan=args.kepekaan, transkrip_json=tr if os.path.exists(tr) else None,
                               tugas_lama=pustaka.tugas_terbuka(root, kecuali=d["id"]))
        _buka(folder, args.buka)
    elif args.cmd == "tugas":
        items = pustaka.tugas_terbuka(root, batas=1000)
        if not items:
            print("Tidak ada tugas terbuka.")
        for t in items:
            print(f"[{t['id']}] {t['isi']}" + (f"  ({t['pemilik']})" if t.get("pemilik") else "") + f"  · {t['rapat']}")
    elif args.cmd == "selesai":
        pustaka.tandai_selesai(root, args.id)
        print(f"{len(args.id)} tugas ditandai selesai.")
    elif args.cmd == "cari":
        hits = pustaka.cari(root, args.kata)
        for d, u, siapa in hits:
            print(f"{d['mulai'].replace('T', ' ')}  {int(u['mulai'] // 60):02d}:{int(u['mulai'] % 60):02d}  {siapa}: {u['teks']}")
        print(f"{len(hits)} hasil")
    elif args.cmd == "tanya":
        ctx = pustaka.konteks_tanya(root)
        if not ctx.strip():
            sys.exit("Belum ada transkrip di pustaka.")
        print(ringkas.tanya(args.pertanyaan, ctx))


def _buka(folder, buka):
    path = os.path.join(folder, "laporan.html")
    print(f"\nLaporan: {path}")
    if buka:
        webbrowser.open("file://" + os.path.abspath(path))


if __name__ == "__main__":
    main()
