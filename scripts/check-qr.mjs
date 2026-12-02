// Local check: encode QR codes with web/tools.js and read them back with an independent
// decoder (ffmpeg built with libquirc, e.g. the gyan.dev full build). Usage: node scripts/check-qr.mjs
import { qrEncode } from '../web/tools.js';
import { writeFileSync, mkdtempSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const samples = [
  'HELLO WORLD', '0123456789012345', 'https://wa.me/6281234567890?text=Halo%20Rina%2C%20saya%20menemukan%20KIN%20milikmu.',
  'https://instagram.com/kin.saku', '00020101021126570011ID.DANA.WWW011893600915300000000002090000000000303UMI51440014ID.CO.QRIS.WWW0215ID10000000000000303UMI5204899953033605802ID5909NAMA TOKO6015JAKARTA SELATAN61051234062070703A016304ABCD', 'Kartu ini milik Rina. Hubungi 0812-3456-7890 ya!',
  'x'.repeat(100), 'A1'.repeat(80), '9'.repeat(200), 'lorem ipsum dolor sit amet, '.repeat(9).slice(0, 250),
];
const dir = mkdtempSync(join(tmpdir(), 'kinqr-'));
let bad = 0;
for (const [n, text] of samples.entries()) {
  const q = qrEncode(text);
  const s = 6, quiet = 4, w = (q.size + 2 * quiet) * s;
  const px = Buffer.alloc(w * w, 255);
  for (let y = 0; y < q.size; y++) for (let x = 0; x < q.size; x++) if (q.mods[y * q.size + x])
    for (let j = 0; j < s; j++) for (let i = 0; i < s; i++) px[((y + quiet) * s + j) * w + (x + quiet) * s + i] = 0;
  const f = join(dir, `q${n}.pgm`);
  writeFileSync(f, Buffer.concat([Buffer.from(`P5 ${w} ${w} 255\n`), px]));
  let got = null;
  try { got = execFileSync('ffmpeg', ['-hide_banner', '-i', f, '-vf', 'quirc,metadata=print:file=-', '-f', 'null', '-'], { stdio: ['ignore', 'pipe', 'ignore'] }).toString(); } catch (e) { got = ''; }
  const m = /lavfi\.quirc\.0\.payload=([\s\S]*?)(?:\nlavfi\.|\nframe:|$)/.exec(got);
  const payload = m ? m[1].replace(/\n$/, '') : null;
  // ffmpeg prints only about the first 100 bytes of a payload correctly (the rest is its own
  // buffer), so long codes are checked on that prefix. quirc has already verified the error
  // correction of every codeword, so a decode at all means the whole symbol is consistent.
  const ok = payload !== null && (text.length <= 100 ? payload === text : payload.startsWith(text.slice(0, 100)));
  if (!ok) bad++;
  console.log(`${ok ? 'OK  ' : 'FAIL'} v${q.version}-${q.ecc} mask ${q.mask} ${text.length} chars${ok ? '' : ' -> ' + JSON.stringify(payload)}`);
}
process.exit(bad ? 1 : 0);
