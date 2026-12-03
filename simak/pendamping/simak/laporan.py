"""Laporan rapat: catatan.md untuk ditempel di chat/dokumen, laporan.html untuk dibuka di browser.

laporan.html berdiri sendiri: tanpa internet, tanpa CDN. Audio diputar dari audio.wav di folder yang sama.
Warna pembicara memakai palet kategori tervalidasi (urutan tetap, aman buta warna untuk lajur bersebelahan).
"""
import html as _h
import json

# slot kategori: (terang, gelap)
WARNA = [("#257de0", "#338ced"), ("#f47230", "#e76624"), ("#00b894", "#00a888"), ("#f2a600", "#d28e05"),
         ("#ee7fac", "#e24d8b"), ("#008a17", "#0aac23"), ("#6a4ce2", "#9887ef"), ("#ec4647", "#eb6263")]


def _w(s):
    s = float(s or 0)
    return f"{int(s // 60):02d}:{int(s % 60):02d}" if s < 3600 else f"{int(s // 3600)}:{int(s % 3600 // 60):02d}:{int(s % 60):02d}"


def markdown(d):
    n = d["notulen"]
    nama = [p["nama"] for p in d["pembicara"]]
    st = d["statistik"]
    out = [f"# {n['judul']}", "",
           f"{d['mulai'].replace('T', ' ')} · {_w(d['durasi'])} · {', '.join(nama)}", "",
           "## Ringkasan", "", n["ringkasan"], ""]
    if n["poin"]:
        out += ["## Poin penting", ""] + [f"- {p}" for p in n["poin"]] + [""]
    if n["keputusan"]:
        out += ["## Keputusan", ""] + [f"- {k['isi']} ({_w(k['detik'])})" for k in n["keputusan"]] + [""]
    if n["tugas"]:
        out += ["## Tugas", ""]
        for t in n["tugas"]:
            extra = " · ".join(x for x in [t.get("pemilik") and f"**{t['pemilik']}**", t.get("tenggat")] if x)
            out.append(f"- [ ] {t['isi']}" + (f" ({extra})" if extra else "") + f" · {_w(t['detik'])}")
        out.append("")
    if n["pertanyaan_terbuka"]:
        out += ["## Pertanyaan terbuka", ""] + [f"- {q}" for q in n["pertanyaan_terbuka"]] + [""]
    if d.get("tugas_lama"):
        out += ["## Belum selesai dari rapat sebelumnya", ""]
        out += [f"- [ ] {t['isi']}" + (f" (**{t['pemilik']}**)" if t.get("pemilik") else "") + f" · {t['rapat']}"
                for t in d["tugas_lama"]] + [""]
    out += ["## Dinamika", "", "| Pembicara | Bicara | Bagian | Giliran | Terpanjang | Memotong |", "|---|---:|---:|---:|---:|---:|"]
    for i, p in enumerate(st["pembicara"]):
        out.append(f"| {nama[i]} | {_w(p['bicara'])} | {p['bagian']:.0%} | {p['giliran']} | {_w(p['terpanjang'])} | {p['memotong']} |")
    if st["keseimbangan"] is not None:
        out += ["", f"Keseimbangan bicara: **{st['keseimbangan']}/100**"]
    if d.get("saran"):
        out += [""] + [f"> {s}" for s in d["saran"]]
    if d["ucapan"]:
        out += ["", "## Transkrip", ""]
        out += [f"**{_w(u['mulai'])} {nama[u['pembicara']]}:** {u['teks']}  " for u in d["ucapan"]]
    out += ["", f"<sub>Dibuat SIMAK · ringkasan: {n.get('oleh', '-')}</sub>", ""]
    return "\n".join(out)


def html(d):
    data = json.dumps(d, ensure_ascii=False, default=float).replace("</", "<\\/")
    warna = json.dumps(WARNA)
    return (_TEMPLATE.replace("__JUDUL__", _h.escape(d["notulen"]["judul"]))
            .replace("__DATA__", data).replace("__WARNA__", warna))


_TEMPLATE = r"""<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>__JUDUL__ · SIMAK</title>
<style>
:root {
  color-scheme: light;
  --bg: #f6f5f2; --surface-1: #ffffff; --line: #e4e2dc; --grid: #ecebe6;
  --text-primary: #191919; --text-secondary: #666666; --accent: #191919;
  --mark: #fff3c4;
}
@media (prefers-color-scheme: dark) {
  :root:where(:not([data-theme="light"])) {
    color-scheme: dark;
    --bg: #111111; --surface-1: #191919; --line: #2c2c2c; --grid: #242424;
    --text-primary: #efefef; --text-secondary: #9c9c9c; --accent: #efefef; --mark: #3d3416;
  }
}
* { box-sizing: border-box; }
body { margin: 0; background: var(--bg); color: var(--text-primary);
  font: 15px/1.55 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
.wrap { max-width: 980px; margin: 0 auto; padding: 24px 20px 120px; }
header h1 { font-size: 26px; line-height: 1.25; margin: 0 0 6px; letter-spacing: -0.01em; }
.meta { color: var(--text-secondary); font-size: 14px; }
.chips { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 12px; }
.chip { display: inline-flex; align-items: center; gap: 6px; padding: 3px 10px 3px 6px; border: 1px solid var(--line);
  border-radius: 999px; background: var(--surface-1); font-size: 13px; }
.dot { width: 10px; height: 10px; border-radius: 50%; flex: none; }
.player { position: sticky; top: 0; z-index: 5; background: var(--bg); padding: 10px 0; margin: 16px 0 8px;
  border-bottom: 1px solid var(--line); display: flex; gap: 10px; align-items: center; }
.player audio { width: 100%; height: 36px; }
.noaudio { font-size: 13px; color: var(--text-secondary); }
section { background: var(--surface-1); border: 1px solid var(--line); border-radius: 12px; padding: 18px 20px; margin: 14px 0; }
section h2 { font-size: 13px; text-transform: uppercase; letter-spacing: .06em; color: var(--text-secondary); margin: 0 0 12px; font-weight: 600; }
.grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; }
.grid2 > section { margin: 0; }
@media (max-width: 760px) { .grid2 { grid-template-columns: 1fr; } }
ul.items { list-style: none; padding: 0; margin: 0; }
ul.items li { display: flex; gap: 10px; align-items: flex-start; padding: 7px 0; border-top: 1px solid var(--grid); }
ul.items li:first-child { border-top: 0; }
.t { font: 12px ui-monospace, SFMono-Regular, Consolas, monospace; color: var(--text-secondary); background: none;
  border: 1px solid var(--line); border-radius: 6px; padding: 1px 6px; cursor: pointer; flex: none; margin-top: 2px; }
.t:hover { border-color: var(--text-secondary); color: var(--text-primary); }
.tag { font-size: 12px; color: var(--text-secondary); }
.owner { font-weight: 600; }
.src { font-size: 11px; border: 1px solid var(--line); border-radius: 4px; padding: 0 4px; color: var(--text-secondary); }
input[type=checkbox] { margin-top: 5px; width: 16px; height: 16px; accent-color: var(--accent); }
li.done .txt { text-decoration: line-through; color: var(--text-secondary); }
.empty { color: var(--text-secondary); font-size: 14px; }
.lede { font-size: 16px; margin: 0; }
.chart-wrap { position: relative; }
svg text { fill: var(--text-secondary); font-size: 11px; }
svg .lbl { fill: var(--text-primary); font-size: 12px; }
.tip { position: absolute; pointer-events: none; background: var(--surface-1); color: var(--text-primary);
  border: 1px solid var(--line); border-radius: 8px; padding: 6px 9px; font-size: 12px; box-shadow: 0 4px 14px rgba(0,0,0,.12);
  white-space: nowrap; display: none; z-index: 4; }
.legend { display: flex; gap: 14px; flex-wrap: wrap; font-size: 12px; color: var(--text-secondary); margin-top: 8px; }
.legend span { display: inline-flex; gap: 6px; align-items: center; }
table { width: 100%; border-collapse: collapse; font-size: 13px; font-variant-numeric: tabular-nums; }
th, td { text-align: right; padding: 6px 8px; border-top: 1px solid var(--grid); }
th { color: var(--text-secondary); font-weight: 500; border-top: 0; }
th:first-child, td:first-child { text-align: left; }
.big { font-size: 34px; font-weight: 650; letter-spacing: -0.02em; line-height: 1; }
.big small { font-size: 14px; color: var(--text-secondary); font-weight: 400; }
.advice { margin: 10px 0 0; padding-left: 18px; }
.advice li { margin: 4px 0; }
.search { width: 100%; padding: 9px 12px; border: 1px solid var(--line); border-radius: 8px; background: var(--bg);
  color: var(--text-primary); font: inherit; margin-bottom: 10px; }
.line { display: grid; grid-template-columns: 58px 1fr; gap: 10px; padding: 6px 4px; border-radius: 6px; }
.line.now { background: var(--grid); }
.line .who { font-weight: 600; font-size: 13px; display: inline-flex; gap: 6px; align-items: center; }
.line p { margin: 2px 0 0; }
.line.hl p { background: linear-gradient(transparent 55%, var(--mark) 55%); }
mark { background: var(--mark); color: inherit; padding: 0 1px; }
footer { color: var(--text-secondary); font-size: 12px; margin-top: 24px; }
</style>
</head>
<body>
<div class="wrap">
<header>
  <h1 id="judul"></h1>
  <div class="meta" id="meta"></div>
  <div class="chips" id="chips"></div>
</header>
<div class="player"><audio id="audio" controls preload="metadata" src="audio.wav"></audio></div>

<section><h2>Ringkasan</h2><p class="lede" id="ringkasan"></p><ul class="items" id="poin" style="margin-top:10px"></ul></section>
<div class="grid2">
  <section><h2>Tugas</h2><ul class="items" id="tugas"></ul></section>
  <section><h2>Keputusan</h2><ul class="items" id="keputusan"></ul></section>
</div>
<section id="sec-lama" hidden><h2>Belum selesai dari rapat sebelumnya</h2><ul class="items" id="lama"></ul></section>
<section id="sec-tanya" hidden><h2>Pertanyaan terbuka</h2><ul class="items" id="tanya"></ul></section>

<section>
  <h2>Linimasa</h2>
  <div class="chart-wrap" id="tl-wrap"><svg id="tl" width="100%" role="img" aria-label="Linimasa siapa bicara kapan"></svg><div class="tip" id="tl-tip"></div></div>
  <div class="legend" id="tl-legend"></div>
</section>

<div class="grid2">
  <section>
    <h2>Siapa bicara berapa lama</h2>
    <div class="chart-wrap" id="bar-wrap"><svg id="bar" width="100%" role="img" aria-label="Bagian waktu bicara per orang"></svg><div class="tip" id="bar-tip"></div></div>
    <div style="display:flex;gap:28px;margin-top:12px;align-items:flex-end">
      <div><div class="big" id="seimbang"></div><div class="tag">keseimbangan bicara</div></div>
      <div><div class="big" id="ganti"></div><div class="tag">pergantian pembicara</div></div>
    </div>
  </section>
  <section>
    <h2>Posisi duduk (dari arah suara)</h2>
    <div class="chart-wrap" id="seat-wrap"><svg id="seat" width="100%" viewBox="0 0 320 204" role="img" aria-label="Perkiraan posisi duduk"></svg><div class="tip" id="seat-tip"></div></div>
    <div class="tag">Dua mikrofon tidak bisa membedakan depan dan belakang. Orang di seberang bisa tampil di sisi yang sama.</div>
  </section>
</div>

<section>
  <h2>Dinamika</h2>
  <table id="tabel"></table>
  <ul class="advice" id="saran"></ul>
</section>

<section>
  <h2>Transkrip</h2>
  <input class="search" id="cari" type="search" placeholder="Cari kata, nama, angka...">
  <div id="transkrip"></div>
</section>
<footer id="foot"></footer>
</div>

<script id="data" type="application/json">__DATA__</script>
<script>
const D = JSON.parse(document.getElementById('data').textContent);
const PAL = __WARNA__;
const dark = matchMedia('(prefers-color-scheme: dark)').matches && document.documentElement.dataset.theme !== 'light';
const col = i => PAL[i % PAL.length][dark ? 1 : 0];
const names = D.pembicara.map(p => p.nama);
const $ = id => document.getElementById(id);
const esc = s => String(s ?? '').replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const fmt = s => { s = Math.max(0, +s || 0); const h = Math.floor(s/3600), m = Math.floor(s%3600/60), x = Math.floor(s%60);
  return (h ? h + ':' + String(m).padStart(2,'0') : String(m).padStart(2,'0')) + ':' + String(x).padStart(2,'0'); };
const audio = $('audio');
audio.addEventListener('error', () => { audio.replaceWith(Object.assign(document.createElement('div'),
  {className:'noaudio', textContent:'audio.wav tidak ditemukan di folder ini. Laporan tetap bisa dibaca.'})); });
// Server tanpa dukungan Range (mis. python -m http.server) membuat WAV tidak bisa dilompati.
// Bila begitu, muat sekali seluruh berkas ke memori lalu lompat.
let dimuat = false;
const bisaLompat = t => { const r = audio.seekable; for (let i = 0; i < r.length; i++) if (t >= r.start(i) && t <= r.end(i)) return true; return false; };
async function seek(s) {
  if (!audio.isConnected) return;
  const t = Math.max(0, s - 1);
  if (!bisaLompat(t) && !dimuat && location.protocol !== 'file:') {
    dimuat = true;
    try {
      const b = await (await fetch(audio.currentSrc || audio.src)).blob();
      audio.src = URL.createObjectURL(b);
      await new Promise(r => audio.addEventListener('loadedmetadata', r, {once: true}));
    } catch (e) { /* tetap putar dari posisi yang bisa */ }
  }
  audio.currentTime = t;
  audio.play().catch(() => {});
}
const tbtn = s => `<button class="t" onclick="seek(${+s})" title="Putar dari sini">${fmt(s)}</button>`;

// header
const N = D.notulen;
$('judul').textContent = N.judul;
const tgl = new Date(D.mulai);
$('meta').textContent = tgl.toLocaleDateString('id-ID', {weekday:'long', day:'numeric', month:'long', year:'numeric'})
  + ', ' + tgl.toLocaleTimeString('id-ID', {hour:'2-digit', minute:'2-digit'}) + (D.waktu_pasti ? '' : ' (perkiraan)')
  + ' · ' + fmt(D.durasi) + ' · ' + names.length + ' pembicara';
$('chips').innerHTML = D.pembicara.map((p, i) => `<span class="chip"><span class="dot" style="background:${col(i)}"></span>${esc(p.nama)}</span>`).join('');
$('ringkasan').textContent = N.ringkasan;
$('poin').innerHTML = N.poin.map(p => `<li><span class="txt">${esc(p)}</span></li>`).join('');

// tugas dengan centang yang diingat browser
const key = 'simak:' + D.id;
const done = JSON.parse(localStorage.getItem(key) || '{}');
$('tugas').innerHTML = N.tugas.length ? N.tugas.map((t, i) => `<li class="${done[i] ? 'done' : ''}">
  <input type="checkbox" data-i="${i}" ${done[i] ? 'checked' : ''} aria-label="Selesai">
  <div style="flex:1"><span class="txt">${esc(t.isi)}</span><br><span class="tag">${t.pemilik ? `<span class="owner">${esc(t.pemilik)}</span>` : 'belum ada pemilik'}${t.tenggat ? ' · ' + esc(t.tenggat) : ''}</span></div>
  ${tbtn(t.detik)}</li>`).join('') : '<li class="empty">Tidak ada tugas yang tertangkap.</li>';
$('tugas').addEventListener('change', e => { const i = e.target.dataset.i; done[i] = e.target.checked;
  e.target.closest('li').classList.toggle('done', e.target.checked); localStorage.setItem(key, JSON.stringify(done)); });
$('keputusan').innerHTML = N.keputusan.length ? N.keputusan.map(k => `<li><span class="txt" style="flex:1">${esc(k.isi)}</span>${tbtn(k.detik)}</li>`).join('')
  : '<li class="empty">Tidak ada keputusan yang tertangkap.</li>';
if (D.tugas_lama && D.tugas_lama.length) { $('sec-lama').hidden = false;
  $('lama').innerHTML = D.tugas_lama.map(t => `<li><span class="txt" style="flex:1">${esc(t.isi)}${t.pemilik ? ` · <span class="owner">${esc(t.pemilik)}</span>` : ''}</span><span class="tag">${esc(t.rapat)}</span></li>`).join(''); }
if (N.pertanyaan_terbuka.length) { $('sec-tanya').hidden = false;
  $('tanya').innerHTML = N.pertanyaan_terbuka.map(q => `<li>${esc(q)}</li>`).join(''); }

// tooltip helper
function tip(wrap, el, html, ev) { const r = wrap.getBoundingClientRect(); el.innerHTML = html; el.style.display = 'block';
  let x = ev.clientX - r.left + 12, y = ev.clientY - r.top + 12; if (x + el.offsetWidth > r.width) x -= el.offsetWidth + 24;
  el.style.left = x + 'px'; el.style.top = y + 'px'; }
function hide(el) { el.style.display = 'none'; }

// linimasa: satu lajur per orang, tanda tombol di atas
function drawTimeline() {
  const svg = $('tl'), W = svg.clientWidth || 900, L = 86, R = 12, lane = 22, gap = 6, top = 22;
  const H = top + names.length * (lane + gap) + 22; svg.setAttribute('height', H); svg.setAttribute('viewBox', `0 0 ${W} ${H}`);
  const x = s => L + (W - L - R) * s / Math.max(D.durasi, 1);
  let g = '';
  const step = [30, 60, 120, 300, 600, 900, 1800].find(v => D.durasi / v <= 8) || 3600;
  for (let s = 0; s <= D.durasi; s += step) g += `<line x1="${x(s)}" x2="${x(s)}" y1="${top - 4}" y2="${H - 18}" stroke="var(--grid)"/><text x="${x(s)}" y="${H - 4}" text-anchor="middle">${fmt(s)}</text>`;
  names.forEach((n, i) => { const y = top + i * (lane + gap);
    g += `<text class="lbl" x="0" y="${y + lane / 2 + 4}">${esc(n.length > 11 ? n.slice(0, 10) + '…' : n)}</text>`; });
  D.giliran.forEach(([a, b, s], k) => { const y = top + s * (lane + gap), w = Math.max(2, x(b) - x(a) - 1);
    g += `<rect data-k="${k}" x="${x(a)}" y="${y}" width="${w}" height="${lane}" rx="3" fill="${col(s)}"/>`; });
  (D.jeda || []).forEach(([s, dur]) => { g += `<line x1="${x(s)}" x2="${x(s)}" y1="${top - 4}" y2="${H - 18}" stroke="var(--text-secondary)" stroke-dasharray="3 3"><title>Jeda privasi ${fmt(dur)}</title></line>`; });
  (D.tanda || []).forEach(([s, j]) => { g += `<path d="M${x(s) - 5},4 h10 l-5,8 z" fill="var(--text-primary)"><title>${j === 'tugas' ? 'Tugas' : 'Penting'} ${fmt(s)}</title></path>`; });
  g += `<line id="ph" x1="${L}" x2="${L}" y1="${top - 6}" y2="${H - 18}" stroke="var(--text-primary)" stroke-width="1.5" opacity=".7"/>`;
  g += `<rect id="hit" x="${L}" y="0" width="${W - L - R}" height="${H - 16}" fill="transparent" style="cursor:pointer"/>`;
  svg.innerHTML = g;
  const wrap = $('tl-wrap'), tipEl = $('tl-tip'), hit = svg.querySelector('#hit');
  const at = ev => { const r = svg.getBoundingClientRect(); return (ev.clientX - r.left - L) / (r.width - L - R) * D.durasi; };
  hit.addEventListener('mousemove', ev => { const s = at(ev); const t = D.giliran.find(([a, b]) => s >= a && s <= b);
    tip(wrap, tipEl, `<b>${fmt(s)}</b>` + (t ? `<br><span class="dot" style="display:inline-block;background:${col(t[2])}"></span> ${esc(names[t[2]])} · ${fmt(t[1] - t[0])}` : '<br>hening'), ev); });
  hit.addEventListener('mouseleave', () => hide(tipEl));
  hit.addEventListener('click', ev => seek(at(ev) + 1));
  $('tl-legend').innerHTML = names.map((n, i) => `<span><span class="dot" style="background:${col(i)}"></span>${esc(n)}</span>`).join('')
    + '<span>▼ tanda tombol</span>' + ((D.jeda || []).length ? '<span>┊ jeda privasi</span>' : '');
}

// bagian bicara: batang horizontal, nama di kiri, nilai di kanan
function drawBars() {
  const svg = $('bar'), W = svg.clientWidth || 420, P = D.statistik.pembicara, L = 86, R = 46, h = 18, gap = 10;
  const H = P.length * (h + gap); svg.setAttribute('height', H); svg.setAttribute('viewBox', `0 0 ${W} ${H}`);
  const max = Math.max(...P.map(p => p.bagian), 0.01);
  svg.innerHTML = P.map((p, i) => { const y = i * (h + gap), w = Math.max(3, (W - L - R) * p.bagian / max);
    return `<text class="lbl" x="0" y="${y + h / 2 + 4}">${esc(names[i].slice(0, 11))}</text>
      <path data-i="${i}" d="M${L},${y} h${w - 4} a4,4 0 0 1 4,4 v${h - 8} a4,4 0 0 1 -4,4 h${-(w - 4)} z" fill="${col(i)}"/>
      <text x="${L + w + 6}" y="${y + h / 2 + 4}">${Math.round(p.bagian * 100)}%</text>`; }).join('');
  const wrap = $('bar-wrap'), tipEl = $('bar-tip');
  svg.querySelectorAll('path').forEach(el => { const p = P[el.dataset.i];
    el.addEventListener('mousemove', ev => tip(wrap, tipEl, `<b>${esc(names[el.dataset.i])}</b><br>${fmt(p.bicara)} bicara · ${p.giliran} giliran<br>terpanjang ${fmt(p.terpanjang)}`, ev));
    el.addEventListener('mouseleave', () => hide(tipEl)); });
  $('seimbang').innerHTML = D.statistik.keseimbangan == null ? '–' : `${D.statistik.keseimbangan}<small>/100</small>`;
  $('ganti').textContent = D.statistik.pergantian;
}

// posisi duduk: setengah lingkaran, perangkat di tengah bawah
function drawSeats() {
  const svg = $('seat'), cx = 160, cy = 170, r = 120;
  let g = `<path d="M${cx - r},${cy} A${r},${r} 0 0 1 ${cx + r},${cy}" fill="none" stroke="var(--grid)" stroke-width="1.5"/>`;
  g += `<rect x="${cx - 26}" y="${cy - 7}" width="52" height="14" rx="5" fill="var(--text-secondary)"/><text x="${cx}" y="${cy + 22}" text-anchor="middle">SIMAK</text>`;
  g += `<text x="${cx - r - 4}" y="${cy + 4}" text-anchor="end">kiri</text><text x="${cx + r + 4}" y="${cy + 4}">kanan</text>`;
  const placed = [];   // orang searah (beda < 12°) digeser ke lingkaran dalam supaya tidak bertumpuk
  D.pembicara.forEach((p, i) => { const ring = placed.filter(s => Math.abs(s - (p.sudut || 0)) < 12).length; placed.push(p.sudut || 0);
    const rr = r - ring * 42, a = (p.sudut || 0) * Math.PI / 180, px = cx + rr * Math.sin(a), py = cy - rr * Math.cos(a);
    g += `<line x1="${cx}" y1="${cy}" x2="${px}" y2="${py}" stroke="var(--grid)"/>
      <circle data-i="${i}" cx="${px}" cy="${py}" r="11" fill="${col(i)}" stroke="var(--surface-1)" stroke-width="2"/>
      <text class="lbl" x="${px}" y="${py - 16}" text-anchor="middle">${esc(p.nama.slice(0, 10))}</text>`; });
  svg.innerHTML = g;
  const wrap = $('seat-wrap'), tipEl = $('seat-tip');
  svg.querySelectorAll('circle').forEach(el => { const p = D.pembicara[el.dataset.i];
    el.addEventListener('mousemove', ev => tip(wrap, tipEl, `<b>${esc(p.nama)}</b><br>arah ${p.sudut > 0 ? '+' : ''}${p.sudut}°` + (p.f0 ? `<br>nada ±${Math.round(p.f0)} Hz` : ''), ev));
    el.addEventListener('mouseleave', () => hide(tipEl)); });
}

// tabel dinamika (juga tampilan tabel dari kedua grafik)
const P = D.statistik.pembicara;
$('tabel').innerHTML = `<tr><th>Pembicara</th><th>Bicara</th><th>Bagian</th><th>Giliran</th><th>Rata-rata</th><th>Terpanjang</th><th>Memotong</th><th>Kata/menit</th><th>Pengisi</th></tr>`
  + P.map((p, i) => `<tr><td><span class="dot" style="display:inline-block;background:${col(i)};margin-right:6px"></span>${esc(names[i])}</td>
  <td>${fmt(p.bicara)}</td><td>${Math.round(p.bagian * 100)}%</td><td>${p.giliran}</td><td>${p.rata_giliran}s</td><td>${fmt(p.terpanjang)}</td>
  <td>${p.memotong}</td><td>${p.kpm ?? '–'}</td><td>${p.pengisi || '–'}</td></tr>`).join('');
$('saran').innerHTML = (D.saran || []).map(s => `<li>${esc(s)}</li>`).join('');

// transkrip
const hlTimes = new Set([...N.tugas, ...N.keputusan].map(x => Math.round(x.detik)));
function drawTranscript(q) {
  if (!D.ucapan.length) { $('transkrip').innerHTML = `<p class="empty">Belum ada transkrip. Pasang <code>faster-whisper</code> lalu jalankan <code>python -m simak proses</code> lagi.</p>`; return; }
  const lit = s => s.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  const re = q ? new RegExp(lit(q), 'i') : null;   // tanpa 'g': test() tidak boleh membawa lastIndex
  const rows = D.ucapan.filter(u => !re || re.test(u.teks) || re.test(names[u.pembicara]));
  if (!q) (D.jeda || []).forEach(([s, dur]) => rows.push({jeda: true, mulai: s, dur}));
  rows.sort((a, b) => a.mulai - b.mulai);
  $('transkrip').innerHTML = rows.map(u => {
    if (u.jeda) return `<div class="line"><span></span><p class="tag">jeda privasi ${fmt(u.dur)}, tidak direkam</p></div>`;
    let t = esc(u.teks); if (re) t = t.replace(new RegExp(lit(esc(q)), 'gi'), m => `<mark>${m}</mark>`);
    return `<div class="line${hlTimes.has(Math.round(u.mulai)) ? ' hl' : ''}" data-a="${u.mulai}" data-b="${u.selesai}">${tbtn(u.mulai)}
      <div><span class="who"><span class="dot" style="background:${col(u.pembicara)}"></span>${esc(names[u.pembicara])}</span><p>${t}</p></div></div>`; }).join('');
}
$('cari').addEventListener('input', e => drawTranscript(e.target.value.trim()));
audio.addEventListener('timeupdate', () => { const s = audio.currentTime, ph = $('ph');
  if (ph) { const svg = $('tl'), W = svg.clientWidth, x = 86 + (W - 98) * s / Math.max(D.durasi, 1); ph.setAttribute('x1', x); ph.setAttribute('x2', x); }
  document.querySelectorAll('.line').forEach(l => l.classList.toggle('now', s >= +l.dataset.a && s <= +l.dataset.b)); });

$('foot').textContent = `SIMAK · ${D.id} · ringkasan: ${N.oleh || '-'} · semua proses di laptopmu`;
function drawAll() { drawTimeline(); drawBars(); drawSeats(); }
drawAll(); drawTranscript('');
addEventListener('resize', drawAll);
</script>
</body>
</html>
"""
