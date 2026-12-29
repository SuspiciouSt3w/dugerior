// SPDX-License-Identifier: Apache-2.0
// Clean end-to-end demo test in a disposable temporary folder (zero private data, no network).
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');

const root = path.resolve(__dirname, '..');
const cliPath = path.join(root, 'cli.js');
const examplesDir = path.join(root, 'examples');
const home = fs.mkdtempSync(path.join(os.tmpdir(), 'dugerior-e2e-'));
const dir = path.join(home, 'notes');
fs.mkdirSync(dir);

const defaultPython = process.env.DUGERIOR_PYTHON || path.join(os.homedir(), '.dugerior', 'playground', 'bin', 'python');
const hasPython = fs.existsSync(defaultPython);

function run(args, input = '') {
  const env = {
    HOME: home,
    MEMORY_DIR: dir,
    PATH: process.env.PATH || '/usr/bin:/bin',
    ...(hasPython ? { DUGERIOR_PYTHON: defaultPython } : {}),
  };
  const result = spawnSync(process.execPath, [cliPath, ...args], {
    env,
    input,
    encoding: 'utf8',
    timeout: 30000,
  });
  assert.equal(result.status, 0, result.stderr || result.stdout);
  return result.stdout;
}

function mcp(calls) {
  const payload = calls
    .map(([name, args], id) => JSON.stringify({ id, method: 'tools/call', params: { name, arguments: args }, jsonrpc: '2.0' }))
    .join('\n') + '\n';
  return run(['mcp'], payload)
    .trim()
    .split('\n')
    .map(line => {
      const msg = JSON.parse(line);
      assert.ok(msg.result && !msg.result.isError, JSON.stringify(msg));
      return msg.result.content[0].text;
    });
}

try {
  // 1. Copy public example notes into isolated temp memory folder
  for (const file of fs.readdirSync(examplesDir)) {
    if (file.endsWith('.md')) fs.copyFileSync(path.join(examplesDir, file), path.join(dir, file));
  }

  // 2 & 3. Playground braking/projectile + linked memory_record
  if (hasPython) {
    const braking = JSON.parse(run(['play', 'return braking(4, 2, 1024)']));
    assert.equal(braking.experiment, 'braking');
    assert.equal(braking.speed_m_s, 4);
    assert.equal(braking.limit_m, 2);
    assert.equal(braking.samples_per_group, 512);
    assert.equal(braking.low_friction_pass, 208);
    assert.equal(braking.high_friction_pass, 512);

    const projectile = JSON.parse(run(['play', 'return projectile(20, 45, 1024)']));
    assert.equal(projectile.experiment, 'projectile');
    assert.equal(projectile.speed_m_s, 20);
    assert.equal(projectile.angle_deg, 45);
    assert.equal(projectile.samples, 1024);
    assert.ok(projectile.min_range_m > 0 && projectile.min_range_m < projectile.max_range_m);
    assert.ok(projectile.max_height_m > 0);

    const [recText] = mcp([
      ['memory_record', { lua: 'return braking(4, 2, 1024)', link: 'fast-menu', relation: '≠' }],
    ]);
    const rec = JSON.parse(recText);
    assert.ok(rec.note.startsWith('run-'));
    assert.equal(rec.experiment, 'braking');
    assert.equal(rec.link, 'fast-menu');
    assert.equal(rec.relation, '≠');

    const [recInfoText] = mcp([['memory_info', { note: rec.note }]]);
    assert.ok(!recInfoText.includes('First half is low friction'));
    const recInfo = JSON.parse(recInfoText);
    assert.ok(recInfo.card.condition && recInfo.card.condition.includes('v=4 m/s'));
    assert.ok(recInfo.card.result && recInfo.card.result.includes('low 208/512'));
    assert.equal(recInfo.success, 4);
    assert.equal(recInfo.speed, null);
    assert.equal(recInfo.card.speed_m_s, 4);
    assert.equal(recInfo.card.limit_m, 2);
    assert.equal(recInfo.card.samples_per_group, 512);
    assert.equal(recInfo.card.low_friction_pass, 208);
    assert.equal(recInfo.card.high_friction_pass, 512);
    assert.equal(recInfo.card.rerun, 'return braking(4, 2, 1024)');
    assert.ok(recInfo.links.some(([d, mark, target]) => d === 'out' && mark === '≠' && target === 'fast-menu'));
  } else {
    console.log('SKIP: local Playground Python not found at', defaultPython);
  }

  // 4. Token-saving memory_card + memory_brief (no body text leaked)
  const [cardText, briefText, fastInfoText, discoverText] = mcp([
    ['memory_card', { note: 'fast-menu', summary: 'Ten-item fast menu caused complaints', result: 'Contradicts patience-pays' }],
    ['memory_brief', {}],
    ['memory_info', { note: 'fast-menu' }],
    ['memory_discover', {}],
  ]);

  const cardRes = JSON.parse(cardText);
  assert.equal(cardRes.note, 'fast-menu');
  assert.ok(cardRes.card_bytes > 0 && cardRes.card_bytes < cardRes.note_bytes);
  assert.deepEqual(cardRes.card, {
    summary: 'Ten-item fast menu caused complaints',
    result: 'Contradicts patience-pays',
  });

  assert.ok(!briefText.includes('Sold out once, complaints twice'));
  const brief = JSON.parse(briefText);
  const fastEntry = brief.notes.find(n => n.note === 'fast-menu');
  assert.ok(fastEntry);
  assert.deepEqual(fastEntry.card, cardRes.card);

  const fastInfo = JSON.parse(fastInfoText);
  assert.equal(fastInfo.success, -4);
  assert.equal(fastInfo.speed, 7);

  // 5. memory_discover reports contradictions/conclusions
  assert.ok(discoverText.includes('contradiction'), discoverText);

  console.log('OK: demo-e2e (playground, linked record, card/brief token reduction, discover)');
} finally {
  fs.rmSync(home, { recursive: true, force: true });
}
