// KIN world engine v1 — reference implementation.
//
// This file is the source of truth for how a KIN lives. The firmware
// (firmware/src/world.cpp) implements the exact same rules with the same
// integer math, so a seed plus the same list of actions gives the same life
// on a real device, in the browser simulator, and in the tests.
// The rules are described in plain language in docs/07-dunia-kin.md.
//
// Time unit: minutes since 2026-01-01 00:00 in the owner's local time.
// All strings are ASCII so they render with the firmware's built-in font.

export const VERSION = 1;

// [name, note, pool]
// pools: 0 teh, 1 duduk, 2 jalan, 3 tidur, 4 gerak, 5 temuan, 6 musim, 7 titipan
export const OBJ = [
  ['cangkir enamel', 'Ada bekas teh di bibirnya.', 0],
  ['sendok seng', 'Bengkok sedikit. Masih dipakai tiap pagi.', 0],
  ['toples gula', 'Tutupnya berbunyi klik kalau ditutup pelan.', 0],
  ['bangku pendek', 'Satu kaki lebih pendek. Kami ganjal dengan kertas.', 1],
  ['bantal tambal', 'Tambalannya berbentuk bulan sabit.', 1],
  ['selimut kotak', 'Kotak birunya tinggal tiga.', 1],
  ['daun ketapang', 'Merah di ujung, masih hijau di tengah.', 2],
  ['batu licin', 'Pas di genggaman. Hangat kalau kena matahari.', 2],
  ['ranting bercabang', 'Kalau dibalik, mirip huruf Y.', 2],
  ['lentera kecil', 'Nyalanya muat di telapak tangan.', 3],
  ['bintang kertas', 'Lipatan terakhirnya miring.', 3],
  ['jam pasir', 'Pasirnya selalu habis sebelum aku mengantuk.', 3],
  ['tiket dermaga', 'Tintanya luntur. Jam berangkat masih terbaca.', 4],
  ['kerang pucat', 'Kalau ditempel ke telinga, terdengar hujan.', 4],
  ['peta lipat', 'Ada jalan yang kugambar sendiri dengan pensil.', 4],
  ['kancing kayu', 'Kutemukan di sela papan lantai.', 5],
  ['kunci kecil', 'Belum tahu pintunya yang mana.', 5],
  ['amplop tanpa nama', 'Isinya cuma gambar jendela.', 5],
  ['payung kecil', 'Datang di hari hujan pertama. Gagangnya bambu.', 6],
  ['perahu kertas', 'Titipan teman. Lambungnya ditulisi nama sungai.', 7],
  ['bulu camar', 'Titipan teman. Masih bau garam.', 7],
  ['kartu pos senja', 'Titipan teman. Gambarnya jembatan saat matahari turun.', 7],
];
export const NOBJ = OBJ.length; // 22
export const POOL_SRC = [0, 0, 0, 0, 1, 2, 3, 4];
export const SRC_NAMES = ['ritual', 'jalan bersama', 'temuan', 'musim', 'titipan'];
export const NAMES = ['Laut', 'Senja', 'Kabut', 'Rimba', 'Pasir', 'Bulan', 'Embun', 'Ombak',
  'Tanjung', 'Teluk', 'Ilalang', 'Gerimis', 'Pelangi', 'Damar', 'Kenari', 'Sagu'];

export const K = { PINDAHAN: 0, MUSEUM: 1, MIMPI: 2, SURAT: 3, PULANG: 4, JALAN: 5, LINK: 6, MUSIM: 7, KAPSUL: 8 };
export const KIND_NAMES = ['Pindahan', 'Museum', 'Mimpi', 'Surat', 'Kepulangan', 'Jalan bersama', 'Soul Link', 'Musim', 'Kapsul waktu'];

export const RITUALS = ['Seduh teh', 'Duduk bersama', 'Jalan sebentar', 'Tidurkan'];
export const RIT_SAY = ['Dua cangkir. Yang dekat jendela untukmu.', 'Kita duduk sampai air di talang berhenti.',
  'Sepatunya sudah di depan pintu.', 'Lampu kamar kupadamkan dulu.'];
export const NOT_SLEEPY = 'Belum mengantuk. Matahari masih tinggi.';
const RIT_HOME = ['minum teh', 'duduk bersama', 'jalan sebentar', 'tidur nyenyak'];
export const REPLIES = ['Aku juga kangen.', 'Ceritakan yang lucu.', 'Pelan-pelan saja.'];
const TONE_LINES = ['Terima kasih sudah sering pulang.', 'Aku latihan bersiul. Belum berhasil, tapi burung di talang menoleh.',
  'Hari ini pelan. Aku suka hari yang pelan.'];
const LETTERS = ['Kuseduh satu cangkir lagi. Aku ingat kamu suka menunggu sampai hangat.',
  'Bangkunya kugeser sedikit. Sekarang dua pasang kaki bisa kena matahari.',
  'Tadi aku lewat dermaga. Ada papan yang berbunyi persis seperti langkahmu.',
  'Aku menghitung genteng yang bocor. Tinggal satu. Kubiarkan, bunyinya enak.'];
const DREAMS = ['Di tidurku, uap dari %o menjadi tangga.', 'Aku bermimpi %o hanyut pelan sampai ke bulan.',
  'Dalam mimpi, %o bisa bicara. Suaranya mirip suaramu.', 'Aku bermimpi kamar ini punya pintu kedua. Di depannya ada %o.',
  'Semalam %o dari seorang teman muncul di mimpiku. Kami berlayar di atas meja.'];
export const CAPSULES = ['Semoga kamu masih jalan pagi.', 'Ingat hari ini, dan bahwa kita baik-baik saja.', 'Apa pun yang terjadi, pulang dulu.'];
export const QUESTIONS = ['Di mana rumah?', 'Apa yang paling diingat?', 'Kamu takut lupa?', 'Kalau aku pergi lama?'];
export const ACTIVITIES = ['tidur', 'menunggu air panas', 'membaca di jendela', 'merapikan rak', 'menyiram tanaman', 'menulis surat'];

const AWAY_MIN = 2160;      // 36 jam tanpa interaksi = pergi
const DUST_MIN = 43200;     // 30 hari tidak dipegang = berdebu
const CAPSULE_MIN = 43200;  // kapsul terbuka 30 hari kemudian
const MAX_CATCHUP_DAYS = 60;
const NONE16 = 65535;
export const FRIEND_SIM_SEED = 0x4b494e00; // teman contoh di simulator; seed % 16 = 0 -> "Laut"

// ---------- integer helpers (must match firmware) ----------
export function mix(seed, ...xs) {
  let x = seed >>> 0;
  for (const v of xs) {
    x = (x ^ ((v + 0x9e3779b9 + (x << 6) + (x >>> 2)) | 0)) >>> 0;
    x = Math.imul(x ^ (x >>> 16), 0x85ebca6b) >>> 0;
    x = Math.imul(x ^ (x >>> 13), 0xc2b2ae35) >>> 0;
    x = (x ^ (x >>> 16)) >>> 0;
  }
  return x;
}
const fdiv = (a, b) => Math.floor(a / b);
export const dayOf = t => fdiv(t, 1440);
export const hourOf = t => fdiv(t % 1440, 60);

// days since 2026-01-01 -> [year, month 1-12, day]
export function dateOf(D) {
  let z = D + 20454 + 719468;
  const era = fdiv(z, 146097), doe = z - era * 146097;
  const yoe = fdiv(doe - fdiv(doe, 1460) + fdiv(doe, 36524) - fdiv(doe, 146096), 365);
  const doy = doe - (365 * yoe + fdiv(yoe, 4) - fdiv(yoe, 100));
  const mp = fdiv(5 * doy + 2, 153);
  const d = doy - fdiv(153 * mp + 2, 5) + 1;
  const m = mp < 10 ? mp + 3 : mp - 9;
  return [yoe + era * 400 + (m <= 2 ? 1 : 0), m, d];
}
// [year, month, day, hour, minute] -> minutes since 2026-01-01
export function minutesFrom(y, mo, d, h = 0, mi = 0) {
  y -= mo <= 2 ? 1 : 0;
  const era = fdiv(y, 400), yoe = y - era * 400;
  const doy = fdiv(153 * (mo + (mo > 2 ? -3 : 9)) + 2, 5) + d - 1;
  const doe = yoe * 365 + fdiv(yoe, 4) - fdiv(yoe, 100) + doy;
  const days = era * 146097 + doe - 719468 - 20454;
  return days * 1440 + h * 60 + mi;
}
export function isWet(D) { const m = dateOf(D)[1]; return m >= 11 || m <= 5; }
export function isRainy(W, D) { return mix(W.seed, D, 77) % 100 < (isWet(D) ? 60 : 22); }

// ---------- state ----------
export function newWorld(seed, birth) {
  const W = {
    v: VERSION, seed: seed >>> 0, birth, t: birth, last: birth,
    warmth: 3, rest: 3, rit: [0, 0, 0, 0], ritDay: [NONE16, NONE16, NONE16, NONE16],
    museum: Array.from({ length: NOBJ }, () => ({ n: 0, day: 0, src: 0, touch: 0 })),
    diary: [], forgot: 0,
    moveMin: 0, moveFinds: 0, moveTotal: 0,
    linkDay: NONE16, linkN: 0, tone: [0, 0, 0],
    cap: { on: 0, msg: 0, due: 0, made: 0 },
    away: [], awayLetters: 0, awayMore: 0, rainSeason: 0, name: (seed >>> 0) % 16,
  };
  entry(W, K.PINDAHAN, 0, 0, 0, 0, 0);
  return W;
}
export const relDay = (W, t) => dayOf(t) - dayOf(W.birth) + 1;
export const owned = W => { const r = []; for (let k = 0; k < NOBJ; k++) if (W.museum[k].n) r.push(k); return r; };
function entry(W, kind, a, b, c, d, flags) {
  W.diary.unshift({ t: W.t, kind, a, b, c, d, flags });
  if (W.diary.length > 12) { W.diary.pop(); W.forgot = Math.min(65535, W.forgot + 1); }
}
function nextFree(W, pool) { for (let k = 0; k < NOBJ; k++) if (OBJ[k][2] === pool && !W.museum[k].n) return k; return -1; }
function keep(W, k, src, silent) {
  const m = W.museum[k];
  if (m.n) { m.n = Math.min(255, m.n + 1); m.touch = W.t; return false; }
  m.n = 1; m.day = dayOf(W.t); m.src = src; m.touch = W.t;
  if (!silent) entry(W, K.MUSEUM, k, 0, 0, 0, 0);
  return true;
}
function pushAway(W, k) { if (W.away.length < 2) W.away.push(k); else W.awayMore = 1; }
function favObject(W) { let f = -1; for (let k = 0; k < NOBJ; k++) if (W.museum[k].n && (f < 0 || W.museum[k].n > W.museum[f].n)) f = k; return f; }

function touch(W) {
  if (W.t - W.last >= AWAY_MIN) {
    const days = Math.min(255, fdiv(W.t - W.last, 1440));
    entry(W, K.PULANG, days, W.awayLetters, W.away.length > 0 ? W.away[0] + 1 : 0, W.away.length > 1 ? W.away[1] + 1 : 0, W.awayMore ? 8 : 0);
    W.away = []; W.awayLetters = 0; W.awayMore = 0;
  }
  W.last = W.t;
}

function morning(W, D) {
  const away = W.t - W.last >= AWAY_MIN;
  const [y, m] = dateOf(D);
  const wet = m >= 11 || m <= 5;
  if (wet && isRainy(W, D)) {
    const season = m >= 11 ? y : y - 1;
    if (W.rainSeason !== season) {
      W.rainSeason = season;
      const isNew = keep(W, 18, 3, true);
      if (away) { if (isNew) pushAway(W, 18); } else entry(W, K.MUSIM, 18, 0, 0, 0, 0);
    }
  }
  if (away) {
    if (mix(W.seed, D, 3) % 2 === 0) { const k = nextFree(W, 5); if (k >= 0) { keep(W, k, 2, true); pushAway(W, k); } }
    if (mix(W.seed, D, 4) % 3 === 0) W.awayLetters = Math.min(9, W.awayLetters + 1);
    return;
  }
  const own = owned(W);
  if (!own.length) return;
  let recent = -1;
  for (const k of own) if (W.museum[k].day === D - 1) { recent = k; break; }
  if (recent >= 0 || mix(W.seed, D, 5) % 2 === 0) {
    const k = recent >= 0 ? recent : own[mix(W.seed, D, 6) % own.length];
    const tpl = W.museum[k].src === 4 ? 4 : mix(W.seed, D, 7) % 4;
    entry(W, K.MIMPI, k, tpl, 0, 0, 0);
  }
  if (D % 3 === 0) {
    let ti = 0; for (let i = 1; i < 3; i++) if (W.tone[i] > W.tone[ti]) ti = i;
    entry(W, K.SURAT, mix(W.seed, D, 8) % 4, W.tone[ti] > 0 ? ti + 1 : 0, favObject(W) + 1, 0, 1);
  }
}

// Bring the world forward to `now`. Safe to call with an older time (no-op).
export function advance(W, now) {
  if (now <= W.t) return;
  const t0 = W.t;
  const q = fdiv(now, 360) - fdiv(t0, 360);
  W.warmth = Math.max(0, W.warmth - q); W.rest = Math.max(0, W.rest - q);
  let a = fdiv(t0 - 360, 1440) + 1;
  const b = fdiv(now - 360, 1440);
  if (b - a + 1 > MAX_CATCHUP_DAYS) a = b - MAX_CATCHUP_DAYS + 1;
  for (let D = a; D <= b; D++) { W.t = D * 1440 + 360; morning(W, D); }
  if (dayOf(now) > dayOf(t0)) { W.moveMin = 0; W.moveFinds = 0; }
  W.t = now;
  if (W.cap.on && W.t >= W.cap.due) {
    entry(W, K.KAPSUL, W.cap.msg, W.cap.made & 255, W.cap.made >> 8, 0, 0);
    W.cap.on = 0;
  }
}

// ---------- actions (each brings time forward first) ----------
export function poke(W, now) { advance(W, now); touch(W); }

export function ritual(W, now, i) {
  advance(W, now); touch(W);
  const h = hourOf(W.t);
  if (i === 3 && h >= 5 && h < 19) return { code: 1, kept: -1 };
  W.rit[i] = Math.min(65535, W.rit[i] + 1);
  if (i === 0) W.warmth = 5;
  if (i === 1) W.rest = Math.min(5, W.rest + 2);
  if (i === 2) { W.rest = Math.min(5, W.rest + 1); W.warmth = Math.min(5, W.warmth + 1); }
  if (i === 3) W.rest = 5;
  const D = dayOf(W.t);
  let kept = -1;
  if (W.ritDay[i] !== D) {
    W.ritDay[i] = D;
    const k = nextFree(W, i);
    if (k >= 0 && (owned(W).length === 0 || mix(W.seed, D, i, 9) % 3 !== 0)) { keep(W, k, 0, false); kept = k; }
  }
  return { code: 0, kept };
}

export function move(W, now, minutes) {
  advance(W, now); touch(W);
  minutes = Math.max(0, Math.min(255, minutes | 0));
  W.moveMin = Math.min(600, W.moveMin + minutes);
  W.moveTotal += minutes;
  W.rest = Math.min(5, W.rest + 1);
  const found = [];
  while (W.moveMin >= (W.moveFinds + 1) * 30 && W.moveFinds < 2) {
    W.moveFinds++;
    const k = nextFree(W, 4);
    if (k >= 0) { keep(W, k, 1, true); entry(W, K.JALAN, W.moveFinds * 30, k, 0, 0, 0); found.push(k); }
  }
  return found;
}

export function giftFor(seed, D) { return 19 + mix(seed, D, 0x51) % 3; }

export function link(W, now, friendName, gift) {
  advance(W, now); touch(W);
  const D = dayOf(W.t);
  if (W.linkDay === D) return { code: 1, given: -1 };
  let given = -1;
  for (let k = 0; k < NOBJ; k++) if (W.museum[k].n && (given < 0 || W.museum[k].touch > W.museum[given].touch)) given = k;
  keep(W, gift, 4, true);
  entry(W, K.LINK, gift, friendName & 15, given + 1, 0, 0);
  W.linkDay = D; W.linkN = Math.min(65535, W.linkN + 1);
  return { code: 0, given };
}

export function openObject(W, now, k) {
  advance(W, now); touch(W);
  const m = W.museum[k];
  if (!m || !m.n) return false;
  const dusty = W.t - m.touch > DUST_MIN;
  m.n = Math.min(255, m.n + 1); m.touch = W.t;
  return dusty;
}

export function firstUnanswered(W) { return W.diary.findIndex(e => e.kind === K.SURAT && (e.flags & 1)); }

export function reply(W, now, idx, tone) {
  advance(W, now); touch(W);
  const e = W.diary[idx];
  if (!e || e.kind !== K.SURAT || !(e.flags & 1)) return false;
  e.flags = (e.flags & ~1) | ((tone + 1) << 1);
  W.tone[tone] = Math.min(65535, W.tone[tone] + 1);
  return true;
}

export function capsule(W, now, msg) {
  advance(W, now); touch(W);
  if (W.cap.on) return false;
  W.cap = { on: 1, msg, due: W.t + CAPSULE_MIN, made: relDay(W, W.t) };
  return true;
}

export function ask(W, now, i) {
  advance(W, now); touch(W);
  if (i === 0) {
    let f = 0; for (let j = 1; j < 4; j++) if (W.rit[j] > W.rit[f]) f = j;
    return W.rit[f] ? 'Di tempat aku bisa ' + RIT_HOME[f] + ' dan ada yang hafal letak gelasnya.' : 'Aku baru pindah. Tanya lagi setelah kita minum teh.';
  }
  if (i === 1) {
    const f = favObject(W);
    return f < 0 ? 'Rakku masih kosong. Ingatanku masih ringan.' : cap1(OBJ[f][0]) + '. Sudah ' + W.museum[f].n + ' kali kupegang. ' + OBJ[f][1];
  }
  if (i === 2) return 'Buku harianku cuma muat 12 halaman. ' + (W.forgot ? W.forgot + ' sudah terlepas.' : 'Belum ada yang terlepas.') + ' Tapi benda di rak tidak pernah hilang, dan benda ingat asal-usulnya.';
  return 'Aku tetap minum teh. Kalau kutemukan sesuatu, kusimpan untuk kau lihat waktu pulang.';
}

// ---------- reading the world ----------
export function activity(W) {
  const h = hourOf(W.t);
  if (h >= 22 || h < 5) return 0;
  if (h < 9) return 1; if (h < 12) return 2; if (h < 15) return 3; if (h < 18) return 4; return 5;
}
export function isDusty(W, k) { return W.museum[k].n > 0 && W.t - W.museum[k].touch > DUST_MIN; }
const cap1 = s => s.charAt(0).toUpperCase() + s.slice(1);
const O = k => OBJ[k][0];
const list2 = a => a.length < 2 ? a.join('') : a.slice(0, -1).join(', ') + ' dan ' + a[a.length - 1];

export function entryText(W, e) {
  switch (e.kind) {
    case K.PINDAHAN: return 'Lampunya sudah menyala. Sepatuku masih di depan pintu. Kamar ini mulai terasa seperti rumah.';
    case K.MUSEUM: return 'Kusimpan ' + O(e.a) + '. ' + OBJ[e.a][1];
    case K.MIMPI: return DREAMS[e.b].replace('%o', O(e.a));
    case K.SURAT: return LETTERS[e.a] + (e.b ? ' ' + TONE_LINES[e.b - 1] : '') + (e.c ? ' NB: ' + O(e.c - 1) + ' masih di rak, kemarin kubersihkan.' : '');
    case K.PULANG: {
      const f = []; if (e.c) f.push(O(e.c - 1)); if (e.d) f.push(O(e.d - 1));
      if (f.length && (e.flags & 8)) f.push('beberapa benda lain');
      return 'Kamu pergi ' + e.a + ' hari.' + (f.length ? ' Selama itu kutemukan ' + list2(f) + '.' : '') +
        (e.b ? ' Ada ' + e.b + ' surat di meja, belum sempat kukirim.' : '') + ' Sepatumu masih di depan pintu. Duduk dulu.';
    }
    case K.JALAN: return 'Setelah ' + e.a + ' menit berjalan bersama hari ini, kutemukan ' + O(e.b) + '.';
    case K.LINK: return NAMES[e.b] + ' mampir. Ia meninggalkan ' + O(e.a) + '.' + (e.c ? ' Kutitipkan ' + O(e.c - 1) + ' untuk kamarnya.' : ' Aku belum punya apa-apa untuk dititipkan.');
    case K.MUSIM: return 'Hujan pertama musim ini. Talang berbunyi sejak subuh. Kusimpan ' + O(e.a) + ' di dekat pintu.';
    case K.KAPSUL: return 'Surat yang kau titipkan di hari ke-' + (e.b | (e.c << 8)) + ' sudah sampai: "' + CAPSULES[e.a] + '" Aku menyimpannya di bawah bantal selama 30 hari.';
  }
  return '';
}
export function replyText(e) { const r = (e.flags >> 1) & 3; return r ? REPLIES[r - 1] : ''; }

export function journal(W) {
  const lines = ['KIN ' + NAMES[W.name] + ' / catatan kamar', ''];
  for (let i = W.diary.length - 1; i >= 0; i--) {
    const e = W.diary[i];
    lines.push('Hari ke-' + relDay(W, e.t) + ' - ' + KIND_NAMES[e.kind]);
    lines.push(entryText(W, e) + (replyText(e) ? ' (Balasanmu: ' + replyText(e) + ')' : ''));
    lines.push('');
  }
  if (W.forgot) lines.push(W.forgot + ' catatan lama sudah terlepas. Bendanya masih di museum.');
  return lines.join('\n');
}

export function digest(W) {
  const xs = [W.seed, W.birth, W.t, W.last, W.warmth, W.rest, ...W.rit, ...W.ritDay, W.forgot,
    W.moveMin, W.moveFinds, W.moveTotal, W.linkDay, W.linkN, ...W.tone,
    W.cap.on, W.cap.msg, W.cap.due, W.cap.made, W.awayLetters, W.awayMore, W.away.length, ...W.away, W.rainSeason, W.name];
  for (const m of W.museum) xs.push(m.n, m.day, m.src, m.touch);
  xs.push(W.diary.length);
  for (const e of W.diary) xs.push(e.t, e.kind, e.a, e.b, e.c, e.d, e.flags);
  let h = 0x4b494e31;
  for (const v of xs) h = mix(h, v >>> 0);
  return h >>> 0;
}

// ---------- the shared determinism script (firmware SELFTEST runs the same) ----------
export const TEST_SEED = 0x12345678;
export const TEST_BIRTH = minutesFrom(2026, 12, 2, 7, 12);
// [offset minutes, op, arg1, arg2]  ops: 0 poke, 1 ritual, 2 move, 3 link, 4 open, 5 reply-first, 6 capsule, 7 ask
export const TEST_SCRIPT = [
  [0, 1, 0, 0], [30, 1, 1, 0], [200, 2, 35, 0], [400, 3, 3, 20], [900, 1, 3, 0], [1600, 4, 0, 0],
  [3000, 1, 2, 0], [3100, 6, 1, 0], [4400, 5, 0, 0], [5000, 1, 0, 0], [14000, 0, 0, 0], [14100, 7, 1, 0],
  [20000, 2, 70, 0], [60000, 0, 0, 0], [60100, 1, 3, 0], [61000, 4, 0, 0],
];
export function runScript(W, script, birth) {
  for (const [off, op, a, b] of script) {
    const now = birth + off;
    if (op === 0) poke(W, now);
    else if (op === 1) ritual(W, now, a);
    else if (op === 2) move(W, now, a);
    else if (op === 3) link(W, now, a, b);
    else if (op === 4) openObject(W, now, a);
    else if (op === 5) { advance(W, now); const i = firstUnanswered(W); if (i >= 0) reply(W, now, i, a); else poke(W, now); }
    else if (op === 6) capsule(W, now, a);
    else if (op === 7) ask(W, now, a);
  }
  return W;
}
