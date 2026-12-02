// Tes alat Saku (web/tools.js). Jalankan: node --test tests/
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import * as TL from '../web/tools.js';
import { minutesFrom } from '../web/world.js';
import vectorsH from '../scripts/gen-tools-vectors.mjs';

const dayOf = (y, m, d) => minutesFrom(y, m, d) / 1440;

test('kalender: hari, pasaran, dan Hijriah', () => {
  assert.equal(TL.dateText(dayOf(2026, 12, 2)), 'Rabu Pon, 2 Des 2026');
  assert.equal(TL.dateText(dayOf(2026, 8, 17)), 'Senin Legi, 17 Agu 2026');
  // 17 Agustus 1945 adalah Jumat Legi
  assert.equal(TL.weekday(dayOf(1945, 8, 17)), 5);
  assert.equal(TL.PASARAN[TL.pasaran(dayOf(1945, 8, 17))], 'Legi');
  assert.equal(TL.hijriText(dayOf(2026, 12, 2)), '21 Jumadil Akhir 1448 H');
  // awal Ramadan 1447 H (tabular) jatuh 18 Feb 2026; koreksi -1 menggesernya sehari
  assert.deepEqual(TL.hijri(dayOf(2026, 2, 18)), [1447, 9, 1]);
  assert.deepEqual(TL.hijri(dayOf(2026, 2, 19), -1), [1447, 9, 1]);
});

test('jadwal sholat Jakarta 2 Desember 2026 masuk akal', () => {
  const t = TL.prayerTimes(dayOf(2026, 12, 2), -6.2088, 106.8456, 7).map(TL.hhmm);
  assert.deepEqual(t, ['03.56', '04.06', '05.26', '11.44', '15.10', '17.58', '19.14']);
  const [i, left] = TL.nextPrayer(TL.prayerTimes(0, -6.2088, 106.8456, 7), 23 * 60);
  assert.equal(TL.PRAYER_NAMES[i], 'Subuh');
  assert.ok(left > 200 && left < 400);
});

test('QR: kapasitas dan penolakan', () => {
  assert.equal(TL.qrEncode('HELLO WORLD').version, 1);
  assert.equal(TL.qrEncode('x'.repeat(270)).version, 10);
  assert.equal(TL.qrEncode('x'.repeat(271)), null);
  assert.equal(TL.qrEncode(''), null);
  assert.equal(TL.qrEncode('café'), null);
  assert.equal(TL.waLink('0812-3456-7890'), 'https://wa.me/6281234567890');
});

test('buku: halaman, beruntun, laju', () => {
  const T = TL.newTools();
  TL.addBook(T, 'Laut Bercerita', 379);
  assert.equal(TL.readPages(T, 10, 0, 20), 0);
  assert.equal(TL.readPages(T, 11, 0, 30), 0);
  assert.equal(TL.streak(T, 11), 2);
  assert.equal(TL.streak(T, 12), 2, 'hari ini belum baca, beruntun dihitung sampai kemarin');
  assert.equal(TL.streak(T, 13), 0);
  assert.equal(TL.pace(T, 11), 25);
  assert.equal(TL.readPages(T, 12, 0, 999), 1);
  assert.equal(T.finished, 1);
  assert.equal(TL.readPages(T, 12, 0, 1), -1, 'buku selesai tidak bisa ditambah');
});

test('mode hilang: kontak, kode, jejak', () => {
  const T = TL.newTools();
  T.lastPress = 100;
  assert.equal(TL.checkLost(T, 100 + 72 * 60), false, 'tanpa kontak tidak pernah hilang');
  T.wa = '0812'; T.name = 'Rina';
  assert.equal(TL.checkLost(T, 100 + 72 * 60), true);
  assert.match(TL.lostQr(T), /^https:\/\/wa\.me\/62812\?text=Halo%20Rina%2C/);
  TL.lostMoved(T, 5000); TL.lostMoved(T, 5005); TL.lostMoved(T, 5100);
  assert.equal(T.trail.length, 2);
  for (const b of 'AAA') assert.equal(TL.lostPress(T, b), '');
  assert.equal(TL.lostPress(T, 'A'), 'wrong');
  for (const b of 'ABC') TL.lostPress(T, b);
  assert.equal(TL.lostPress(T, 'B'), 'open');
  assert.equal(T.lost, false);
});

test('Lingkar: sapa berganti orang, syal bertambah', () => {
  const T = TL.newTools();
  T.people = [{ name: 'Ibu', last: -1, n: 0 }, { name: 'Dimas', last: 5, n: 1 }];
  const a = TL.sapaPick(T, 10, 1);
  assert.equal(a.who, 0, 'yang belum pernah disapa didahulukan');
  T.sapaSkip = 1;
  assert.equal(TL.sapaPick(T, 10, 1).who, 1);
  assert.equal(TL.sapaDone(T, 10, 1), true);
  assert.equal(TL.sapaDone(T, 10, 1), false, 'sekali sehari');
  assert.equal(TL.maknaAnswer(T, 10, 2), true);
  assert.deepEqual(T.rows, [TL.ROW.SAPA, TL.ROW.MAKNA]);
  assert.equal(TL.addFriend(T, { name: 'Laras', handle: '@laras', reading: '' }, 10), true);
  assert.equal(TL.addFriend(T, { name: 'Laras', handle: '@laras', reading: 'Buku' }, 11), false);
  assert.equal(T.friends.length, 1);
});

test('vectors.h untuk firmware masih sesuai tools.js', () => {
  const have = readFileSync(new URL('../firmware/test/test_tools/vectors.h', import.meta.url), 'utf8');
  assert.equal(have, vectorsH, 'Jalankan: node scripts/gen-tools-vectors.mjs');
});
