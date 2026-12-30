// SPDX-License-Identifier: Apache-2.0
// Build a registry-ready archive in isolation. Never contact npm or publish.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const { execFileSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const root = path.resolve(__dirname, '..');
const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'dugerior-pack-'));
const stage = path.join(temp, 'package');
const meta = require('../package.json');
const env = {
  HOME: temp, TMPDIR: temp, PATH: path.join(temp, 'bin') + ':/usr/bin:/bin',
  npm_config_offline: 'true', npm_config_cache: path.join(temp, 'cache'),
  npm_config_ignore_scripts: 'true', npm_config_audit: 'false', npm_config_fund: 'false'
};
function run(command, args, cwd = temp) {
  return execFileSync(command, args, { cwd, env, encoding: 'utf8', timeout: 60000 });
}
try {
  fs.mkdirSync(stage);
  fs.mkdirSync(path.join(temp, 'bin'));
  for (const name of ['node', 'npm', 'npx']) {
    const exe = name === 'node' ? process.execPath : execFileSync('which', [name], { encoding: 'utf8' }).trim();
    fs.symlinkSync(fs.realpathSync(exe), path.join(temp, 'bin', name));
  }
  const examples = ['fast-menu', 'me', 'new-year-plan', 'no-shortcuts', 'old-oven', 'patience-pays', 'sourdough', 'weekend-market'];
  const names = ['LICENSE', 'README.md', ...meta.files.filter(p => !p.includes('*')), ...examples.map(n => 'examples/' + n + '.md')];
  for (const name of names) {
    const from = path.join(root, name === 'README.md' ? 'npm/README.md' : name), to = path.join(stage, name);
    assert.equal(fs.realpathSync(from), from);
    assert.ok(fs.lstatSync(from).isFile());
    fs.mkdirSync(path.dirname(to), { recursive: true });
    fs.copyFileSync(from, to);
  }
  const { private: locked, scripts, ...release } = meta;
  assert.equal(locked, true);
  fs.writeFileSync(path.join(stage, 'package.json'), JSON.stringify(release, null, 2) + '\n');
  const guide = fs.readFileSync(path.join(stage, 'README.md'), 'utf8');
  assert.match(guide, /npx dugerior demo/);
  assert.match(guide, /npx dugerior setup --obsidian/);
  assert.doesNotMatch(guide, /git clone|node cli\.js|not published on npm|\.github\.com/);
  const [pack] = JSON.parse(run('npm', ['pack', '--json', '--pack-destination', temp], stage));
  assert.deepEqual(pack.files.map(f => f.path).sort(), [...names, 'package.json'].sort());
  const archive = path.join(temp, pack.filename);
  const runPackage = (...args) => run('npx', ['--offline', '--yes', '--package', archive, 'dugerior', ...args]);
  const preview = runPackage();
  assert.match(preview, /All really yours[.]/);
  assert.match(preview, /fast-menu ≠ patience-pays/);
  assert.match(preview, /npx dugerior setup/);
  assert.ok(!preview.includes('\x1b'));
  assert.match(runPackage('--help'), /undo/);
  assert.match(runPackage('demo'), /contradiction: fast-menu ≠ patience-pays/);
  const project = path.join(temp, 'consumer');
  fs.mkdirSync(project);
  fs.writeFileSync(path.join(project, 'package.json'), '{"private":true}');
  run('npm', ['install', '--offline', '--no-save', archive], project);
  const direct = (...args) => run('npx', ['dugerior', ...args], project);
  assert.match(direct('demo'), /contradiction: fast-menu ≠ patience-pays/);
  const vault = path.join(temp, 'Test vault');
  fs.mkdirSync(path.join(vault, '.obsidian'), { recursive: true });
  fs.mkdirSync(path.join(temp, '.codex'));
  runPackage('setup', '--yes', '--obsidian', vault);
  const installed = path.join(temp, '.dugerior', 'app', 'cli.js');
  assert.match(run(process.execPath, [installed]), /All really yours[.]/);
  assert.match(run(process.execPath, [installed, 'demo']), /contradiction: fast-menu ≠ patience-pays/);
  assert.equal(JSON.parse(run(process.execPath, [installed, 'review'])).notes, 0);
  assert.ok(fs.readFileSync(path.join(temp, '.codex', 'config.toml'), 'utf8').includes(installed));
  const plugin = path.join(vault, '.obsidian', 'plugins', meta.name);
  for (const file of ['manifest.json', 'styles.css', 'main.js', 'THIRD_PARTY_LICENSES', 'memory_pack.py']) {
    assert.deepEqual(fs.readFileSync(path.join(plugin, file)), fs.readFileSync(path.join(stage, 'obsidian', file)));
  }
  assert.ok(run('node', [installed, 'status']).trim());
  for (const cmd of ['status', 'discover', 'history']) direct(cmd);
  runPackage('remove');
  assert.ok(!fs.existsSync(installed) && fs.existsSync(plugin));
  const hash = createHash('sha256').update(fs.readFileSync(archive)).digest('hex');
  console.log('Offline npx demo, setup, Obsidian, Codex, status and removal passed.', pack.files.length, 'files.');
  if (process.argv.includes('--keep')) {
    const out = path.join(root, 'dist');
    fs.mkdirSync(out, { recursive: true });
    fs.copyFileSync(archive, path.join(out, pack.filename));
    const sums = path.join(out, 'SHA256SUMS');
    const prior = fs.existsSync(sums) ? fs.readFileSync(sums, 'utf8').split('\n').filter(line => line && !line.endsWith('  ' + pack.filename)) : [];
    fs.writeFileSync(sums, [...prior, hash + '  ' + pack.filename, ''].join('\n'));
    console.log('Verified', pack.filename, hash);
  }
} finally {
  fs.rmSync(temp, { recursive: true, force: true });
}
