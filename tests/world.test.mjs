// Tes mesin dunia KIN. Jalankan: node --test tests/
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import * as K from '../web/world.js';

const vectors = JSON.parse(readFileSync(new URL('./vectors.json', import.meta.url)));

test('kalender: hari ke tanggal dan sebaliknya', () => {
  assert.deepEqual(K.dateOf(0), [2026, 1, 1]);
  assert.deepEqual(K.dateOf(335), [2026, 12, 2]);
  assert.deepEqual(K.dateOf(365 + 59), [2027, 3, 1]);
  assert.deepEqual(K.dateOf(365 + 365 + 31 + 28), [2028, 2, 29]); // 2028 kabisat
  for (let D = -400; D < 4000; D += 37) {
    const [y, m, d] = K.dateOf(D);
    assert.equal(K.minutesFrom(y, m, d), D * 1440);
  }
});

test('hash sama dengan nilai acuan firmware', () => {
  for (const [args, want] of vectors.mix) assert.equal(K.mix(...args), want);
});

test('skrip determinisme menghasilkan digest acuan', () => {
  const W = K.runScript(K.newWorld(K.TEST_SEED, K.TEST_BIRTH), K.TEST_SCRIPT, K.TEST_BIRTH);
  assert.equal(K.digest(W), vectors.scriptDigest, 'Aturan dunia berubah. Kalau disengaja, perbarui tests/vectors.json dan firmware/src/world.cpp (SELFTEST_DIGEST).');
});

test('ritual pertama menyimpan cangkir enamel', () => {
  const W = K.newWorld(7, K.TEST_BIRTH);
  const r = K.ritual(W, K.TEST_BIRTH + 5, 0);
  assert.equal(r.kept, 0);
  assert.equal(W.museum[0].n, 1);
  assert.equal(W.diary[0].kind, K.K.MUSEUM);
});

test('tidak mau tidur di siang hari', () => {
  const W = K.newWorld(7, K.minutesFrom(2026, 12, 2, 10, 0));
  assert.equal(K.ritual(W, W.t, 3).code, 1);
  assert.equal(K.ritual(W, K.minutesFrom(2026, 12, 2, 22, 30), 3).code, 0);
});

test('buku harian maksimal 12, sisanya terlupa', () => {
  const W = K.newWorld(99, K.TEST_BIRTH);
  for (let i = 0; i < 40; i++) K.ritual(W, K.TEST_BIRTH + i * 1440, 0);
  assert.ok(W.diary.length <= 12);
  assert.ok(W.forgot > 0);
  assert.ok(K.owned(W).length >= 1, 'museum tidak pernah hilang');
});

test('pergi lama menghasilkan Kepulangan', () => {
  const W = K.newWorld(5, K.TEST_BIRTH);
  K.ritual(W, K.TEST_BIRTH + 1, 0);
  K.poke(W, K.TEST_BIRTH + 7 * 1440);
  assert.equal(W.diary[0].kind, K.K.PULANG);
  assert.equal(W.diary[0].a, 6);
  assert.match(K.entryText(W, W.diary[0]), /Kamu pergi 6 hari/);
});

test('kapsul waktu terbuka setelah 30 hari', () => {
  const W = K.newWorld(5, K.TEST_BIRTH);
  K.capsule(W, K.TEST_BIRTH + 10, 2);
  K.poke(W, K.TEST_BIRTH + 29 * 1440);
  assert.equal(W.cap.on, 1);
  K.poke(W, K.TEST_BIRTH + 30 * 1440 + 20);
  assert.ok(W.diary.some(e => e.kind === K.K.KAPSUL));
  assert.equal(W.cap.on, 0);
});

test('Soul Link hanya sekali sehari dan memberi titipan', () => {
  const W = K.newWorld(5, K.TEST_BIRTH);
  K.ritual(W, K.TEST_BIRTH + 1, 0);
  const g = K.giftFor(K.FRIEND_SIM_SEED, K.dayOf(K.TEST_BIRTH));
  assert.ok(g >= 19 && g <= 21);
  assert.equal(K.link(W, K.TEST_BIRTH + 10, 0, g).code, 0);
  assert.equal(K.link(W, K.TEST_BIRTH + 20, 0, g).code, 1);
  assert.equal(W.museum[g].src, 4);
});

test('jalan bersama: maksimal dua temuan sehari', () => {
  const W = K.newWorld(5, K.TEST_BIRTH);
  const f = K.move(W, K.TEST_BIRTH + 60, 200);
  assert.equal(f.length, 2);
  assert.equal(K.move(W, K.TEST_BIRTH + 120, 200).length, 0);
});

test('semua teks ASCII agar bisa tampil di layar', () => {
  const W = K.runScript(K.newWorld(K.TEST_SEED, K.TEST_BIRTH), K.TEST_SCRIPT, K.TEST_BIRTH);
  const all = K.journal(W) + K.OBJ.flat().join('') + K.QUESTIONS.join('') + K.RIT_SAY.join('');
  assert.ok(/^[\x0a\x20-\x7e]*$/.test(all), 'Ada karakter non-ASCII');
});
