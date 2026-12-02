// KIN simulator: the 200x200 e-paper screen and three buttons, in the browser.
// Screens are a straight port of firmware/src/ui.cpp and art.cpp, the life is web/world.js,
// the Saku tools are web/tools.js, and text uses the firmware's own 5x7 font, so what you
// see here is what the device shows.
import * as K from './world.js';
import * as TL from './tools.js';
import { FONT5X7 } from './font5x7.js';

const W_PX = 200, H_PX = 200, CHARS = 32, LINE_H = 10, ROW_H = 14, FULL_REFRESH_EVERY = 8, BAT_LOW = 3450;
const FONT = Uint8Array.from(FONT5X7.match(/../g), h => parseInt(h, 16));
const SPRITE = ['......##......', '.....#oo#.....', '......##......', '......#.......', '...########...',
  '..#oooooooo#..', '.#oooooooooo#.', '.#ooXXooXXoo#.', '.#ooXXooXXoo#.', '.#oooooooooo#.',
  '.#ooooXXoooo#.', '..#oooooooo#..', '...########...', '...#o#..#o#...', '...##....##...'];
const FACE_NAMES = ['Kamar', 'Kartu', 'QRIS', 'Waktu'];
const SAKU = ['Kartu nama', 'QRIS', 'Waktu & sholat', 'Buku', 'Lingkar', 'Mode hilang'];
const LINGKAR = ['Sapa hari ini', 'Makna malam ini', 'Jalan kagum', 'Syal KIN', 'Temu: tukar kartu'];
const BOOK_ACTS = ['+1 halaman', '+10 halaman', 'Tandai selesai'];
const TZ_NAME = { 7: 'WIB', 8: 'WITA', 9: 'WIT' };

// a sample profile so every Saku screen has something to show in the simulator
export function sampleTools(T, D) {
  Object.assign(T, {
    name: 'Rina Kartika', tag: 'pembaca lambat, pejalan pagi', wa: '0812-3456-7890', ig: '@rina.baca',
    qrCard: 'https://instagram.com/rina.baca', qrQris: 'CONTOH QRIS - ganti dengan QRIS aslimu lewat Meja KIN',
    msg: 'Ada kopi gratis dariku untuk penemu yang baik :)',
  });
  if (!T.books.length) {
    TL.addBook(T, 'Laut Bercerita', 379); TL.addBook(T, 'Filosofi Teras', 346); TL.addBook(T, 'Bumi Manusia', 535);
    T.books[0].page = 120; T.books[0].start = D - 6; T.logDay = D - 1;
    T.log = [18, 0, 25, 30, 12, 20, 15, 0, 0, 0, 0, 0, 0, 0];
    T.books[1].page = 346; T.books[1].start = D - 30; T.books[1].done = D - 9; T.finished = 1;
  }
  if (!T.people.length) T.people = ['Ibu', 'Dimas', 'Laras', 'Pak Darto'].map((name, i) => ({ name, last: i === 1 ? D - 3 : -1, n: i === 1 ? 1 : 0 }));
  if (!T.dates.length) T.dates = [{ label: 'Ultah Ibu', day: D + 12, yearly: true }];
  if (!T.rows.length) for (const r of [0, 2, 3, 0, 3, 2, 1, 0, 3]) { T.rows.push(r); T.counts[r]++; }
}

export function createKin(canvas, opts = {}) {
  const ctx = canvas.getContext('2d');
  canvas.width = W_PX; canvas.height = H_PX;
  const buf = new Uint8Array(W_PX * H_PX); // 1 = ink
  const INK = opts.ink || [24, 24, 22], PAPER = opts.paper || [221, 221, 212];
  const key = opts.storageKey || 'kin.s1.sim.v1', toolsKey = key + '.tools';
  let W, T, now, partials = 0, mv = 3980, lostMsg = '';
  let stack = [], noteTitle = '', noteBody = '', lettersIdx = [], museumIdx = [];
  const qrCache = new Map();

  // ---------- persistence ----------
  function load() {
    try {
      const o = JSON.parse(localStorage.getItem(key));
      if (o && o.W && o.W.v === K.VERSION && typeof o.now === 'number') { W = o.W; now = o.now; }
      const t = JSON.parse(localStorage.getItem(toolsKey));
      if (t && t.v === TL.TOOLS_VERSION) T = Object.assign(TL.newTools(), t);
    } catch (e) { /* storage blocked */ }
    if (!W) fresh();
    if (!T) { T = TL.newTools(); sampleTools(T, K.dayOf(now)); }
  }
  function fresh() {
    const d = new Date();
    const birth = K.minutesFrom(d.getFullYear() < 2026 ? 2026 : d.getFullYear(), d.getMonth() + 1, d.getDate(), d.getHours(), d.getMinutes());
    W = K.newWorld((Math.random() * 4294967296) >>> 0, birth);
    now = birth;
    stack = [];
  }
  function save() { try { localStorage.setItem(key, JSON.stringify({ W, now })); localStorage.setItem(toolsKey, JSON.stringify(T)); } catch (e) { /* ignore */ } }

  // ---------- pixels ----------
  const set = (x, y, ink) => { if (x >= 0 && y >= 0 && x < W_PX && y < H_PX) buf[y * W_PX + x] = ink ? 1 : 0; };
  function fillRect(x, y, w, h, ink) { for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) set(i, j, ink); }
  function drawRect(x, y, w, h) { fillRect(x, y, w, 1, 1); fillRect(x, y + h - 1, w, 1, 1); fillRect(x, y, 1, h, 1); fillRect(x + w - 1, y, 1, h, 1); }
  function text(x, y, s, inverse = false, size = 1) {
    for (let n = 0; n < s.length; n++) {
      let c = s.charCodeAt(n); if (c < 32 || c > 126) c = 63;
      const o = (c - 32) * 5;
      for (let col = 0; col < 5; col++) {
        const b = FONT[o + col];
        for (let row = 0; row < 8; row++) if (b & (1 << row)) fillRect(x + (n * 6 + col) * size, y + row * size, size, size, !inverse);
      }
    }
  }
  const textCenter = (cx, y, s, size = 1) => text(cx - s.length * 3 * size, y, s, false, size);
  const textRight = (rx, y, s) => text(rx - s.length * 6, y, s);
  function wrap(s, maxLines, chars = CHARS) {
    const out = [];
    for (const para of s.split('\n')) {
      if (!para) { out.push(''); continue; }
      let cur = '';
      for (let w of para.split(' ')) {
        if (!w) continue;
        if (w.length > chars) w = w.slice(0, chars);
        if (cur && cur.length + 1 + w.length > chars) { out.push(cur); cur = ''; }
        cur = cur ? cur + ' ' + w : w;
      }
      if (cur) out.push(cur);
    }
    return out.slice(0, maxLines);
  }
  function flush(full) {
    const img = ctx.createImageData(W_PX, H_PX), d = img.data;
    for (let i = 0; i < buf.length; i++) { const c = buf[i] ? INK : PAPER; d[i * 4] = c[0]; d[i * 4 + 1] = c[1]; d[i * 4 + 2] = c[2]; d[i * 4 + 3] = 255; }
    ctx.putImageData(img, 0, 0);
    if (full && opts.onFullRefresh) opts.onFullRefresh();
  }
  // KIN at any place and size, outside the room (body light, outline and face dark)
  function spriteAt(x, y, s, closed = false) {
    for (let r = 0; r < 15; r++) for (let c = 0; c < 14; c++) {
      let ch = SPRITE[r][c]; if (ch === '.') continue;
      if (closed && r === 7 && ch === 'X') ch = 'o';
      fillRect(x + c * s, y + r * s, s, s, ch !== 'o');
    }
  }
  function qr(textIn) {
    if (!qrCache.has(textIn)) qrCache.set(textIn, textIn ? TL.qrEncode(textIn) : null);
    return qrCache.get(textIn);
  }
  function drawQr(q, x, y, s) {
    for (let j = 0; j < q.size; j++) for (let i = 0; i < q.size; i++) if (q.mods[j * q.size + i]) fillRect(x + i * s, y + j * s, s, s, 1);
  }
  function bars(vals, x, y, h, w, gap) {   // little bar chart, bottom at y + h
    const max = Math.max(1, ...vals);
    vals.forEach((v, k) => {
      const bh = v ? Math.max(1, Math.floor((v * h + max - 1) / max)) : 0;
      if (bh) fillRect(x + k * (w + gap), y + h - bh, w, bh, 1);
      fillRect(x + k * (w + gap), y + h, w, 1, 1);
    });
  }

  // ---------- room (port of art.cpp) ----------
  function drawScene() {
    const px = (x, y, w, h, dark) => fillRect(x * 2, 17 + y * 2, w * 2, h * 2, dark);
    const act = K.activity(W), night = act === 0, fg = !night, n = K.owned(W).length, D = K.dayOf(W.t), rain = K.isRainy(W, D);
    px(0, 0, 100, 62, night);
    px(1, 1, 98, 1, fg); px(1, 1, 1, 50, fg); px(98, 1, 1, 50, fg); px(1, 50, 98, 1, fg);
    for (let x = 4; x < 97; x += 8) px(x, 54, 4, 1, fg);
    px(6, 6, 19, 1, fg); px(6, 22, 19, 1, fg); px(6, 6, 1, 17, fg); px(24, 6, 1, 17, fg);
    px(15, 6, 1, 17, fg); px(6, 14, 19, 1, fg); px(5, 23, 21, 1, fg);
    if (night) { px(9, 9, 1, 1, false); px(20, 10, 1, 1, false); px(12, 18, 1, 1, false); px(21, 19, 1, 1, false); }
    else if (rain) { [8, 11, 13, 17, 20, 22].forEach((x, i) => px(x, 8 + (i * 5) % 12, 1, 2, true)); }
    else { px(19, 8, 3, 3, true); px(8, 18, 5, 1, true); px(9, 17, 3, 1, true); }
    if (n >= 10) { px(8, 20, 4, 3, fg); px(10, 16, 1, 4, fg); px(8, 17, 2, 1, fg); px(11, 15, 2, 1, fg); }
    if (n >= 3) {
      px(30, 20, 24, 1, fg); px(31, 21, 1, 2, fg); px(52, 21, 1, 2, fg);
      for (let i = 0; i < Math.min(n, 6); i++) { const h = 2 + K.mix(W.seed, i, 11) % 3; px(31 + i * 4, 20 - h, 3, h, fg); }
    }
    px(32, 44, 14, 1, fg); px(33, 45, 1, 5, fg); px(44, 45, 1, 5, fg);
    if (W.museum[0].n) { px(35, 41, 3, 3, fg); px(38, 42, 1, 1, fg); }
    // books you finished lie on the table, the newest on top
    for (let i = 0; i < Math.min(T.finished, 4); i++) { px(39 + (i & 1), 43 - i, 6 - (i & 1), 1, fg); }
    if (W.museum[3].n) { px(8, 46, 9, 1, fg); px(9, 47, 1, 3, fg); px(15, 47, 1, 3, fg); }
    const loft = n >= 6;
    if (loft) {
      px(70, 24, 28, 1, fg); px(74, 21, 20, 3, fg); px(75, 22, 18, 1, !fg); px(75, 19, 4, 2, fg);
      px(66, 24, 1, 26, fg); px(69, 24, 1, 26, fg); for (let y = 28; y < 50; y += 4) px(66, y, 4, 1, fg);
    } else { px(72, 45, 25, 5, fg); px(73, 46, 23, 3, !fg); px(73, 43, 5, 2, fg); }
    if (W.museum[9].n) {
      px(52, 2, 1, 5, fg); px(50, 7, 5, 4, fg); px(51, 8, 3, 2, !fg);
      if (night) for (let y = 3; y < 24; y++) for (let x = 40; x < 64; x++) {
        const d2 = (x - 52) ** 2 + (y - 9) ** 2;
        if (d2 > 16 && d2 < 49 && ((x + y) & 1) === 0) px(x, y, 1, 1, false);
        else if (d2 >= 49 && d2 < 110 && (x & 1) === 0 && (y & 1) === 0) px(x, y, 1, 1, false);
      }
    }
    const sprite = (x, y, closed) => {
      for (let r = 0; r < 15; r++) for (let c = 0; c < 14; c++) {
        let ch = SPRITE[r][c]; if (ch === '.') continue;
        if (closed && r === 7 && ch === 'X') ch = 'o';
        px(x + c, y + r, 1, 1, ch === 'o' ? false : ch === '#' ? !night : true);
      }
    };
    if (night) {
      const bx = 79, by = loft ? 7 : 31;
      sprite(bx, by, true);
      px(bx - 2, by + 9, 18, 6, false); px(bx - 1, by + 10, 16, 1, true);
      px(95, by - 2, 3, 1, false); px(96, by - 1, 1, 1, false); px(95, by, 3, 1, false);
    } else sprite([0, 47, 10, 38, 18, 47][act], 35, false);
  }

  // ---------- screens (port of ui.cpp) ----------
  const D = () => K.dayOf(now);
  const pct = () => { const pts = [[4150, 100], [4000, 85], [3900, 72], [3800, 55], [3720, 40], [3650, 25], [3550, 12], [3450, 5], [3300, 0]];
    if (mv >= pts[0][0]) return 100; for (let i = 1; i < 9; i++) if (mv >= pts[i][0]) return Math.floor(pts[i][1] + (pts[i - 1][1] - pts[i][1]) * (mv - pts[i][0]) / (pts[i - 1][0] - pts[i][0])); return 0; };
  function topBar() {
    text(3, 4, 'KIN ' + K.NAMES[W.name]);
    const m = W.t % 1440;
    textCenter(122, 4, String(Math.floor(m / 60)).padStart(2, '0') + '.' + String(m % 60).padStart(2, '0'));
    drawRect(176, 3, 19, 9); fillRect(195, 5, 2, 5, 1); fillRect(178, 5, Math.floor(15 * pct() / 100), 5, 1);
    fillRect(0, 15, W_PX, 1, 1);
  }
  function bottomBar(a, b, c) { fillRect(0, 181, W_PX, 1, 1); textCenter(33, 188, a); textCenter(100, 188, b); textCenter(167, 188, c); }
  function header(title) { text(4, 6, title.slice(0, 32)); fillRect(0, 17, W_PX, 1, 1); }
  function meter(x, y, label, v) {
    text(x, y, label); const lx = x + label.length * 6 + 4;
    for (let i = 0; i < 5; i++) { if (i < v) fillRect(lx + i * 9, y - 1, 7, 9, 1); else drawRect(lx + i * 9, y - 1, 7, 9); }
  }
  function paintHome() {
    buf.fill(0); topBar(); drawScene();
    text(4, 147, mv < BAT_LOW ? 'mengantuk... isi daya, ya' : K.ACTIVITIES[K.activity(W)]);
    meter(4, 163, 'teh', W.warmth); meter(104, 163, 'rehat', W.rest);
    if (K.firstUnanswered(W) >= 0) text(178, 147, '[*]');
    else if (T.sapaDay !== D()) text(178, 147, '(+)');
    bottomBar('TEMANI', 'ARSIP', 'SAKU');
  }

  // --- Saku screens ---
  function faceBar(isFace, mine, s) {
    if (isFace) { fillRect(0, 181, W_PX, 1, 1); textCenter(100, 188, s.slice(0, 32)); }
    else bottomBar('', T.face === mine ? 'LEPAS' : 'PASANG', 'KEMBALI');
  }
  function cardQrText() { return TL.cardQr(T); }
  function paintCard(isFace) {
    buf.fill(0);
    if (!T.name && !cardQrText()) {
      header('Kartu nama');
      wrap('Kartu namamu masih kosong. Isi nama, kontak, dan link lewat Meja KIN, lalu kirim ke KIN.', 12).forEach((l, i) => text(4, 26 + i * LINE_H, l));
      return faceBar(isFace, TL.FACE.CARD, 'kartu nama');
    }
    text(8, 8, T.name.slice(0, 15), false, 2);
    text(8, 30, T.tag.slice(0, 31));
    fillRect(8, 42, 184, 1, 1);
    const q = qr(cardQrText());
    let rx = 8;
    if (q) { const s = Math.max(1, Math.min(3, Math.floor(124 / q.size))); drawQr(q, 8, 50, s); rx = 8 + q.size * s + 10; }
    const cw = Math.floor((196 - rx) / 6);
    let y = 54;
    if (T.wa) { text(rx, y, 'WA'); text(rx, y + 10, T.wa.slice(0, cw)); y += 26; }
    if (T.ig) { text(rx, y, 'IG'); text(rx, y + 10, T.ig.slice(0, cw)); y += 26; }
    spriteAt(196 - 28, 146, 2);
    faceBar(isFace, TL.FACE.CARD, 'KIN ' + K.NAMES[W.name] + ' menjaga kartu ini');
  }
  function paintQris(isFace) {
    buf.fill(0);
    const q = qr(T.qrQris);
    if (!q) {
      header('QRIS');
      wrap('QRIS belum diisi. Di Meja KIN, unggah gambar QRIS-mu atau tempel isinya, lalu kirim ke KIN.', 12).forEach((l, i) => text(4, 26 + i * LINE_H, l));
      return faceBar(isFace, TL.FACE.QRIS, 'QRIS');
    }
    const s = Math.max(1, Math.min(4, Math.floor(178 / q.size))), w = q.size * s;
    drawQr(q, 100 - Math.floor(w / 2), 92 - Math.floor(w / 2), s);
    const cap = ('QRIS ' + (T.name || '')).trim().slice(0, 18) + (isFace ? '' : '  B:' + (T.face === TL.FACE.QRIS ? 'lepas' : 'pasang'));
    textCenter(100, 190, cap.slice(0, 32));
  }
  function paintTime(isFace) {
    buf.fill(0);
    const d = D(), m = ((now % 1440) + 1440) % 1440, times = TL.prayerTimes(d, T.lat, T.lon, T.tz);
    text(4, 3, TL.dateText(d).slice(0, 32));
    text(4, 13, TL.hijriText(d, T.hijriAdj).slice(0, 24));
    textRight(196, 13, T.city.slice(0, 8));
    fillRect(0, 23, W_PX, 1, 1);
    const [nx, left] = TL.nextPrayer(times, m);
    for (let i = 0; i < 7; i++) {
      const y = 28 + i * 13, sel = i === nx;
      if (sel) fillRect(0, y - 2, W_PX, 12, 1);
      text(10, y, TL.PRAYER_NAMES[i], sel); text(150, y, TL.hhmm(times[i]), sel);
    }
    fillRect(0, 120, W_PX, 1, 1);
    text(4, 125, `${TL.PRAYER_NAMES[nx]} ${Math.floor(left / 60)} j ${left % 60} m lagi`.slice(0, 32));
    const nd = TL.nextDate(T, d);
    if (nd) text(4, 137, (nd[1] ? `${nd[0]}: ${nd[1]} hari lagi` : `Hari ini: ${nd[0]}!`).slice(0, 32));
    const [, hm, hd] = TL.hijri(d, T.hijriAdj);
    if (hm === 9) text(4, 149, `Ramadan hari ke-${hd}. Buka ${TL.hhmm(times[5])}`.slice(0, 32));
    text(4, 161, `zona ${TZ_NAME[T.tz] || 'UTC+' + T.tz}`);
    faceBar(isFace, TL.FACE.TIME, 'diperbarui ' + TL.hhmm(m));
  }
  function bookStats(b) {
    const d = D(), p = TL.pace(T, d), left = b.total - b.page;
    return { p, eta: p && left ? Math.ceil(left / p) : 0, pc: Math.floor(b.page * 100 / b.total) };
  }
  function paintBook(v) {
    buf.fill(0);
    const b = T.books[v.param];
    header(b.done >= 0 ? 'Buku - selesai' : 'Buku');
    const lines = wrap(b.title, 2);
    lines.forEach((l, i) => text(4, 22 + i * LINE_H, l));
    const { p, eta, pc } = bookStats(b);
    drawRect(4, 44, 192, 12); fillRect(6, 46, Math.floor(188 * b.page / b.total), 8, 1);
    text(4, 61, `hal ${b.page} / ${b.total}`); textRight(196, 61, pc + '%');
    if (b.done >= 0) text(4, 73, `selesai hari ke-${K.relDay(W, b.done * 1440)}`.slice(0, 32));
    else text(4, 73, (p ? `${p} hal/hari, +-${eta} hari lagi` : 'belum ada catatan baca').slice(0, 32));
    text(4, 85, `beruntun ${TL.streak(T, D())} hari`);
    bars(TL.logWindow(T, D()), 4, 98, 22, 11, 2);
    const acts = b.done >= 0 ? [] : BOOK_ACTS, top = 178 - acts.length * ROW_H;
    acts.forEach((a, i) => {
      const y = top + i * ROW_H;
      if (i === v.sel) { fillRect(0, y, W_PX, ROW_H - 1, 1); text(6, y + 3, a, true); } else { fillRect(0, y, W_PX, 1, 1); text(6, y + 3, a); }
    });
    bottomBar(acts.length ? 'TURUN' : '', acts.length ? 'PILIH' : 'OKE', 'KEMBALI');
  }
  function paintReadStats() {
    buf.fill(0);
    header('Statistik baca');
    const w = TL.logWindow(T, D()), sum = w.reduce((a, b) => a + b, 0);
    text(4, 24, `selesai      ${T.finished} buku`);
    text(4, 35, `14 hari      ${sum} halaman`);
    text(4, 46, `beruntun     ${TL.streak(T, D())} hari`);
    text(4, 57, `laju         ${TL.pace(T, D())} hal/hari`);
    bars(w, 4, 72, 40, 11, 2);
    text(4, 117, '14 hari lalu'); textRight(196, 117, 'hari ini');
    const done = T.books.filter(b => b.done >= 0).sort((a, b) => b.done - a.done).slice(0, 4);
    if (done.length) { text(4, 132, 'Di mejaku:'); done.forEach((b, i) => text(10, 143 + i * 9, b.title.slice(0, 31))); }
    bottomBar('', 'OKE', 'KEMBALI');
  }
  // the scarf KIN knits from your days: sapa = zigzag, temu = solid with holes, makna = seed stitch, baca = ribbed
  function paintScarf() {
    buf.fill(0);
    header('Syal KIN');
    spriteAt(14, 22, 2);
    const x0 = 20, x1 = 50, rows = T.rows.slice(-36);
    fillRect(x0 - 1, 52, x1 - x0 + 2, 1, 1);
    rows.forEach((r, k) => {
      const y = 53 + k * 3;
      for (let x = x0; x < x1; x++) for (let j = 0; j < 3; j++) {
        let dark;
        if (r === 0) dark = (x + j) % 4 === 0 || (x - j + 400) % 4 === 0;
        else if (r === 1) dark = !(j === 1 && x % 4 === 2);
        else if (r === 2) dark = (x + j) % 2 === 0;
        else dark = j !== 1 && x % 2 === 0;
        if (dark) fillRect(x, y + j, 1, 1, 1);
      }
      fillRect(x0 - 1, y, 1, 3, 1); fillRect(x1, y, 1, 3, 1);
    });
    const yEnd = 53 + rows.length * 3;
    for (let x = x0; x < x1; x += 3) fillRect(x, yEnd, 1, 4, 1);
    text(66, 24, `${T.counts.reduce((a, b) => a + b, 0)} baris`);
    const names = ['sapa', 'temu', 'makna', 'baca'];
    names.forEach((n, i) => {
      const y = 44 + i * 16;
      for (let x = 0; x < 10; x++) for (let j = 0; j < 6; j++) {
        const r = i, xx = x + 66;
        let dark;
        if (r === 0) dark = (xx + j) % 4 === 0 || (xx - j + 400) % 4 === 0;
        else if (r === 1) dark = !(j % 3 === 1 && xx % 4 === 2);
        else if (r === 2) dark = (xx + j) % 2 === 0;
        else dark = j % 3 !== 1 && xx % 2 === 0;
        if (dark) fillRect(xx, y + j, 1, 1, 1);
      }
      text(82, y, `${n} ${T.counts[i]}`);
    });
    const say = T.rows.length ? 'Tiap sapa, temu, dan makna jadi satu baris. Syalku makin panjang.' : 'Syalku belum mulai. Sapa satu orang hari ini?';
    wrap(say, 6, 21).forEach((l, i) => text(66, 112 + i * LINE_H, l));
    bottomBar('', 'OKE', 'KEMBALI');
  }
  function paintLost() {
    buf.fill(0);
    textCenter(100, 4, 'HALO, PENEMU!', 2);
    spriteAt(8, 26, 2);
    text(44, 28, 'Aku KIN milik');
    text(44, 39, (T.name || 'seseorang').slice(0, 25));
    text(44, 50, 'Tolong kabari dia, ya:');
    const contact = T.wa || T.ig;
    textCenter(100, 64, contact.slice(0, 16), 2);
    const q = qr(TL.lostQr(T));
    let rx = 6;
    if (q) { const s = Math.max(1, Math.min(3, Math.floor(92 / q.size))); drawQr(q, 6, 86, s); rx = 6 + q.size * s + 8; }
    wrap(T.msg || 'Terima kasih sudah peduli.', 8, Math.floor((198 - rx) / 6)).forEach((l, i) => text(rx, 88 + i * LINE_H, l));
    fillRect(0, 181, W_PX, 1, 1);
    const prog = T.entered ? 'kode: ' + '*'.repeat(T.entered.length) : (lostMsg || 'scan QR untuk chat pemilik');
    textCenter(100, 188, prog.slice(0, 32));
  }

  // --- lists ---
  const LIST_IDS = ['temani', 'arsip', 'tanya', 'diary', 'museum', 'letters', 'saku', 'buku', 'lingkar', 'friends'];
  const isList = v => LIST_IDS.includes(v.id);
  const CUSTOM = ['card', 'qris', 'time', 'book', 'readstats', 'scarf'];
  function listCount(id) {
    return { temani: 6, arsip: 4, tanya: 4, diary: W.diary.length, museum: museumIdx.length, letters: lettersIdx.length,
      saku: 7, buku: T.books.length + 1, lingkar: 6, friends: T.friends.length }[id];
  }
  function listLabel(id, i) {
    if (id === 'temani') return i < 4 ? K.RITUALS[i] : i === 4 ? 'Tanya KIN' : 'Soul Link';
    if (id === 'arsip') return ['Buku harian', 'Museum', 'Surat', 'Kapsul waktu'][i];
    if (id === 'tanya') return K.QUESTIONS[i];
    if (id === 'diary') { const e = W.diary[i]; return 'H' + K.relDay(W, e.t) + ' ' + K.KIND_NAMES[e.kind] + ((e.flags & 1) ? ' *' : ''); }
    if (id === 'museum') { const k = museumIdx[i]; return (K.isDusty(W, k) ? '~ ' : '') + K.OBJ[k][0]; }
    if (id === 'saku') return i < 6 ? SAKU[i] : 'Wajah layar: ' + FACE_NAMES[T.face];
    if (id === 'buku') {
      if (i === T.books.length) return 'Statistik baca';
      const b = T.books[i];
      return (b.done >= 0 ? 'v ' : Math.floor(b.page * 100 / b.total) + '% ') + b.title;
    }
    if (id === 'lingkar') return i < 5 ? LINGKAR[i] : 'Kenalan (' + T.friends.length + ')';
    if (id === 'friends') return T.friends[i].name;
    const e = W.diary[lettersIdx[i]]; return 'H' + K.relDay(W, e.t) + ' ' + ((e.flags & 1) ? 'belum dibalas' : 'dibalas');
  }
  function listTitle(id) {
    return { temani: 'Temani', arsip: 'Rak dekat pintu', tanya: 'Tanya KIN', diary: 'Buku harian ' + W.diary.length + '/12', museum: 'Museum ' + museumIdx.length + '/22', letters: 'Surat',
      saku: 'Saku', buku: 'Buku', lingkar: 'Lingkar', friends: 'Kenalan' }[id];
  }
  function textActions(v) {
    if (v.id === 'entry') { const e = W.diary[v.param]; if (e && e.kind === K.K.SURAT && (e.flags & 1)) return K.REPLIES; }
    if (v.id === 'capsule' && !W.cap.on) return K.CAPSULES;
    if (v.id === 'sapa' && T.sapaDay !== D()) return T.people.length ? ['Sudah kulakukan', 'Ganti orang'] : ['Sudah kulakukan'];
    if (v.id === 'makna' && T.maknaDay !== D()) return TL.MAKNA_A;
    if (v.id === 'lostinfo' && TL.hasContact(T)) return ['Pasang tanda sekarang'];
    return [];
  }
  function textContent(v) {
    if (v.id === 'note') return [noteTitle, noteBody];
    if (v.id === 'entry') {
      const e = W.diary[v.param], t = K.entryText(W, e), r = K.replyText(e);
      return [K.KIND_NAMES[e.kind] + ' - hari ' + K.relDay(W, e.t), r ? t + '\n\nBalasanmu: ' + r : t];
    }
    if (v.id === 'sapa') {
      if (T.sapaDay === D()) return ['Sapa hari ini', 'Sudah menyapa hari ini. Syalku bertambah satu baris.\n\nBesok aku pilihkan orang lain.'];
      const p = TL.sapaPick(T, D(), W.seed);
      let body = p.text;
      if (p.who >= 0) { const ds = TL.daysSince(T.people[p.who], D()); body += '\n\n' + (ds < 0 ? 'Kamu belum pernah menyapa lewat aku.' : `Terakhir menyapa: ${ds} hari lalu.`); }
      return ['Sapa hari ini', body];
    }
    if (v.id === 'makna') {
      const sum = `Memberi ${T.makna[0]}, menikmati ${T.makna[1]}, bertahan ${T.makna[2]}.`;
      if (T.maknaDay === D()) return ['Makna malam ini', 'Sudah kamu jawab hari ini.\n\nSejauh ini: ' + sum];
      return ['Makna malam ini', TL.maknaQuestion(D(), W.seed) + '\n\nSejauh ini: ' + sum];
    }
    if (v.id === 'lostinfo') {
      if (!TL.hasContact(T)) return ['Mode hilang', 'Isi nomor WA atau IG di Meja KIN dulu. Tanpa kontak, penemu tidak tahu harus menghubungi siapa.'];
      return ['Mode hilang', `Kalau aku tidak disentuh ${T.lostHours} jam, aku memasang tanda "kembalikan aku" dengan kontak dan QR-mu. Buka lagi dengan kode ${T.key.length} tombol yang kamu atur di Meja KIN.`];
    }
    return ['Kapsul waktu', W.cap.on ? 'Sedang kusimpan di bawah bantal. Sampai di hari ke-' + (W.cap.made + 30) + '.\n\n"' + K.CAPSULES[W.cap.msg] + '"' : 'Titipkan satu kalimat untuk dirimu 30 hari lagi.'];
  }
  function paintView() {
    const v = stack[stack.length - 1];
    if (v.id === 'card') return paintCard(false);
    if (v.id === 'qris') return paintQris(false);
    if (v.id === 'time') return paintTime(false);
    if (v.id === 'book') return paintBook(v);
    if (v.id === 'readstats') return paintReadStats();
    if (v.id === 'scarf') return paintScarf();
    buf.fill(0);
    if (isList(v)) {
      header(listTitle(v.id));
      const count = listCount(v.id), maxRows = 10, start = v.sel >= maxRows ? v.sel - maxRows + 1 : 0;
      for (let r = 0; r < maxRows && start + r < count; r++) {
        const i = start + r, y = 22 + r * ROW_H, label = listLabel(v.id, i).slice(0, 32);
        if (i === v.sel) { fillRect(0, y, W_PX, ROW_H - 1, 1); text(6, y + 3, label, true); } else text(6, y + 3, label);
      }
      if (!count) text(6, 26, 'kosong');
      bottomBar('TURUN', 'PILIH', 'KEMBALI');
      return;
    }
    const [title, body] = textContent(v), acts = textActions(v), bodyBottom = 178 - acts.length * ROW_H;
    const lines = wrap(body, 18), cap = Math.floor((bodyBottom - 22) / LINE_H);
    header(title);
    for (let i = 0; i < cap && v.scroll + i < lines.length; i++) text(4, 23 + i * LINE_H, lines[v.scroll + i]);
    const more = lines.length > v.scroll + cap;
    if (more) text(188, bodyBottom - LINE_H, '..');
    acts.forEach((a, i) => {
      const y = bodyBottom + i * ROW_H, s = a.slice(0, 31);
      if (i === v.sel) { fillRect(0, y, W_PX, ROW_H - 1, 1); text(6, y + 3, s, true); } else { fillRect(0, y, W_PX, 1, 1); text(6, y + 3, s); }
    });
    bottomBar(more ? 'GULIR' : (acts.length > 1 ? 'TURUN' : ''), acts.length ? 'PILIH' : 'OKE', 'KEMBALI');
  }
  function paintFace() {
    if (T.lost) return paintLost();
    if (T.face === TL.FACE.CARD) return paintCard(true);
    if (T.face === TL.FACE.QRIS) return paintQris(true);
    if (T.face === TL.FACE.TIME) return paintTime(true);
    paintHome();
  }
  function render(full = false) {
    if (full || partials >= FULL_REFRESH_EVERY) { full = true; partials = 0; } else partials++;
    if (!stack.length) paintFace(); else paintView();
    flush(full);
    save();
    if (opts.onChange) opts.onChange(api);
  }

  // ---------- navigation ----------
  const push = (id, param = 0) => stack.push({ id, sel: 0, scroll: 0, param });
  const note = (t, b) => { noteTitle = t; noteBody = b; stack = []; push('note'); };
  function refreshIndexes() {
    lettersIdx = []; W.diary.forEach((e, i) => { if (e.kind === K.K.SURAT) lettersIdx.push(i); });
    museumIdx = K.owned(W).sort((a, b) => W.museum[a].day - W.museum[b].day || a - b);
  }
  function soulLink() {
    const gift = K.giftFor(K.FRIEND_SIM_SEED, K.dayOf(now));
    const r = K.link(W, now, K.FRIEND_SIM_SEED % 16, gift);
    return r.code ? 'Sudah ada tamu hari ini. Titipan berikutnya besok.' : K.entryText(W, W.diary[0]);
  }
  function temu() {   // the simulator's friend always has the same card
    const card = { name: 'Laras', handle: '@laras.baca', reading: 'Cantik Itu Luka' };
    const isNew = TL.addFriend(T, card, D());
    const mine = TL.currentBook(T);
    return `${isNew ? 'Kenalan baru!' : 'Bertemu lagi!'} ${card.name} (${card.handle}).\n\nIa sedang membaca: ${card.reading}.` +
      (mine ? `\n\nKartumu juga sampai padanya, lengkap dengan "${mine.title}".` : '');
  }
  function chooseList(v) {
    if (v.id === 'temani') {
      if (v.sel < 4) {
        const r = K.ritual(W, now, v.sel);
        note('Di kamar', r.code ? K.NOT_SLEEPY : K.RIT_SAY[v.sel] + (r.kept >= 0 ? ' Ia menyimpan ' + K.OBJ[r.kept][0] + '.' : ''));
      } else if (v.sel === 4) push('tanya');
      else note('Soul Link', soulLink());
    } else if (v.id === 'arsip') { refreshIndexes(); push(['diary', 'museum', 'letters', 'capsule'][v.sel]); }
    else if (v.id === 'tanya') { const a = K.ask(W, now, v.sel); noteTitle = K.QUESTIONS[v.sel]; noteBody = a; push('note'); }
    else if (v.id === 'diary') { if (v.sel < W.diary.length) push('entry', v.sel); }
    else if (v.id === 'letters') { if (v.sel < lettersIdx.length) push('entry', lettersIdx[v.sel]); }
    else if (v.id === 'museum') {
      const k = museumIdx[v.sel]; if (k === undefined) return;
      const dusty = K.openObject(W, now, k), m = W.museum[k];
      noteTitle = K.OBJ[k][0];
      noteBody = K.OBJ[k][1] + '\n\nHari ke-' + (m.day - K.dayOf(W.birth) + 1) + ' - ' + K.SRC_NAMES[m.src] + '\nDipegang ' + m.n + ' kali' + (dusty ? '\n\nBerdebu. Kubersihkan sekarang.' : '');
      push('note');
    } else if (v.id === 'saku') {
      if (v.sel < 3) push(['card', 'qris', 'time'][v.sel]);
      else if (v.sel === 3) push('buku');
      else if (v.sel === 4) push('lingkar');
      else if (v.sel === 5) push('lostinfo');
      else T.face = (T.face + 1) % 4;
    } else if (v.id === 'buku') { if (v.sel < T.books.length) push('book', v.sel); else push('readstats'); }
    else if (v.id === 'lingkar') {
      if (v.sel === 0) push('sapa');
      else if (v.sel === 1) push('makna');
      else if (v.sel === 2) { noteTitle = 'Jalan kagum'; noteBody = TL.kagumText(D(), W.seed); push('note'); }
      else if (v.sel === 3) push('scarf');
      else if (v.sel === 4) { noteTitle = 'Temu'; noteBody = temu(); push('note'); }
      else push('friends');
    } else if (v.id === 'friends') {
      const f = T.friends[v.sel]; if (!f) return;
      noteTitle = f.name; noteBody = `${f.handle}\n\nBertemu hari ke-${K.relDay(W, f.day * 1440)}.` + (f.reading ? `\nSedang membaca: ${f.reading}` : ''); push('note');
    }
  }
  function chooseAction(v) {
    if (v.id === 'entry') { if (K.reply(W, now, v.param, v.sel)) v.sel = 0; }
    else if (v.id === 'capsule') { if (K.capsule(W, now, v.sel)) note('Kapsul waktu', 'Kulipat dan kuselipkan di bawah bantal. Sampai jumpa di hari ke-' + (W.cap.made + 30) + '.'); }
    else if (v.id === 'sapa') {
      if (v.sel === 1) { T.sapaSkip++; return; }
      const p = TL.sapaPick(T, D(), W.seed);
      if (TL.sapaDone(T, D(), p.who)) { noteTitle = 'Sapa'; noteBody = TL.SAPA_SAY[K.mix(W.seed, D(), 0x5c) % 3]; stack.pop(); push('note'); }
    } else if (v.id === 'makna') {
      const a = v.sel;
      if (TL.maknaAnswer(T, D(), a)) { noteTitle = 'Makna'; noteBody = TL.MAKNA_SAY[a]; stack.pop(); push('note'); }
    } else if (v.id === 'lostinfo') { TL.setLost(T, now, true); lostMsg = ''; stack = []; }
  }
  function bookPress(v, btn) {
    const b = T.books[v.param];
    if (btn === 'C' || b.done >= 0) { stack.pop(); return; }
    if (btn === 'A') { v.sel = (v.sel + 1) % 3; return; }
    const r = TL.readPages(T, D(), v.param, v.sel === 0 ? 1 : v.sel === 1 ? 10 : b.total);
    if (r === 1) { noteTitle = 'Selesai!'; noteBody = `"${b.title}" selesai. Buku ke-${T.finished}. Kutaruh di meja kamarku supaya aku ikut membacanya.`; push('note'); }
  }
  function press(btn) {
    K.advance(W, now);
    if (T.lost && !stack.length) {
      const r = TL.lostPress(T, btn);
      lostMsg = r === 'wrong' ? 'kode salah' : '';
      if (r === 'open') {
        T.lastPress = now;
        const moves = T.trail.map(t => `- ${TL.DAY_NAMES[TL.weekday(K.dayOf(t))]} ${TL.hhmm(t % 1440)}`).join('\n');
        note('Selamat datang kembali', 'Aku senang kamu menemukanku.' + (T.trail.length ? `\n\nSelama hilang aku dipindahkan ${T.trail.length} kali:\n${moves}` : '\n\nSelama hilang aku tidak dipindahkan.'));
      }
      return render();
    }
    T.lastPress = now;
    if (!stack.length) {
      K.poke(W, now);
      push(btn === 'A' ? 'temani' : btn === 'B' ? 'arsip' : 'saku');
      return render();
    }
    const v = stack[stack.length - 1];
    if (v.id === 'book') { bookPress(v, btn); return render(); }
    if (CUSTOM.includes(v.id)) {
      if (btn === 'C' || (btn === 'B' && (v.id === 'readstats' || v.id === 'scarf'))) stack.pop();
      else if (btn === 'B') { const f = { card: 1, qris: 2, time: 3 }[v.id]; T.face = T.face === f ? 0 : f; }
      return render();
    }
    if (btn === 'C') { stack.pop(); return render(); }
    if (isList(v)) {
      const count = listCount(v.id);
      if (btn === 'A' && count) v.sel = (v.sel + 1) % count;
      if (btn === 'B' && count) chooseList(v);
      return render();
    }
    const acts = textActions(v);
    if (btn === 'A') {
      const [, body] = textContent(v), cap = Math.floor((178 - acts.length * ROW_H - 22) / LINE_H);
      if (wrap(body, 18).length > v.scroll + cap) v.scroll++;
      else if (acts.length > 1) v.sel = (v.sel + 1) % acts.length;
    } else if (btn === 'B') { if (acts.length) chooseAction(v); else stack.pop(); }
    render();
  }
  // tap on the screen: bottom bar = buttons, rows = choose directly
  function tap(x, y) {
    if (y >= 181) return press(x < 67 ? 'A' : x < 134 ? 'B' : 'C');
    if (!stack.length) return press('A');
    const v = stack[stack.length - 1];
    if (isList(v)) {
      const count = listCount(v.id), start = v.sel >= 10 ? v.sel - 9 : 0, r = Math.floor((y - 22) / ROW_H);
      if (y >= 22 && r >= 0 && r < 10 && start + r < count) { v.sel = start + r; press('B'); }
      return;
    }
    if (v.id === 'book') {
      const b = T.books[v.param], top = 178 - 3 * ROW_H;
      if (b.done < 0 && y >= top) { const i = Math.floor((y - top) / ROW_H); if (i < 3) { v.sel = i; press('B'); } }
      return;
    }
    if (CUSTOM.includes(v.id)) return;
    const acts = textActions(v), bodyBottom = 178 - acts.length * ROW_H;
    if (acts.length && y >= bodyBottom) { const i = Math.floor((y - bodyBottom) / ROW_H); if (i < acts.length) { v.sel = i; press('B'); } }
  }

  // ---------- time and the outside world ----------
  function afterTime() { if (TL.checkLost(T, now)) lostMsg = ''; }
  function passTime(minutes) { now += minutes; K.advance(W, now); afterTime(); stack = []; render(); }
  function nextMorning() { const m = now % 1440; passTime(m < 390 ? 390 - m : 1440 - m + 390); }
  function goAway(days) {
    now += days * 1440; K.advance(W, now); afterTime();
    if (T.lost) { TL.lostMoved(T, now - 1440 * 2 + 615); TL.lostMoved(T, now - 1440 + 1210); stack = []; return render(true); }
    K.poke(W, now); T.lastPress = now;
    const e = W.diary[0];
    if (e && e.kind === K.K.PULANG) note('Kepulangan', K.entryText(W, e)); else stack = [];
    render(true);
  }
  function walk(minutes) {
    now += minutes;
    const found = K.move(W, now, minutes);
    if (T.lost) { TL.lostMoved(T, now); stack = []; return render(); }
    note('Jalan bersama', found.length ? K.entryText(W, W.diary[0]) : 'Kita berjalan ' + minutes + ' menit. ' + (W.moveFinds >= 2 ? 'Kantongku sudah penuh untuk hari ini.' : 'Belum ada yang menarik di jalan.'));
    render();
  }
  function bump() { K.advance(W, now); note('Soul Link', soulLink()); render(); }
  function meet() { K.advance(W, now); noteTitle = 'Temu'; noteBody = temu(); stack = []; push('note'); render(); }
  function reset() {
    try { localStorage.removeItem(key); localStorage.removeItem(toolsKey); } catch (e) { /* ignore */ }
    W = null; fresh(); T = TL.newTools(); sampleTools(T, K.dayOf(now)); render(true);
  }
  function openScreen(id) { stack = []; push('saku'); if (id) push(id); render(); }

  const api = {
    press, tap, passTime, nextMorning, goAway, walk, bump, meet, reset, openScreen,
    get world() { return W; }, get tools() { return T; }, get now() { return now; },
    journal: () => K.journal(W),
    setBattery(v) { mv = v; render(); },
    setTools(t) { T = Object.assign(TL.newTools(), t); qrCache.clear(); stack = []; render(true); },
  };
  load();
  K.advance(W, now);
  if (!T.lastPress) T.lastPress = now;
  render(true);
  return api;
}
