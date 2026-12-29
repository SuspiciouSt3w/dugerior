// SPDX-License-Identifier: Apache-2.0
// Exercise the shipped C engine in a new, disposable memory folder.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const home = fs.mkdtempSync(path.join(os.tmpdir(), 'dugerior-info-'));
const dir = path.join(home, 'notes');
fs.mkdirSync(dir);
const hidden = 'NEVER_RETURN_THIS_PASSAGE';
function note(name, text) {
  fs.writeFileSync(path.join(dir, name + '.md'), text + '\n' + hidden);
}
function run(args, input = '', success = true) {
  const result = spawnSync(process.execPath, [path.resolve(__dirname, '../cli.js'), ...args], {
    env: { HOME: home, MEMORY_DIR: dir, PATH: '/usr/bin:/bin' }, input, encoding: 'utf8', timeout: 10000
  });
  assert.equal(result.status, success ? 0 : 1, result.stderr);
  assert.ok(!result.stdout.includes(hidden));
  return result.stdout;
}
const cli = (...args) => JSON.parse(run(args));
try {
  assert.equal(cli('review').notes, 0);
  note('isolated', '---\nbasari: 0\nhiz: -5\n---\n# Alone');
  note('plain', '# Reference\n[[incoming]]\n[[target]]');
  note('incoming', '---\nbasari: 15\nhiz: 0\n---\n# Incoming');
  note('target', '---\nbasari: -2\n---\n# Target\nBrain-Eq: ≈ [[claim]]');
  note('claim', '# Claim\nBrain-Eq: ≠ [[incoming2]]');
  note('incoming2', '# Incoming two');
  note('panel', '---\ntype: dashboard\n---\n[[isolated]]');
  assert.deepEqual(cli('review'), { notes: 6, unlinked: 1, plain: 2, claims: 3, unscored: 3, partial: 2, scored: 1 });
  assert.deepEqual(cli('review', 'unlinked').notes, ['isolated']);
  assert.deepEqual(cli('review', 'partial').notes, ['incoming','target']);
  assert.equal(cli('info', 'isolated.md').success, 0);
  const incoming = cli('info', 'incoming');
  assert.deepEqual(incoming.links, [['in','-','plain']]);
  assert.equal(incoming.success, null);
  assert.equal(incoming.speed, 0);
  assert.equal(cli('info', 'target').relation, 'claims');
  assert.equal(cli('info', 'incoming2').relation, 'claims');
  for (const args of [['info'],['info','panel'],['info','isola'],['review','bad'],['info','target','-1']]) run(args, '', false);
  const card = ['```lua dugerior','return {','  summary = "Brake test",','  result = "Stopped",','}','```'].join('\n');
  fs.mkdirSync(path.join(dir, 'trials'));
  note('trials/brake', '---\nhiz: 0\n---\n'+card+'\n[[plain]]');
  assert.deepEqual(cli('info','brake').card, {summary:'Brake test',result:'Stopped'});
  const projCard = [
    '```lua dugerior',
    'return {',
    '  summary = "Simulated projectile v1, drag=0..0.08",',
    '  speed_m_s = 20.0000,',
    '  angle_deg = 45.0000,',
    '  samples = 1024,',
    '  min_range_m = 33.9722,',
    '  max_range_m = 40.7747,',
    '  max_height_m = 10.1937,',
    '  rerun = "return projectile(20, 45, 1024)",',
    '}',
    '```',
  ].join('\n');
  note('trials/proj', projCard + '\n[[plain]]');
  assert.deepEqual(cli('info', 'proj').card, {
    summary: 'Simulated projectile v1, drag=0..0.08',
    speed_m_s: 20,
    angle_deg: 45,
    samples: 1024,
    min_range_m: 33.9722,
    max_range_m: 40.7747,
    max_height_m: 10.1937,
    rerun: 'return projectile(20, 45, 1024)',
  });
  const {parseCard} = require('../card');
  for (const bad of [card.replace('"Stopped"', 'os.execute("echo")'), card.replace('result','summary'),
                     card.replace('Stopped','x'.repeat(161)), 'paragraph\n'+card, card.replace('test",','test"')]) {
    assert.equal(parseCard(bad), undefined);
  }
  note('hub', Array.from({length: 23}, (_, i) => { note('edge'+i,'# Edge'); return '[[edge'+i+']]'; }).join('\n'));
  const first = cli('info', 'hub'), last = cli('info','hub',String(first.next));
  assert.equal(first.next, 20);
  assert.equal(last.next, null);
  assert.equal(new Set([...first.links, ...last.links].map(l => l[2])).size, 23);
  assert.equal(cli('review','plain').next, 20);
  const requests = [
    ['tools/list', {}],
    ['tools/call', { name: 'memory_info', arguments: { note: 'incoming' } }],
    ['tools/call', { name: 'memory_review', arguments: { group: 'unlinked' } }],
    ['tools/call', { name: 'memory_brief', arguments: { group: 'unlinked' } }],
    ['tools/call', { name: 'memory_card', arguments: { note: 'isolated', summary: 'Isolated note card', next: 'Link it' } }],
    ['tools/call', { name: 'memory_brief', arguments: { group: 'unlinked' } }],
  ];
  const messages = requests.map(([method, params], id) => JSON.stringify({ id, method, params, jsonrpc: '2.0' })).join('\n') + '\n';
  const [catalog, info, review, briefBefore, cardRes, briefAfter] = run(['mcp'], messages).trim().split('\n').map(line => JSON.parse(line).result);
  for (const name of ['memory_info', 'memory_review', 'memory_brief']) assert.ok(catalog.tools.find(t => t.name === name).annotations.readOnlyHint);
  assert.strictEqual(catalog.tools.find(t => t.name === 'memory_card').annotations.readOnlyHint, false);
  assert.deepEqual(JSON.parse(info.content[0].text), incoming);
  assert.deepEqual(JSON.parse(review.content[0].text).notes, ['isolated']);
  const beforeParsed = JSON.parse(briefBefore.content[0].text);
  assert.equal(beforeParsed.total, 1);
  assert.equal(beforeParsed.next, null);
  assert.deepEqual(beforeParsed.notes[0], { note: 'isolated', relation: 'unlinked', rating: 'scored', chunks: 1, card: null });
  const cardUpdated = JSON.parse(cardRes.content[0].text);
  assert.equal(cardUpdated.note, 'isolated');
  assert.deepEqual(cardUpdated.card, { summary: 'Isolated note card', next: 'Link it' });
  assert.ok(cardUpdated.card_bytes > 0 && cardUpdated.note_bytes > cardUpdated.card_bytes);
  const afterParsed = JSON.parse(briefAfter.content[0].text);
  assert.deepEqual(afterParsed.notes[0].card, { summary: 'Isolated note card', next: 'Link it' });

  // CLI brief & card
  const cliBrief = cli('brief', 'unlinked');
  assert.equal(cliBrief.total, 1);
  assert.deepEqual(cliBrief.notes[0].card, { summary: 'Isolated note card', next: 'Link it' });
  const cliCard = cli('card', 'isolated', 'Updated via CLI');
  assert.deepEqual(cliCard.card, { summary: 'Updated via CLI' });
  assert.deepEqual(cli('brief', 'unlinked').notes[0].card, { summary: 'Updated via CLI' });
  assert.equal(cli('info', 'isolated').success, 0);
  note('reaction', '# Test');
  cli('feedback','reaction','worked');
  assert.equal(cli('info','reaction').success,5);
  assert.equal(cli('info','reaction').speed,null);
  cli('feedback','reaction','failed');
  cli('feedback','reaction','slow');
  assert.equal(cli('info','reaction').success,3);
  assert.equal(cli('info','reaction').speed,-5);
  assert.ok(fs.readFileSync(path.join(dir,'reaction.md'),'utf8').endsWith('# Test\n'+hidden));
  run(['feedback','isolated','failed'],'',false);
  const { scoreFeedback } = require('../card');
  assert.throws(()=>scoreFeedback('---\nbasari: 2\ndugerior_basari_source: experiment\n---\nTest','worked'));
  assert.throws(()=>scoreFeedback('---\nhiz: 0\n---\nTest','slow'));
  console.log('OK: note cards, score states, visible links, pagination, brief/card, CLI and MCP');
} finally {
  fs.rmSync(home, { recursive:true, force:true });
}
