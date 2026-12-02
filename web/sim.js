// KIN S1 simulator: the 200x200 e-paper screen and three buttons, in the browser.
// Screens are a straight port of firmware/src/ui.cpp and art.cpp, the life is web/world.js,
// and text uses the firmware's own 5x7 font, so what you see here is what the device shows.
import * as K from './world.js';
import { FONT5X7 } from './font5x7.js';

const W_PX = 200, H_PX = 200, CHARS = 32, LINE_H = 10, ROW_H = 14, FULL_REFRESH_EVERY = 8, BAT_LOW = 3450;
const FONT = Uint8Array.from(FONT5X7.match(/../g), h => parseInt(h, 16));
const SPRITE = ['......##......', '.....#oo#.....', '......##......', '......#.......', '...########...',
  '..#oooooooo#..', '.#oooooooooo#.', '.#ooXXooXXoo#.', '.#ooXXooXXoo#.', '.#oooooooooo#.',
  '.#ooooXXoooo#.', '..#oooooooo#..', '...########...', '...#o#..#o#...', '...##....##...'];

export function createKin(canvas, opts = {}) {
  const ctx = canvas.getContext('2d');
  canvas.width = W_PX; canvas.height = H_PX;
  const buf = new Uint8Array(W_PX * H_PX); // 1 = ink
  const INK = opts.ink || [24, 24, 22], PAPER = opts.paper || [221, 221, 212];
  const key = opts.storageKey || 'kin.s1.sim.v1';
  let W, now, partials = 0, mv = 3980;
  let stack = [], noteTitle = '', noteBody = '', lettersIdx = [], museumIdx = [];

  // ---------- persistence ----------
  function load() {
    try {
      const o = JSON.parse(localStorage.getItem(key));
      if (o && o.W && o.W.v === K.VERSION && typeof o.now === 'number') { W = o.W; now = o.now; return; }
    } catch (e) { /* storage blocked */ }
    fresh();
  }
  function fresh() {
    const d = new Date();
    const birth = K.minutesFrom(d.getFullYear() < 2026 ? 2026 : d.getFullYear(), d.getMonth() + 1, d.getDate(), d.getHours(), d.getMinutes());
    W = K.newWorld((Math.random() * 4294967296) >>> 0, birth);
    now = birth;
    stack = [];
  }
  function save() { try { localStorage.setItem(key, JSON.stringify({ W, now })); } catch (e) { /* ignore */ } }

  // ---------- pixels ----------
  const set = (x, y, ink) => { if (x >= 0 && y >= 0 && x < W_PX && y < H_PX) buf[y * W_PX + x] = ink ? 1 : 0; };
  function fillRect(x, y, w, h, ink) { for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) set(i, j, ink); }
  function drawRect(x, y, w, h) { fillRect(x, y, w, 1, 1); fillRect(x, y + h - 1, w, 1, 1); fillRect(x, y, 1, h, 1); fillRect(x + w - 1, y, 1, h, 1); }
  function text(x, y, s, inverse = false) {
    for (let n = 0; n < s.length; n++) {
      let c = s.charCodeAt(n); if (c < 32 || c > 126) c = 63;
      const o = (c - 32) * 5;
      for (let col = 0; col < 5; col++) { const b = FONT[o + col]; for (let row = 0; row < 8; row++) if (b & (1 << row)) set(x + n * 6 + col, y + row, !inverse); }
    }
  }
  const textCenter = (cx, y, s) => text(cx - s.length * 3, y, s);
  function wrap(s, maxLines) {
    const out = [];
    for (const para of s.split('\n')) {
      if (!para) { out.push(''); continue; }
      let cur = '';
      for (let w of para.split(' ')) {
        if (!w) continue;
        if (w.length > CHARS) w = w.slice(0, CHARS);
        if (cur && cur.length + 1 + w.length > CHARS) { out.push(cur); cur = ''; }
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
  function meter(x, y, label, v) {
    text(x, y, label); const lx = x + label.length * 6 + 4;
    for (let i = 0; i < 5; i++) { if (i < v) fillRect(lx + i * 9, y - 1, 7, 9, 1); else drawRect(lx + i * 9, y - 1, 7, 9); }
  }
  function paintHome() {
    buf.fill(0); topBar(); drawScene();
    text(4, 147, mv < BAT_LOW ? 'mengantuk... isi daya, ya' : K.ACTIVITIES[K.activity(W)]);
    meter(4, 163, 'teh', W.warmth); meter(104, 163, 'rehat', W.rest);
    if (K.firstUnanswered(W) >= 0) text(178, 147, '[*]');
    bottomBar('TEMANI', 'ARSIP', 'TANYA');
  }
  const LIST_IDS = ['temani', 'arsip', 'tanya', 'diary', 'museum', 'letters'];
  const isList = v => LIST_IDS.includes(v.id);
  function listCount(id) { return { temani: 5, arsip: 4, tanya: 4, diary: W.diary.length, museum: museumIdx.length, letters: lettersIdx.length }[id]; }
  function listLabel(id, i) {
    if (id === 'temani') return i < 4 ? K.RITUALS[i] : 'Soul Link';
    if (id === 'arsip') return ['Buku harian', 'Museum', 'Surat', 'Kapsul waktu'][i];
    if (id === 'tanya') return K.QUESTIONS[i];
    if (id === 'diary') { const e = W.diary[i]; return 'H' + K.relDay(W, e.t) + ' ' + K.KIND_NAMES[e.kind] + ((e.flags & 1) ? ' *' : ''); }
    if (id === 'museum') { const k = museumIdx[i]; return (K.isDusty(W, k) ? '~ ' : '') + K.OBJ[k][0]; }
    const e = W.diary[lettersIdx[i]]; return 'H' + K.relDay(W, e.t) + ' ' + ((e.flags & 1) ? 'belum dibalas' : 'dibalas');
  }
  function listTitle(id) {
    return { temani: 'Temani', arsip: 'Rak dekat pintu', tanya: 'Tanya KIN', diary: 'Buku harian ' + W.diary.length + '/12', museum: 'Museum ' + museumIdx.length + '/22', letters: 'Surat' }[id];
  }
  function textActions(v) {
    if (v.id === 'entry') { const e = W.diary[v.param]; if (e && e.kind === K.K.SURAT && (e.flags & 1)) return K.REPLIES; }
    if (v.id === 'capsule' && !W.cap.on) return K.CAPSULES;
    return [];
  }
  function textContent(v) {
    if (v.id === 'note') return [noteTitle, noteBody];
    if (v.id === 'entry') {
      const e = W.diary[v.param], t = K.entryText(W, e), r = K.replyText(e);
      return [K.KIND_NAMES[e.kind] + ' - hari ' + K.relDay(W, e.t), r ? t + '\n\nBalasanmu: ' + r : t];
    }
    return ['Kapsul waktu', W.cap.on ? 'Sedang kusimpan di bawah bantal. Sampai di hari ke-' + (W.cap.made + 30) + '.\n\n"' + K.CAPSULES[W.cap.msg] + '"' : 'Titipkan satu kalimat untuk dirimu 30 hari lagi.'];
  }
  function paintView() {
    const v = stack[stack.length - 1];
    buf.fill(0);
    if (isList(v)) {
      text(4, 6, listTitle(v.id)); fillRect(0, 17, W_PX, 1, 1);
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
    text(4, 6, title.slice(0, 32)); fillRect(0, 17, W_PX, 1, 1);
    for (let i = 0; i < cap && v.scroll + i < lines.length; i++) text(4, 23 + i * LINE_H, lines[v.scroll + i]);
    const more = lines.length > v.scroll + cap;
    if (more) text(188, bodyBottom - LINE_H, '..');
    acts.forEach((a, i) => {
      const y = bodyBottom + i * ROW_H, s = a.slice(0, 31);
      if (i === v.sel) { fillRect(0, y, W_PX, ROW_H - 1, 1); text(6, y + 3, s, true); } else { fillRect(0, y, W_PX, 1, 1); text(6, y + 3, s); }
    });
    bottomBar(more ? 'GULIR' : (acts.length > 1 ? 'TURUN' : ''), acts.length ? 'PILIH' : 'OKE', 'KEMBALI');
  }
  function render(full = false) {
    if (full || partials >= FULL_REFRESH_EVERY) { full = true; partials = 0; } else partials++;
    if (!stack.length) paintHome(); else paintView();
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
  function chooseList(v) {
    if (v.id === 'temani') {
      if (v.sel < 4) {
        const r = K.ritual(W, now, v.sel);
        note('Di kamar', r.code ? K.NOT_SLEEPY : K.RIT_SAY[v.sel] + (r.kept >= 0 ? ' Ia menyimpan ' + K.OBJ[r.kept][0] + '.' : ''));
      } else note('Soul Link', soulLink());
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
    }
  }
  function chooseAction(v) {
    if (v.id === 'entry') { if (K.reply(W, now, v.param, v.sel)) v.sel = 0; }
    else if (v.id === 'capsule') { if (K.capsule(W, now, v.sel)) note('Kapsul waktu', 'Kulipat dan kuselipkan di bawah bantal. Sampai jumpa di hari ke-' + (W.cap.made + 30) + '.'); }
  }
  function press(btn) {
    K.advance(W, now);
    if (!stack.length) {
      K.poke(W, now);
      push(btn === 'A' ? 'temani' : btn === 'B' ? 'arsip' : 'tanya');
      return render();
    }
    const v = stack[stack.length - 1];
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
    const acts = textActions(v), bodyBottom = 178 - acts.length * ROW_H;
    if (acts.length && y >= bodyBottom) { const i = Math.floor((y - bodyBottom) / ROW_H); if (i < acts.length) { v.sel = i; press('B'); } }
  }

  // ---------- time and the outside world ----------
  function passTime(minutes) { now += minutes; K.advance(W, now); stack = []; render(); }
  function nextMorning() { const m = now % 1440; passTime(m < 390 ? 390 - m : 1440 - m + 390); }
  function goAway(days) {
    now += days * 1440; K.advance(W, now); K.poke(W, now);
    const e = W.diary[0];
    if (e && e.kind === K.K.PULANG) note('Kepulangan', K.entryText(W, e)); else stack = [];
    render(true);
  }
  function walk(minutes) {
    now += minutes;
    const found = K.move(W, now, minutes);
    note('Jalan bersama', found.length ? K.entryText(W, W.diary[0]) : 'Kita berjalan ' + minutes + ' menit. ' + (W.moveFinds >= 2 ? 'Kantongku sudah penuh untuk hari ini.' : 'Belum ada yang menarik di jalan.'));
    render();
  }
  function bump() { K.advance(W, now); note('Soul Link', soulLink()); render(); }
  function reset() { try { localStorage.removeItem(key); } catch (e) { /* ignore */ } fresh(); render(true); }

  const api = {
    press, tap, passTime, nextMorning, goAway, walk, bump, reset,
    get world() { return W; }, get now() { return now; },
    journal: () => K.journal(W),
    setBattery(v) { mv = v; render(); },
  };
  load();
  K.advance(W, now);
  render(true);
  return api;
}
