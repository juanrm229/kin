"""Detektor suara (VAD) acuan. firmware/src/vad.cpp menyalin aturan ini bilangan demi bilangan.

Semua hitungan memakai bilangan bulat, jadi hasilnya sama persis di laptop dan di ESP32-S3.
Tes `test_vad.py` dan `firmware/test/test_vad` mengunci keduanya ke digest yang sama.

Satu bingkai = 320 sampel mono (20 ms pada 16 kHz).
Energi diukur dari selisih sampel (x[n] - x[n-1]), bukan sampelnya langsung. Selisih menekan
dengung rendah (AC, kipas, ketukan meja) dan menonjolkan pita bicara 300 Hz sampai 3 kHz.
"""

FRAME = 320
NOISE_MIN = 50
NOISE_INIT = 2000

# kepekaan -> (K dalam Q4: suara bila e*16 > noise*K, energi minimum)
KEPEKAAN = {
    "rendah": (160, 1500),   # 10x di atas derau
    "sedang": (96, 400),     # 6x
    "tinggi": (64, 150),     # 4x
}
HANG = 15        # bingkai (300 ms) suara dianggap masih berlangsung setelah bingkai bersuara terakhir
ATTACK_MASK = 0x3F
ATTACK_MIN = 4   # bicara dimulai bila >= 4 dari 6 bingkai terakhir bersuara

U64 = (1 << 64) - 1
U32 = (1 << 32) - 1


class Vad:
    def __init__(self, kepekaan="sedang"):
        self.k_q4, self.e_min = KEPEKAAN[kepekaan]
        self.noise = NOISE_INIT
        self.prev = 0
        self.hist = 0
        self.hang = 0
        self.speech = False

    def frame(self, samples):
        """Proses satu bingkai (FRAME sampel int16). Kembalikan (bersuara, bicara)."""
        acc = 0
        prev = self.prev
        for x in samples:
            d = x - prev
            acc += d * d
            prev = x
        self.prev = prev
        e = (acc & U64) // FRAME

        voiced = e * 16 > self.noise * self.k_q4 and e > self.e_min
        n = self.noise
        if not voiced:
            if e < n:
                n -= (n - e) >> 3       # turun cepat
            else:
                n += (e - n) >> 9       # naik pelan (konstanta waktu ±10 s): suku kata pelan tidak ikut terserap
        elif e > n:
            n += (e - n) >> 12          # sangat pelan saat bicara: kipas yang baru menyala tetap terserap
        self.noise = max(n, NOISE_MIN)

        self.hist = ((self.hist << 1) | int(voiced)) & 0xFF
        if self.speech:
            if voiced:
                self.hang = HANG
            elif self.hang > 0:
                self.hang -= 1
            if self.hang == 0:
                self.speech = False
        elif bin(self.hist & ATTACK_MASK).count("1") >= ATTACK_MIN:
            self.speech = True
            self.hang = HANG
        return voiced, self.speech


def run(samples, kepekaan="sedang"):
    """Jalankan VAD pada deretan sampel int16 mono. Kembalikan daftar (bersuara, bicara) per bingkai."""
    vad = Vad(kepekaan)
    out = []
    for i in range(0, len(samples) - FRAME + 1, FRAME):
        out.append(vad.frame(samples[i:i + FRAME]))
    return out


def fnv1a(flags):
    """Digest FNV-1a 32 bit dari keluaran VAD: satu byte per bingkai, bit0 bersuara, bit1 bicara."""
    h = 0x811C9DC5
    for voiced, speech in flags:
        h ^= int(voiced) | (int(speech) << 1)
        h = (h * 0x01000193) & U32
    return h


def test_signal(seconds=12):
    """Sinyal uji bersama dengan firmware: derau LCG ditambah ledakan 'suara' gigi gergaji.

    Gigi gergaji kaya harmonik seperti pita suara. Amplitudonya naik turun per 125 ms (suku kata).

    Hanya memakai bilangan bulat supaya C++ bisa membuat sinyal yang sama tanpa berkas data.
    Jadwal: (mulai detik, selesai detik, amplitudo, periode sampel).
    """
    bursts = [(1.0, 2.6, 2400, 73), (3.0, 3.12, 3000, 61), (4.5, 7.0, 1800, 97),
              (7.15, 8.0, 900, 45), (9.5, 11.0, 5000, 80)]
    x = 12345
    out = []
    n_total = seconds * 16000
    for n in range(n_total):
        x = (x * 1664525 + 1013904223) & U32
        s = (((x >> 16) & 0x3FF) - 512) // 8          # derau +-64
        if n >= 6 * 16000 and n < 6 * 16000 + 8000:
            s *= 6                                      # kipas menyala sebentar di tengah ledakan ketiga
        for a, b, amp, per in bursts:
            if a * 16000 <= n < b * 16000:
                saw = (2 * amp * (n % per)) // per - amp
                env = 1 + ((n // 2000) % 3)             # suku kata: amplitudo naik turun
                s += saw * env // 3
        out.append(max(-32768, min(32767, s)))
    return out
