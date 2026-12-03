"""Tes pendamping SIMAK. Jalankan dari folder simak/pendamping:

    python -m unittest discover -s tests -v
"""
import json
import os
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from simak import arah, demo, laporan, nada, pembicara, perintah, proses, statistik, vad  # noqa: E402

# Digest yang sama dikunci di firmware/test/test_vad/test_main.cpp
DIGEST = {"rendah": 1147997781, "sedang": 205349303, "tinggi": 647318105}


class TestVad(unittest.TestCase):
    def test_digest(self):
        s = vad.test_signal()
        for k, want in DIGEST.items():
            self.assertEqual(vad.fnv1a(vad.run(s, k)), want, k)

    def test_ledakan_terdeteksi_dan_hening_tidak(self):
        s = vad.test_signal()
        f = vad.run(s, "sedang")
        speech = np.array([sp for _, sp in f])
        fr = lambda t: int(t * 16000 / vad.FRAME)  # noqa: E731
        for a, b in [(1.2, 2.5), (4.7, 5.9), (9.7, 10.9)]:
            self.assertGreater(speech[fr(a):fr(b)].mean(), 0.95, (a, b))
        for a, b in [(0.0, 0.9), (3.6, 4.4), (8.6, 9.4), (11.5, 12.0)]:
            self.assertEqual(speech[fr(a):fr(b)].sum(), 0, (a, b))

    def test_hening_mutlak(self):
        self.assertFalse(any(sp for _, sp in vad.run([0] * 16000)))


class TestArah(unittest.TestCase):
    def test_tdoa_pecahan_dan_tanda(self):
        rng = np.random.default_rng(1)
        fs = 16000
        x = rng.normal(0, 3000, fs)
        for d in (-2.2, -0.7, 0.0, 0.4, 1.6):
            right = demo._tunda(x, d)
            st = np.stack([x, right], axis=1)
            fr = arah.per_bingkai(st, fs)
            tau = np.nanmedian(fr["tau"]) * fs
            self.assertAlmostEqual(tau, d, delta=0.1, msg=f"tunda {d}")
        # kanan tertinggal = suara dari kiri = sudut negatif
        self.assertLess(arah.ke_sudut(1.0 / fs), 0)


class TestNada(unittest.TestCase):
    def test_f0(self):
        fs = 16000
        t = np.arange(1024) / fs
        for f0 in (95, 140, 230):
            x = sum(np.sin(2 * np.pi * k * f0 * t) / k for k in range(1, 12))
            self.assertAlmostEqual(nada.f0_bingkai(x * 5000, fs), f0, delta=f0 * 0.03)


class TestDemo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp()
        cls.wav, cls.tr, cls.times = demo.buat(os.path.join(cls.tmp, "demo"))
        cls.folder = proses.proses(cls.wav, os.path.join(cls.tmp, "rapat"), ai=False, transkrip_json=cls.tr,
                                   log=lambda *_: None)
        with open(os.path.join(cls.folder, "data.json"), encoding="utf-8") as f:
            cls.d = json.load(f)

    def test_tiga_pembicara_dengan_nama_dari_perkenalan(self):
        self.assertEqual([p["nama"] for p in self.d["pembicara"]], ["Budi", "Rina", "Andi"])

    def test_cermin_dipisah_nada(self):
        p = self.d["pembicara"]
        self.assertAlmostEqual(p[0]["sudut"], p[2]["sudut"], delta=3)     # Budi dan Andi searah
        self.assertGreater(p[2]["f0"] / p[0]["f0"], 1.3)

    def test_giliran_cocok_dengan_naskah(self):
        nama = [p["nama"] for p in self.d["pembicara"]]
        benar = 0.0
        total = 0.0
        for (spk, *_), (a, b) in zip(demo.NASKAH, self.times):
            want = demo.ORANG[spk][0]
            total += b - a
            for ga, gb, gs in self.d["giliran"]:
                if nama[gs] == want:
                    benar += max(0.0, min(b, gb) - max(a, ga))
        self.assertGreater(benar / total, 0.97)

    def test_temuan(self):
        t = self.d["temuan"]
        tugas = {(x["pemilik"], x["tenggat"]) for x in t["tugas"]}
        self.assertIn(("Rina", "sebelum Jumat"), tugas)
        self.assertIn(("Rina", "besok pagi"), tugas)
        self.assertIn(("Andi", "hari Senin"), tugas)
        self.assertTrue(any("27 Desember" in x["isi"] for x in t["keputusan"]))
        penting = [x for x in t["penting"] if "lima belas juta" in x["isi"]]
        self.assertEqual(len(penting), 1)                                 # suara dan tombol menyatu
        self.assertEqual(penting[0]["sumber"], "suara+tombol")

    def test_memotong(self):
        p = self.d["statistik"]["pembicara"]
        self.assertEqual([x["memotong"] for x in p], [1, 0, 0])           # Budi menyela Rina di 34,1 s

    def test_berkas_laporan(self):
        for f in ("laporan.html", "catatan.md", "data.json", "audio.wav"):
            self.assertTrue(os.path.exists(os.path.join(self.folder, f)), f)
        with open(os.path.join(self.folder, "laporan.html"), encoding="utf-8") as f:
            h = f.read()
        self.assertNotIn("__DATA__", h)
        self.assertNotIn("</script><", h.split('id="data"')[1].split("</script>")[0])
        with open(os.path.join(self.folder, "catatan.md"), encoding="utf-8") as f:
            md = f.read()
        self.assertIn("## Tugas", md)
        self.assertIn("**Rina**", md)


class TestRekamanLain(unittest.TestCase):
    def test_wav_mono_48k(self):
        from simak import audio
        tmp = tempfile.mkdtemp()
        rng = np.random.default_rng(3)
        x = demo._suara(150, 3.0, rng) * 6000
        x48 = np.interp(np.arange(int(len(x) * 3)) / 48000, np.arange(len(x)) / 16000, x)
        sig = np.concatenate([np.zeros(48000), x48, np.zeros(48000)]) + rng.normal(0, 30, 48000 * 5)
        wav = os.path.join(tmp, "mono.wav")
        audio.tulis_wav(wav, 48000, sig)
        tr = os.path.join(tmp, "kosong.json")
        with open(tr, "w") as f:
            json.dump({"segmen": []}, f)
        folder = proses.proses(wav, os.path.join(tmp, "rapat"), ai=False, transkrip_json=tr, log=lambda *_: None)
        with open(os.path.join(folder, "data.json"), encoding="utf-8") as f:
            d = json.load(f)
        self.assertEqual(len(d["pembicara"]), 1)
        self.assertAlmostEqual(d["durasi"], 5.0, delta=0.05)
        g = d["giliran"]
        self.assertTrue(g and g[0][0] < 1.3 and g[-1][1] > 3.7)


class TestPerintah(unittest.TestCase):
    def u(self, teks, spk=0, s=0.0):
        return {"mulai": s, "selesai": s + 2, "pembicara": spk, "teks": teks}

    def test_perkenalan_bentrok_diabaikan(self):
        uc = [self.u("Saya Dimas.", 0), self.u("Nama saya Dimas juga.", 1), self.u("Halo, aku Sari.", 2)]
        self.assertEqual(perintah.perkenalan(uc), {2: "Sari"})

    def test_bukan_nama(self):
        uc = [self.u("Saya Kirim nanti ya."), self.u("Tolong Kita cek lagi.")]
        self.assertEqual(perintah.perkenalan(uc), {})
        self.assertIsNone(perintah.temukan(uc)["tugas"][0]["pemilik"])

    def test_sapaan(self):
        t = perintah.temukan([self.u("Tolong Pak Hendra kirim kontraknya hari Kamis.")])["tugas"][0]
        self.assertEqual((t["pemilik"], t["tenggat"]), ("Hendra", "hari Kamis"))

    def test_tombol_tanpa_ucapan(self):
        out = perintah.tanda_tombol([(125.0, "tugas")], [])
        self.assertEqual(out["tugas"][0]["isi"], "Ditandai pada 2:05")


class TestStatistik(unittest.TestCase):
    def test_seimbang(self):
        st = statistik.hitung([(0, 10, 0), (10.5, 20.5, 1)], 25)
        self.assertEqual(st["keseimbangan"], 100)
        self.assertEqual(st["pembicara"][0]["memotong"], 0)
        st = statistik.hitung([(0, 30, 0), (30.05, 32, 1)], 40)
        self.assertEqual(st["pembicara"][1]["memotong"], 1)
        self.assertLess(st["keseimbangan"], 50)

    def test_satu_orang(self):
        self.assertIsNone(statistik.hitung([(0, 10, 0)], 10)["keseimbangan"])


class TestGiliran(unittest.TestCase):
    def test_serpihan_tidak_menjembatani(self):
        hop = 0.032
        t = np.arange(200) * hop + hop / 2
        lab = np.full(200, -1)
        lab[10:60] = 0
        lab[62:66] = 1     # serpihan 0,13 s
        lab[75:150] = 1
        g = pembicara.giliran(lab, t, hop)
        self.assertEqual([s for _, _, s in g], [0, 1])
        self.assertGreater(g[1][0], 75 * hop - 0.05)


class TestLaporan(unittest.TestCase):
    def test_format_waktu(self):
        self.assertEqual(laporan._w(3725), "1:02:05")
        self.assertEqual(laporan._w(65), "01:05")


if __name__ == "__main__":
    unittest.main()
