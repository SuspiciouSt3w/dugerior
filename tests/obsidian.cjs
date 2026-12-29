// SPDX-License-Identifier: Apache-2.0
// Run against a temporary home and vault. No real accounts, device or settings.
const fs = require('node:fs'), path = require('node:path'), os = require('node:os');
const { spawnSync } = require('node:child_process');
const assert = require('node:assert/strict');
const base = path.resolve(__dirname, '..');
if (!process.argv.includes('--isolated')) {
  const home = fs.mkdtempSync(path.join(os.tmpdir(), 'dugerior-test-'));
  try {
    const result = spawnSync(process.execPath, [__filename, '--isolated'], {
      env: { HOME: home, PATH: '/usr/bin:/bin', TMPDIR: home }, cwd: home, stdio: 'inherit'
    });
    process.exitCode = result.status ?? 1;
  } finally { fs.rmSync(home, { recursive: true, force: true }); }
} else {
  verify().catch(err => { console.error(err); process.exitCode = 1; });
}
async function verify() {
  const vault = path.resolve('Test vault'), config = path.join(vault, '.obsidian');
  const notes = path.resolve('Example memory');
  fs.cpSync(path.join(base, 'examples'), notes, { recursive: true });
  const setup = () => spawnSync(process.execPath, [path.join(base, 'cli.js'), 'setup', '--yes',
    '--notes', notes, '--obsidian', vault], { encoding: 'utf8' });
  assert.notEqual(setup().status, 0);
  assert.equal(fs.existsSync('.dugerior'), false);
  fs.mkdirSync(config, { recursive: true });
  const enabled = path.join(config, 'community-plugins.json');
  fs.writeFileSync(enabled, '["other"]');
  const overlap = spawnSync(process.execPath, [path.join(base, 'cli.js'), 'setup', '--yes',
    '--notes', path.resolve('.dugerior/app/my-notes')], { encoding: 'utf8' });
  assert.match(overlap.stderr, /outside the Dugerior installation folder/);
  assert.equal(fs.existsSync('.dugerior'), false);
  const example = path.join(notes, 'fast-menu.md');
  fs.writeFileSync(example, fs.readFileSync(example,'utf8').replace('# Fast menu', [
    '```lua dugerior','return {','  summary = "Oven trial",','}','```','# Fast menu'
  ].join('\n')));
  const first = setup();
  assert.equal(first.status, 0, first.stderr);
  const dir = path.join(config, 'plugins', 'dugerior');
  fs.writeFileSync(path.join(dir, 'data.json'), '{}');
  assert.equal(setup().status, 0);
  assert.equal(fs.readFileSync(enabled, 'utf8'), '["other"]');
  assert.equal(fs.readFileSync(path.join(dir, 'data.json'), 'utf8'), '{}');
  const modulePath = path.join(dir, 'main.js');
  const registered = new Map();
  const stub = { addIcon: (id, svg) => registered.set(id,svg), Plugin: class {}, ItemView: class {}, PluginSettingTab: class {}, Platform: { isDesktopApp: true } };
  const mod = {};
  new Function('require', 'module', fs.readFileSync(modulePath, 'utf8'))(id => id === 'obsidian' ? stub : require(id), mod);
  const plugin = new mod.exports();
  const views = new Map(), icons = [];
  Object.assign(plugin, { app: { loadLocalStorage() {}, workspace: { on() {} } }, manifest: { name: 'Dugerior' },
    loadData: async () => ({}), registerView: (k,v) => views.set(k,v), addRibbonIcon(icon) { icons.push(icon); }, addCommand() {}, addSettingTab() {}, registerEvent() {} });
  await plugin.onload();
  assert.deepEqual(icons, ['dugerior-planaria','box']);
  assert.match(registered.get(icons[0]), /fill-rule="evenodd"/);
  assert.equal(views.get('dugerior-harita')({}).getIcon(), icons[0]);
  assert.equal(views.get('dugerior-play')({}).getIcon(), 'box');
  const source = plugin.kaynak;
  const map = await source.harita(await source.noktalar());
  assert.equal(map.notlar.length, 8);
  assert.deepEqual(map.notlar.find(n => n.ad === 'fast-menu').puan, { basari: -4, hiz: 7 });
  for (const mark of ['=', '≈', '≠']) assert.ok(map.baglar.some(edge => edge[2] === mark));
  assert.ok((await source.bulgular()).celiski.length);
  assert.match(await source.not('fast-menu'), /Ten products/);
  const buttons = [], paragraphs = [];
  let title, opened = false;
  const pane = {
    setText() {}, empty() { buttons.length = 0; }, createDiv() { return pane; }, createSpan() {},
    createEl(tag, { text }) { const el = { text }; if (tag === 'p') paragraphs.push(text); if (tag === 'button') buttons.push(el); return el; }
  };
  stub.Modal = class {
    constructor() { this.contentEl = pane; this.titleEl = { setText(t) { title = t; } }; }
    open() {} close() {}
  };
  const original = source.not;
  source.not = async () => { opened = true; throw Error('Unexpected note read'); };
  let checks = 0;
  const findings = source.bulgular.bind(source);
  source.bulgular = () => { checks++; return findings(); };
  const data = plugin.veri(false);
  await plugin.info('fast-menu');
  assert.equal(title, 'fast-menu');
  assert.ok(paragraphs.includes('Summary: Oven trial'));
  await buttons.find(b => b.text === 'patience-pays').onclick();
  assert.equal(title, 'patience-pays');
  assert.equal(opened, false);
  assert.equal(checks, 0);
  await Promise.all([data.bulgular, data.bulgular]);
  assert.equal(checks, 1);
  const controls = [], rows = [];
  const list = views.get('dugerior-liste')({});
  list.contentEl = {
    empty() {}, querySelectorAll() { return []; },
    createDiv({cls, text}) {
      if (cls === 'dugerior-filters') return { createEl(tag) {
        const el = { setText() {}, createEl() {} };
        if (tag === 'select') controls.push(el);
        return el;
      }};
      const el = { dataset: {}, text };
      if (text && cls.includes('dugerior-satir')) rows.push(el);
      return el;
    }
  };
  await list.yenile();
  assert.equal(rows.length, 8);
  const visible = (relation,rating) => {
    controls[0].value = relation;
    controls[1].value = rating;
    controls[1].onchange();
    return rows.filter(row => !row.hidden).map(row => row.text);
  };
  assert.deepEqual(visible('unlinked','scored'), ['old-oven']);
  assert.deepEqual(visible('plain','unscored'), ['me']);
  assert.deepEqual(visible('claims','partial'), []);
  assert.equal(visible('all','all').length, 8);
  source.not = original;
  await assert.rejects(source.sor('sistem', 'yeniden'));
  await assert.rejects(source.sor('betik'));
  for (const response of ['total 400 KB, free 90 KB, processes 5, uptime 123 s', 'toplam 400 KB, bos 90 KB, surec 5, acik kalma 123']) {
    source.sor = async () => response;
    assert.deepEqual(await source.durum(), { total: 400, free: 90, processes: 5, uptime: 123 });
  }
  fs.writeFileSync(modulePath, 'custom');
  assert.notEqual(setup().status, 0);
  assert.equal(fs.readFileSync(modulePath, 'utf8'), 'custom');
  console.log('OK: temporary setup, engine, relations, findings, read-only commands, board formats, existing plugin protection');
}
