// SPDX-License-Identifier: Apache-2.0
// memory_save on the desktop. The expected texts come from the board engine (esp32/programs/kaydet.c), which must give the same bytes.
'use strict';
const assert = require('node:assert/strict'), fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const { spawnSync } = require('node:child_process');
const { applySave } = require('../save'), { parseCard } = require('../card');
const make = (old, lines) => applySave(old, lines, 'brake-test').text;

const first = make(null, 's Brake test done\nc dry road\nr 38 m, target met\nv speed=27.5 limit=40\nl = brake-plan\nl - car\nt worked\nb\n# Brake test\nFirst try.\n');
assert.equal(first, '---\nbasari: 5\ndugerior_basari_source: feedback\ndugerior_basari_last: worked\n---\n```lua dugerior\nreturn {\n  summary = "Brake test done",\n  condition = "dry road",\n  result = "38 m, target met",\n  speed = 27.5,\n  limit = 40,\n}\n```\n\n# Brake test\nFirst try.\n\nBrain-Eq: = [[brake-plan]]\n[[car]]\n');
assert.deepEqual(parseCard(first), { summary: 'Brake test done', condition: 'dry road', result: '38 m, target met', speed: 27.5, limit: 40 });
const second = make(first, 'r 52 m on wet road\nv speed=28 distance=52\nl ! brake-plan\nt failed slow');
assert.equal(second, first.replace('basari: 5', 'basari: 3').replace('last: worked\n', 'last: failed\nhiz: -5\ndugerior_hiz_source: feedback\ndugerior_hiz_last: slow\n').replace('38 m, target met', '52 m on wet road')
  .replace('27.5', '28').replace('limit = 40,', 'limit = 40,\n  distance = 52,').replace('Brain-Eq: = [[brake-plan]]\n[[car]]\n', '[[car]]\n\nBrain-Eq: ≠ [[brake-plan]]\n'));
assert.equal(make(first, 'l = brake-plan\nl - car'), first);
const manual = '---\nbasari: 4\nproject: x\n---\nText\n', kept = applySave(manual, 't worked', 'n');
assert.equal(kept.text, manual); assert.match(kept.messages[0], /score kept/);
for (const bad of ['', 'r no summary', 's a "b"', 's ' + 'x'.repeat(161), 's a\nv x=1e5', 's a\nv end=1', 's a\nv x=1 x=2', 't good', 's a\nl > b', 's a\nl = brake-test', 'z a', 's a\nf n.x < 1',
  's ghp_' + 'a1'.repeat(14), 's a\nb\npassword: hunter22x', 's a\nb\n' + '0123456789abcdef'.repeat(3), 's a\nb\nx\0y']) assert.throws(() => make(null, bad), undefined, bad);
assert.throws(() => make('a\r\nb', 's a')); assert.throws(() => make('---\nopen', 's a')); assert.throws(() => make('```lua dugerior\nreturn { }\n```\n', 's a'));
assert.equal(parseCard('```lua dugerior\nreturn {\n  summary = "a",\n  yol = -3.25,\n  check = function(n) return n.yol < 4 end,\n}\n```\n').check, 'n.yol < 4');

// Through the program: one undo number, short reply, nothing written on refusal.
const home = fs.mkdtempSync(path.join(os.tmpdir(), 'dugerior-save-')), dir = path.join(home, 'notes'); fs.mkdirSync(dir);
const cli = (args, input = '', status = 0) => {
  const r = spawnSync(process.execPath, [path.join(__dirname, '../cli.js'), ...args], { env: { HOME: home, MEMORY_DIR: dir, PATH: '/usr/bin:/bin' }, input, encoding: 'utf8' });
  assert.equal(r.status, status, r.stderr + r.stdout); return r.stdout + r.stderr;
};
try {
  fs.writeFileSync(path.join(dir, 'brake-plan.md'), '# Plan\nTarget 40 m.\n');
  assert.match(cli(['save', 'brake-test'], 's Brake test done\nl = brake-plan\nl - later\nt worked'), /no note named 'later'/);
  const file = path.join(dir, 'brake-test.md'), before = fs.readFileSync(file, 'utf8');
  assert.match(cli(['save', 'brake-test'], 'r 38 m'), /undo number/);
  assert.equal(JSON.parse(cli(['info', 'brake-test'])).success, 5);
  cli(['undo']); assert.equal(fs.readFileSync(file, 'utf8'), before);
  assert.match(cli(['save', 'other'], 'r no summary', 1), /needs a summary/); assert.ok(!fs.existsSync(path.join(dir, 'other.md')));
  const rpc = cli(['mcp'], JSON.stringify({ id: 1, method: 'tools/call', params: { name: 'memory_save', arguments: { note: 'brake-test', lines: 'v speed=3' } } }) + '\n');
  assert.equal(JSON.parse(rpc).result.isError, false); assert.match(fs.readFileSync(file, 'utf8'), / {2}speed = 3,/);
} finally { fs.rmSync(home, { recursive: true, force: true }); }
console.log('OK: memory_save builds, merges, scores and refuses like the board');
