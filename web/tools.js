// KIN Saku tools: the useful things that live next to the room.
// Time (prayer times, Hijri date, Javanese pasaran), QR codes (name card, QRIS, lost mode),
// a reading tracker, and Lingkar (small daily acts of connection and meaning).
//
// firmware/src/tools.cpp is a straight port of this file. Everything that decides what is
// drawn uses integer math, except the prayer times, which use the same double formulas.
// tests/tools.test.mjs and firmware/test/test_tools keep both sides in step.

import { mix, dateOf, dayOf, minutesFrom } from './world.js';

export const TOOLS_VERSION = 1;

// ---------- calendar ----------
export const DAY_NAMES = ['Minggu', 'Senin', 'Selasa', 'Rabu', 'Kamis', 'Jumat', 'Sabtu'];
export const PASARAN = ['Legi', 'Pahing', 'Pon', 'Wage', 'Kliwon'];
export const MONTHS = ['Jan', 'Feb', 'Mar', 'Apr', 'Mei', 'Jun', 'Jul', 'Agu', 'Sep', 'Okt', 'Nov', 'Des'];
export const HIJRI_MONTHS = ['Muharram', 'Safar', 'Rabiul Awal', 'Rabiul Akhir', 'Jumadil Awal', 'Jumadil Akhir',
  'Rajab', 'Syaban', 'Ramadan', 'Syawal', 'Zulkaidah', 'Zulhijah'];

const JDN_EPOCH = 2461042;          // Julian day number of 2026-01-01 (KIN day 0)
const JDN_LEGI = 2431685;           // 1945-08-17, Jumat Legi
const HIJRI_EPOCH = 1948440;        // 1 Muharram 1 H (civil), Julian day number

const mod = (a, b) => ((a % b) + b) % b;
const fdiv = (a, b) => Math.floor(a / b);

export const jdnOf = D => D + JDN_EPOCH;
export const weekday = D => mod(D + 4, 7);              // 2026-01-01 was a Thursday
export const pasaran = D => mod(jdnOf(D) - JDN_LEGI, 5);

function hijriStart(y, m) {   // JDN of the 1st of Hijri month m in year y (arithmetic calendar)
  return fdiv(59 * (m - 1) + 1, 2) + (y - 1) * 354 + fdiv(3 + 11 * y, 30) + HIJRI_EPOCH;
}
// arithmetic (tabular) Hijri date; adj shifts by whole days to follow the local announcement
export function hijri(D, adj = 0) {
  const j = jdnOf(D) + adj;
  const y = fdiv(30 * (j - HIJRI_EPOCH) + 10646, 10631);
  let m = 1;
  while (m < 12 && j >= hijriStart(y, m + 1)) m++;
  return [y, m, j - hijriStart(y, m) + 1];
}

export function dateText(D) {
  const [y, m, d] = dateOf(D);
  return `${DAY_NAMES[weekday(D)]} ${PASARAN[pasaran(D)]}, ${d} ${MONTHS[m - 1]} ${y}`;
}
export function hijriText(D, adj = 0) {
  const [y, m, d] = hijri(D, adj);
  return `${d} ${HIJRI_MONTHS[m - 1]} ${y} H`;
}

// ---------- prayer times ----------
// Same astronomy as PrayTimes.org with the Kemenag RI angles: Subuh -20, Isya -18,
// Ashar shadow factor 1, plus 2 minutes of ihtiyat. Imsak is 10 minutes before Subuh.
// Returns minutes after local midnight: [imsak, subuh, terbit, dzuhur, ashar, maghrib, isya].
export const PRAYER_NAMES = ['Imsak', 'Subuh', 'Terbit', 'Dzuhur', 'Ashar', 'Maghrib', 'Isya'];
const RAD = Math.PI / 180;
const fixAngle = a => a - 360 * Math.floor(a / 360);
const fixHour = a => a - 24 * Math.floor(a / 24);

function sunPosition(jd) {
  const D = jd - 2451545.0;
  const g = fixAngle(357.529 + 0.98560028 * D);
  const q = fixAngle(280.459 + 0.98564736 * D);
  const L = fixAngle(q + 1.915 * Math.sin(g * RAD) + 0.020 * Math.sin(2 * g * RAD));
  const e = 23.439 - 0.00000036 * D;
  const RA = Math.atan2(Math.cos(e * RAD) * Math.sin(L * RAD), Math.cos(L * RAD)) / RAD / 15;
  return { decl: Math.asin(Math.sin(e * RAD) * Math.sin(L * RAD)) / RAD, eqt: q / 15 - fixHour(RA) };
}

export function prayerTimes(D, lat, lon, tz) {
  const [y0, m0, d] = dateOf(D);
  let y = y0, m = m0;
  if (m <= 2) { y -= 1; m += 12; }
  const A = Math.floor(y / 100), B = 2 - A + Math.floor(A / 4);
  const jDate = Math.floor(365.25 * (y + 4716)) + Math.floor(30.6001 * (m + 1)) + d + B - 1524.5 - lon / (15 * 24);
  const midDay = t => fixHour(12 - sunPosition(jDate + t / 24).eqt);
  const angleTime = (angle, t, ccw) => {
    const decl = sunPosition(jDate + t / 24).decl;
    const c = (-Math.sin(angle * RAD) - Math.sin(decl * RAD) * Math.sin(lat * RAD)) / (Math.cos(decl * RAD) * Math.cos(lat * RAD));
    const h = Math.acos(Math.max(-1, Math.min(1, c))) / RAD / 15;
    return midDay(t) + (ccw ? -h : h);
  };
  const asr = t => {
    const decl = sunPosition(jDate + t / 24).decl;
    const angle = -Math.atan(1 / (1 + Math.tan(Math.abs(lat - decl) * RAD))) / RAD;
    return angleTime(angle, t, false);
  };
  const shift = tz - lon / 15;
  const h = [angleTime(20, 5, true), angleTime(0.833, 6, true), midDay(12), asr(13), angleTime(0.833, 18, false), angleTime(18, 18, false)]
    .map(x => (x + shift) * 60);
  const up = x => Math.ceil(x + 2);       // ihtiyat: a start time is never early
  const subuh = up(h[0]);
  return [subuh - 10, subuh, Math.floor(h[1] - 2), up(h[2]), up(h[3]), up(h[4]), up(h[5])];
}

export const hhmm = min => String(fdiv(mod(min, 1440), 60)).padStart(2, '0') + '.' + String(mod(min, 60)).padStart(2, '0');

// next prayer (skips Imsak and Terbit), from minute-of-day m; returns [index, minutes until]
export function nextPrayer(times, m) {
  for (const i of [1, 3, 4, 5, 6]) if (times[i] > m) return [i, times[i] - m];
  return [1, times[1] + 1440 - m];
}

// ---------- QR codes ----------
// Versions 1-10, error correction M (or L when M does not fit), numeric/alphanumeric/byte mode.
const QR_EC = { // [ec codewords per block, blocks in group 1, data codewords each, blocks in group 2, data codewords each]
  L: [null, [7, 1, 19, 0, 0], [10, 1, 34, 0, 0], [15, 1, 55, 0, 0], [20, 1, 80, 0, 0], [26, 1, 108, 0, 0], [18, 2, 68, 0, 0],
    [20, 2, 78, 0, 0], [24, 2, 97, 0, 0], [30, 2, 116, 0, 0], [18, 2, 68, 2, 69]],
  M: [null, [10, 1, 16, 0, 0], [16, 1, 28, 0, 0], [26, 1, 44, 0, 0], [18, 2, 32, 0, 0], [24, 2, 43, 0, 0], [16, 4, 27, 0, 0],
    [18, 4, 31, 0, 0], [22, 2, 38, 2, 39], [22, 3, 36, 2, 37], [26, 4, 43, 1, 44]],
};
const QR_ALIGN = [null, [], [6, 18], [6, 22], [6, 26], [6, 30], [6, 34], [6, 22, 38], [6, 24, 42], [6, 26, 46], [6, 28, 50]];
const ALNUM = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:';
export const QR_MAX_VERSION = 10;
export const QR_MAX_TEXT = 270;

function gfMul(a, b) {
  let r = 0;
  for (let i = 7; i >= 0; i--) { r = (r << 1) ^ ((r >>> 7) * 0x11d); r ^= ((b >>> i) & 1) * a; }
  return r & 0xff;
}
function rsRemainder(data, degree) {
  // generator polynomial (x - 2^0)(x - 2^1)...(x - 2^(degree-1)), leading 1 dropped
  const gen = new Array(degree).fill(0); gen[degree - 1] = 1;
  let root = 1;
  for (let i = 0; i < degree; i++) {
    for (let j = 0; j < degree; j++) { gen[j] = gfMul(gen[j], root); if (j + 1 < degree) gen[j] ^= gen[j + 1]; }
    root = gfMul(root, 2);
  }
  const rem = new Array(degree).fill(0);
  for (const b of data) {
    const f = b ^ rem.shift(); rem.push(0);
    for (let i = 0; i < degree; i++) rem[i] ^= gfMul(gen[i], f);
  }
  return rem;
}

export function qrMode(text) {
  if (/^[0-9]*$/.test(text)) return 1;
  for (const c of text) if (!ALNUM.includes(c)) return 4;
  return 2;
}
function qrBits(text, mode, version) {
  const bits = [];
  const put = (v, n) => { for (let i = n - 1; i >= 0; i--) bits.push((v >>> i) & 1); };
  const big = version >= 10;
  put(mode, 4);
  if (mode === 1) {
    put(text.length, big ? 12 : 10);
    for (let i = 0; i < text.length; i += 3) { const g = text.slice(i, i + 3); put(parseInt(g, 10), g.length * 3 + 1); }
  } else if (mode === 2) {
    put(text.length, big ? 11 : 9);
    for (let i = 0; i < text.length; i += 2) {
      if (i + 1 < text.length) put(ALNUM.indexOf(text[i]) * 45 + ALNUM.indexOf(text[i + 1]), 11);
      else put(ALNUM.indexOf(text[i]), 6);
    }
  } else {
    const bytes = [...text].map(c => c.charCodeAt(0) & 0xff);
    put(bytes.length, big ? 16 : 8);
    for (const b of bytes) put(b, 8);
  }
  return bits;
}

const PENALTY = (mods, size) => {
  let p = 0;
  const at = (x, y) => mods[y * size + x];
  for (let pass = 0; pass < 2; pass++) {
    for (let a = 0; a < size; a++) {
      let run = 1;
      for (let b = 1; b <= size; b++) {
        const same = b < size && (pass ? at(a, b) === at(a, b - 1) : at(b, a) === at(b - 1, a));
        if (same) run++;
        else { if (run >= 5) p += run - 2; run = 1; }
      }
      for (let b = 0; b + 11 <= size; b++) {
        let s = 0;
        for (let k = 0; k < 11; k++) s = (s << 1) | (pass ? at(a, b + k) : at(b + k, a));
        if (s === 0x5d0 || s === 0x05d) p += 40;
      }
    }
  }
  for (let y = 0; y + 1 < size; y++) for (let x = 0; x + 1 < size; x++) {
    const c = at(x, y);
    if (c === at(x + 1, y) && c === at(x, y + 1) && c === at(x + 1, y + 1)) p += 3;
  }
  let dark = 0;
  for (const v of mods) dark += v;
  p += 10 * fdiv(Math.abs(dark * 20 - size * size * 10), size * size);
  return p;
};

function maskBit(mask, x, y) {
  switch (mask) {
    case 0: return (x + y) % 2 === 0;
    case 1: return y % 2 === 0;
    case 2: return x % 3 === 0;
    case 3: return (x + y) % 3 === 0;
    case 4: return (fdiv(x, 3) + fdiv(y, 2)) % 2 === 0;
    case 5: return (x * y) % 2 + (x * y) % 3 === 0;
    case 6: return ((x * y) % 2 + (x * y) % 3) % 2 === 0;
    default: return ((x + y) % 2 + (x * y) % 3) % 2 === 0;
  }
}

// returns { size, version, ecc, mods: Uint8Array(size*size), 1 = dark } or null when the text is too long
export function qrEncode(text) {
  if (!text || text.length > QR_MAX_TEXT) return null;
  for (const c of text) if (c.charCodeAt(0) > 126 || c.charCodeAt(0) < 32) return null;
  const mode = qrMode(text);
  let version = 0, ecc = null;
  for (const e of ['M', 'L']) {
    for (let v = 1; v <= QR_MAX_VERSION && !version; v++) {
      const t = QR_EC[e][v], cap = (t[1] * t[2] + t[3] * t[4]) * 8;
      if (qrBits(text, mode, v).length <= cap) { version = v; ecc = e; }
    }
    if (version) break;
  }
  if (!version) return null;
  const [ecLen, b1, d1, b2, d2] = QR_EC[ecc][version];
  const dataLen = b1 * d1 + b2 * d2;
  const bits = qrBits(text, mode, version);
  for (let i = 0; i < 4 && bits.length < dataLen * 8; i++) bits.push(0);
  while (bits.length % 8) bits.push(0);
  const data = [];
  for (let i = 0; i < bits.length; i += 8) data.push(bits.slice(i, i + 8).reduce((a, b) => (a << 1) | b, 0));
  for (let pad = 0xec; data.length < dataLen; pad ^= 0xec ^ 0x11) data.push(pad);
  // split into blocks, add error correction, interleave
  const blocks = [];
  let k = 0;
  for (let i = 0; i < b1 + b2; i++) { const n = i < b1 ? d1 : d2; const d = data.slice(k, k + n); k += n; blocks.push([d, rsRemainder(d, ecLen)]); }
  const words = [];
  for (let i = 0; i < Math.max(d1, d2); i++) for (const [d] of blocks) if (i < d.length) words.push(d[i]);
  for (let i = 0; i < ecLen; i++) for (const [, e] of blocks) words.push(e[i]);

  const size = 17 + 4 * version;
  const mods = new Uint8Array(size * size), fn = new Uint8Array(size * size);
  const set = (x, y, dark) => { mods[y * size + x] = dark ? 1 : 0; fn[y * size + x] = 1; };
  for (let i = 0; i < size; i++) { set(6, i, i % 2 === 0); set(i, 6, i % 2 === 0); }
  for (const [cx, cy] of [[3, 3], [size - 4, 3], [3, size - 4]])
    for (let dy = -4; dy <= 4; dy++) for (let dx = -4; dx <= 4; dx++) {
      const x = cx + dx, y = cy + dy, dist = Math.max(Math.abs(dx), Math.abs(dy));
      if (x >= 0 && y >= 0 && x < size && y < size) set(x, y, dist !== 2 && dist !== 4);
    }
  const al = QR_ALIGN[version], na = al.length;
  for (let i = 0; i < na; i++) for (let j = 0; j < na; j++) {
    if ((i === 0 && j === 0) || (i === 0 && j === na - 1) || (i === na - 1 && j === 0)) continue;
    for (let dy = -2; dy <= 2; dy++) for (let dx = -2; dx <= 2; dx++) set(al[i] + dx, al[j] + dy, Math.max(Math.abs(dx), Math.abs(dy)) !== 1);
  }
  const eccBits = ecc === 'L' ? 1 : 0;
  const drawFormat = mask => {
    const v = (eccBits << 3) | mask;
    let r = v;
    for (let i = 0; i < 10; i++) r = (r << 1) ^ ((r >>> 9) * 0x537);
    const b = ((v << 10) | r) ^ 0x5412, bit = i => (b >>> i) & 1;
    for (let i = 0; i <= 5; i++) set(8, i, bit(i));
    set(8, 7, bit(6)); set(8, 8, bit(7)); set(7, 8, bit(8));
    for (let i = 9; i < 15; i++) set(14 - i, 8, bit(i));
    for (let i = 0; i < 8; i++) set(size - 1 - i, 8, bit(i));
    for (let i = 8; i < 15; i++) set(8, size - 15 + i, bit(i));
    set(8, size - 8, 1);
  };
  drawFormat(0);
  if (version >= 7) {
    let r = version;
    for (let i = 0; i < 12; i++) r = (r << 1) ^ ((r >>> 11) * 0x1f25);
    const b = (version << 12) | r;
    for (let i = 0; i < 18; i++) { const bit = (b >>> i) & 1, a = size - 11 + (i % 3), c = fdiv(i, 3); set(a, c, bit); set(c, a, bit); }
  }
  let i = 0;
  for (let right = size - 1; right >= 1; right -= 2) {
    if (right === 6) right = 5;
    for (let vert = 0; vert < size; vert++) for (let j = 0; j < 2; j++) {
      const x = right - j, upward = ((right + 1) & 2) === 0, y = upward ? size - 1 - vert : vert;
      if (!fn[y * size + x] && i < words.length * 8) { mods[y * size + x] = (words[i >>> 3] >>> (7 - (i & 7))) & 1; i++; }
    }
  }
  let best = -1, bestP = Infinity, base = mods.slice();
  for (let mask = 0; mask < 8; mask++) {
    mods.set(base);
    for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) if (!fn[y * size + x] && maskBit(mask, x, y)) mods[y * size + x] ^= 1;
    drawFormat(mask);
    const p = PENALTY(mods, size);
    if (p < bestP) { bestP = p; best = mask; }
  }
  mods.set(base);
  for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) if (!fn[y * size + x] && maskBit(best, x, y)) mods[y * size + x] ^= 1;
  drawFormat(best);
  return { size, version, ecc, mask: best, mods };
}

// text that only uses the characters KIN can print: ASCII, accents removed
export function asciiOnly(s, max = 64) {
  return String(s || '').normalize('NFD').replace(/[̀-ͯ]/g, '').replace(/[^\x20-\x7e]/g, '').trim().slice(0, max);
}
export function waLink(number, text) {
  let n = String(number || '').replace(/[^0-9]/g, '');
  if (n.startsWith('0')) n = '62' + n.slice(1);
  return n ? 'https://wa.me/' + n + (text ? '?text=' + encodeURIComponent(text) : '') : '';
}

// ---------- state ----------
export const MAX_BOOKS = 6, MAX_PEOPLE = 12, MAX_FRIENDS = 16, MAX_DATES = 4, MAX_ROWS = 60, LOG_DAYS = 14, MAX_TRAIL = 8;
export const FACE = { ROOM: 0, CARD: 1, QRIS: 2, TIME: 3 };
export const ROW = { SAPA: 0, TEMU: 1, MAKNA: 2, BACA: 3 };

export function newTools() {
  return {
    v: TOOLS_VERSION, face: 0,
    name: '', tag: '', wa: '', ig: '', msg: 'Ada hadiah kecil untukmu.', key: 'ABCB', lostHours: 72,
    qrCard: '', qrQris: '',
    city: 'Jakarta', lat: -6.2088, lon: 106.8456, tz: 7, hijriAdj: 0,
    books: [], logDay: -1, log: new Array(LOG_DAYS).fill(0), finished: 0,
    people: [], dates: [], friends: [],
    rows: [], counts: [0, 0, 0, 0], sapaDay: -1, sapaSkip: 0, maknaDay: -1, makna: [0, 0, 0], kagumDay: -1,
    lost: false, lostSince: 0, entered: '', trail: [], lastPress: 0,
  };
}

function addRow(T, type) {
  T.rows.push(type);
  if (T.rows.length > MAX_ROWS) T.rows.shift();
  T.counts[type]++;
}

// ---------- reading ----------
function rollLog(T, D) {
  if (T.logDay < 0) { T.logDay = D; return; }
  const shift = D - T.logDay;
  if (shift <= 0) return;
  for (let i = LOG_DAYS - 1; i >= 0; i--) T.log[i] = i - shift >= 0 ? T.log[i - shift] : 0;
  T.logDay = D;
}
export function addBook(T, title, total) {
  if (T.books.length >= MAX_BOOKS || !title || total < 1) return false;
  T.books.push({ title: asciiOnly(title, 28), total: Math.min(total, 9999), page: 0, start: -1, done: -1 });
  return true;
}
// returns 1 when this read finished the book, 0 otherwise
export function readPages(T, D, i, n) {
  const b = T.books[i];
  if (!b || b.done >= 0) return -1;
  rollLog(T, D);
  const before = b.page;
  b.page = Math.min(b.total, b.page + n);
  if (b.start < 0) b.start = D;
  T.log[0] = Math.min(9999, T.log[0] + (b.page - before));
  if (b.page - before > 0 && T.rows[T.rows.length - 1] !== ROW.BACA) addRow(T, ROW.BACA);
  if (b.page >= b.total) { b.done = D; T.finished++; return 1; }
  return 0;
}
export function readingToday(T, D) { return T.logDay === D && T.log[0] > 0; }
export function logWindow(T, D) {   // last 14 days, oldest first, today last
  const lag = T.logDay < 0 ? LOG_DAYS : D - T.logDay, out = [];
  for (let k = LOG_DAYS - 1; k >= 0; k--) { const i = k - lag; out.push(i >= 0 && i < LOG_DAYS ? T.log[i] : 0); }
  return out;
}
// days in a row with reading, ending today (or yesterday, if today has nothing yet)
export function streak(T, D) {
  const w = logWindow(T, D);
  let k = w.length - 1, s = 0;
  if (w[k] === 0) k--;
  while (k >= 0 && w[k] > 0) { s++; k--; }
  return s;
}
// average pages per reading day over the last 7 days, rounded up (0 if none)
export function pace(T, D) {
  const w = logWindow(T, D);
  let pages = 0, days = 0;
  for (let k = w.length - 7; k < w.length; k++) if (w[k] > 0) { pages += w[k]; days++; }
  return days ? fdiv(pages + days - 1, days) : 0;
}

// ---------- Lingkar: connection and meaning ----------
// Weak-tie prompts follow Sandstrom & Dunn (2014): small talk with acquaintances lifts the day.
export const SAPA_WEAK = [
  'Sapa satu orang yang biasanya cuma kamu lewati: satpam, penjual, tetangga.',
  'Tanyakan nama penjual langgananmu, lalu ingat namanya.',
  'Ucapkan terima kasih sambil menatap mata ke kasir atau pengemudi ojol.',
  'Puji satu hal kecil dari orang yang kamu temui hari ini.',
  'Ngobrol dua menit dengan orang di sebelahmu saat menunggu.',
  'Bantu satu orang tanpa diminta: tahan pintu, angkat barang.',
];
export const SAPA_FRIEND = [
  'Kirim pesan pendek ke %s. Tanyakan satu hal kecil tentang harinya.',
  'Ceritakan ke %s satu kenangan kalian yang tiba-tiba kamu ingat.',
  'Kirim foto sesuatu yang mengingatkanmu pada %s.',
  'Ajak %s minum kopi atau jalan sore minggu ini.',
  'Ucapkan terima kasih ke %s untuk satu hal yang spesifik.',
  'Telepon %s lima menit saja. Suara lebih hangat daripada teks.',
  'Tanya %s: sedang semangat mengerjakan apa?',
  'Kirim lagu yang sedang kamu suka ke %s.',
];
// Frankl: meaning comes from what we give, what we receive, and how we face what we cannot change.
export const MAKNA_Q = [
  'Hari ini, apa yang kamu berikan untuk orang lain, sekecil apa pun?',
  'Apa yang hari ini membuatmu merasa hidup?',
  'Hal sulit apa yang hari ini kamu hadapi dengan baik?',
  'Siapa yang hari ini membuat harimu lebih ringan?',
  'Apa yang hari ini kamu kerjakan dengan sepenuh hati?',
  'Kalau hari ini diulang, bagian mana yang ingin kamu simpan?',
  'Apa yang kamu pelajari tentang dirimu hari ini?',
];
export const MAKNA_A = ['Aku memberi sesuatu', 'Aku menikmati sesuatu', 'Aku bertahan dengan baik'];
export const MAKNA_SAY = [
  'Kebaikan kecil itu kusimpan di saku syal. Ia hangat.',
  'Kubuka jendela sedikit supaya rasa senangnya tidak keluar semua.',
  'Kamu kuat hari ini. Besok boleh pelan-pelan.',
];
// Awe walks (Sturm et al., 2020): 15 minutes looking for something vast or new.
export const KAGUM = [
  'Saat jalan nanti, cari satu hal yang membuatmu kagum: langit, pohon tua, cahaya sore.',
  'Lihat ke atas selama satu menit. Hitung warna yang ada di langit.',
  'Temukan satu detail kecil yang belum pernah kamu perhatikan di jalan yang biasa.',
  'Dengarkan suara paling jauh yang bisa kamu tangkap.',
  'Perhatikan bayanganmu sendiri sore ini. Panjang sekali, kan?',
];
export const SAPA_SAY = ['Satu benang baru untuk syalku. Terima kasih.', 'Aku bisa merasakan hangatnya dari sini.', 'Dunia jadi sedikit lebih kecil, dengan cara yang baik.'];

export function sapaPick(T, D, seed) {
  const n = T.people.length;
  if (!n) return { who: -1, text: SAPA_WEAK[mix(seed, D, 0x5a) % SAPA_WEAK.length] };
  const order = T.people.map((p, i) => i).sort((a, b) => T.people[a].last - T.people[b].last || a - b);
  const who = order[mod(T.sapaSkip, n)];
  const tpl = SAPA_FRIEND[mix(seed, D, who, 0x5b) % SAPA_FRIEND.length];
  return { who, text: tpl.replace('%s', T.people[who].name) };
}
export function sapaDone(T, D, who) {
  if (T.sapaDay === D) return false;
  if (who >= 0 && T.people[who]) { T.people[who].last = D; T.people[who].n++; }
  T.sapaDay = D; T.sapaSkip = 0;
  addRow(T, ROW.SAPA);
  return true;
}
export function daysSince(p, D) { return p.last < 0 ? -1 : D - p.last; }
export const maknaQuestion = (D, seed) => MAKNA_Q[mix(seed, D, 0x6d) % MAKNA_Q.length];
export function maknaAnswer(T, D, a) {
  if (T.maknaDay === D) return false;
  T.maknaDay = D; T.makna[a]++;
  addRow(T, ROW.MAKNA);
  return true;
}
export const kagumText = (D, seed) => KAGUM[mix(seed, D, 0x6b) % KAGUM.length];

export function addFriend(T, card, D) {
  const i = T.friends.findIndex(f => f.name === card.name && f.handle === card.handle);
  const f = { name: asciiOnly(card.name, 16), handle: asciiOnly(card.handle, 20), reading: asciiOnly(card.reading, 24), day: D };
  if (i >= 0) T.friends.splice(i, 1);
  else addRow(T, ROW.TEMU);
  T.friends.unshift(f);
  if (T.friends.length > MAX_FRIENDS) T.friends.pop();
  return i < 0;
}
export function currentBook(T) {
  for (const b of T.books) if (b.done < 0 && b.page > 0) return b;
  for (const b of T.books) if (b.done < 0) return b;
  return null;
}

// ---------- important dates ----------
export function nextDate(T, D) {   // [label, days until] of the closest date today or later, or null
  let best = null;
  for (const d of T.dates) {
    let target = d.day;
    if (d.yearly) {
      const [, m, dd] = dateOf(d.day), [y] = dateOf(D);
      target = minutesFrom(y, m, dd) / 1440;
      if (target < D) target = minutesFrom(y + 1, m, dd) / 1440;
    }
    if (target >= D && (!best || target - D < best[1])) best = [d.label, target - D];
  }
  return best;
}

// ---------- lost mode ----------
export const hasContact = T => !!(T.wa || T.ig);
export function checkLost(T, now) {
  if (T.lost || !hasContact(T) || !T.lostHours || !T.lastPress) return false;
  if (now - T.lastPress >= T.lostHours * 60) { T.lost = true; T.lostSince = now; T.entered = ''; T.trail = []; return true; }
  return false;
}
export function setLost(T, now, on) {
  T.lost = on; T.entered = '';
  if (on) { T.lostSince = now; T.trail = []; }
}
// a button while lost: returns 'open' when the owner's code is complete, 'wrong' when the code was wrong, '' otherwise
export function lostPress(T, btn) {
  T.entered += btn;
  if (T.entered.length < T.key.length) return '';
  const ok = T.entered === T.key;
  T.entered = '';
  if (ok) { T.lost = false; return 'open'; }
  return 'wrong';
}
export function lostMoved(T, now) {
  if (!T.lost) return;
  if (T.trail.length && now - T.trail[T.trail.length - 1] < 30) return;
  T.trail.push(now);
  if (T.trail.length > MAX_TRAIL) T.trail.shift();
}
// name card QR: the link the owner chose, else a plain chat link (short, so the code stays small)
export const cardQr = T => T.qrCard || (T.wa ? waLink(T.wa) : (T.ig ? 'https://instagram.com/' + T.ig.replace(/^@/, '') : ''));
export const lostQr = T => T.wa ? waLink(T.wa, (T.name ? `Halo ${T.name}, ` : 'Halo, ') + 'saya menemukan KIN milikmu.')
  : (T.ig ? 'https://instagram.com/' + T.ig.replace(/^@/, '') : '');

export { dayOf };
