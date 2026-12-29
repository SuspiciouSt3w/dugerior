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
    '```lua dugerior','return {','  summary = "Oven trial",','  rerun = "return braking(4, 2, 1024)",','}','```','# Fast menu'
  ].join('\n')));
  const first = setup();
  assert.equal(first.status, 0, first.stderr);
  const dir = path.join(config, 'plugins', 'dugerior');
  fs.writeFileSync(path.join(dir, 'data.json'), '{}');
  assert.equal(setup().status, 0);
  assert.equal(fs.readFileSync(enabled, 'utf8'), '["other"]');
  assert.equal(fs.readFileSync(path.join(dir, 'data.json'), 'utf8'), '{}');
  const css = fs.readFileSync(path.join(dir, 'styles.css'), 'utf8');
  assert.match(css, /\.dugerior-alan \.bag\s*\{[^}]*color-mix\(/);
  assert.doesNotMatch(css, /\.dugerior-alan \.bag\s*\{[^}]*stroke-opacity/i);
  for (const [, val] of css.matchAll(/\bfill-opacity\s*:\s*([^;}\s]+)/gi)) {
    assert.equal(Number(val), 1, 'nodes must stay 100% opaque (no fill-opacity < 1)');
  }
  assert.match(css, /\.nokta\.unscored\s*\{[^}]*fill: var\(--zemin\);[^}]*stroke:/);
  assert.match(css, /\.dugerior-alan \.uc\s*\{[^}]*font-family:\s*var\(--font-monospace\)/);
  assert.match(css, /\.dugerior-alan \.uc\s*\{[^}]*font-size:\s*13px/);
  assert.match(css, /\.dugerior-alan \.uc\s*\{[^}]*font-weight:\s*700/);
  {
    const mainSrc = require('fs').readFileSync(require('path').join(__dirname, '..', 'obsidian', 'main.js'), 'utf8');
    assert.ok(mainSrc.includes('uc("← Speed", "start")'));
    assert.ok(mainSrc.includes('uc("Speed →", "end")'));
    assert.ok(mainSrc.includes('uc("↑ Success", "middle")'));
    assert.ok(mainSrc.includes('uc("↓ Success", "middle")'));
    assert.ok(!mainSrc.includes('−Speed') && !mainSrc.includes('+Speed') && !mainSrc.includes('+Success') && !mainSrc.includes('−Success'));
  }
  const modulePath = path.join(dir, 'main.js');
  const registered = new Map();
  const commands = new Map();
  const stub = { Modal: class {}, addIcon: (id, svg) => registered.set(id,svg), Plugin: class {}, ItemView: class {}, PluginSettingTab: class {}, Platform: { isDesktopApp: true }, MarkdownRenderer: { async render() {} } };
  const mod = {};
  new Function('require', 'module', fs.readFileSync(modulePath, 'utf8'))(id => id === 'obsidian' ? stub : require(id), mod);
  const plugin = new mod.exports();
  const views = new Map(), icons = [];
  Object.assign(plugin, { app: { loadLocalStorage() {}, workspace: { on() {} } }, manifest: { name: 'Dugerior' },
    loadData: async () => ({}), registerView: (k,v) => views.set(k,v), addRibbonIcon(icon) { icons.push(icon); }, addCommand(c) { commands.set(c.id, c.name); }, addSettingTab() {}, registerEvent() {} });
  await plugin.onload();
  assert.equal(commands.get("publish-memory"), "Publish Memory");
  assert.equal(commands.get("import-memory"), "Import Memory");
  assert.equal(plugin.ayar.sshHost, '');
  assert.equal(plugin.ayar.sshPython, '');
  assert.deepEqual(icons, ['dugerior-planaria','box']);
  assert.match(registered.get(icons[0]), /fill-rule="evenodd"/);
  assert.equal(views.get('dugerior-harita')({}).getIcon(), icons[0]);
  assert.equal(views.get('dugerior-play')({}).getIcon(), 'box');
  {
    const prevWin = global.window, prevRO = global.ResizeObserver;
    global.window = { devicePixelRatio: 1 };
    global.ResizeObserver = class { constructor(fn) { this.fn = fn; } observe() {} disconnect() {} };
    try {
      const frames = [], lineFrames = [];
      let moves = [], lines = [];
      const ctx = {
        scale() {}, translate() {}, save() {}, restore() {},
        beginPath() {}, stroke() {}, fill() {}, closePath() {}, arc() {},
        moveTo(x, y) { moves.push([x, y]); },
        lineTo(x, y) { lines.push([x, y]); },
      };
      let canvasEl, inputEl, logText = '';
      const readoutSpans = [], linkButtons = [], linkBadges = [];
      const makeEl = (tag, opts) => {
        const el = {
          tag, value: '', style: {}, clientWidth: 640, clientHeight: 400,
          empty() {
            if (opts?.cls === 'dg-readout') readoutSpans.length = 0;
            if (opts?.cls === 'dg-links') { linkButtons.length = 0; linkBadges.length = 0; }
          },
          addClass() {},
          setText(t) { if (tag === 'pre') logText = t; },
          setPointerCapture() {}, releasePointerCapture() {}, hasPointerCapture() { return false; },
          getContext() { moves = []; lines = []; frames.push(moves); lineFrames.push(lines); return ctx; },
          createDiv(o) { return makeEl('div', o); },
          createSpan(o) {
            if (opts?.cls === 'dg-readout' && o?.text) readoutSpans.push(o.text);
            if (opts?.cls === 'dg-links' && o?.text) linkBadges.push(o.text);
            return makeEl('span', o);
          },
          createEl(childTag, o) {
            const c = makeEl(childTag, o);
            if (childTag === 'canvas') canvasEl = c;
            if (childTag === 'textarea') inputEl = c;
            if (opts?.cls === 'dg-links' && childTag === 'button') { c.text = o?.text; linkButtons.push(c); }
            return c;
          },
        };
        return el;
      };
      const createdFiles = [];
      const play = views.get('dugerior-play')({});
      play.eklenti = null;
      play.app = { vault: { create: async (file, content) => { createdFiles.push([file, content]); } } };
      play.contentEl = makeEl('div');
      play.onOpen();
      assert.ok(canvasEl && frames.length >= 1);
      const sample = () => frames.at(-1)[160]; // grid line (0, -80) -> tests pitch & pan directly
      const base = sample();
      // Vertical drag changes pitch (y changes, x unchanged at x=0? check y spread changes)
      canvasEl.onpointerdown({ pointerId: 1, pointerType: 'mouse', button: 0, clientX: 200, clientY: 200, shiftKey: false });
      canvasEl.onpointermove({ pointerId: 1, pointerType: 'mouse', buttons: 1, clientX: 200, clientY: 280, shiftKey: false });
      canvasEl.onpointerup({ pointerId: 1 });
      const pitched = sample();
      assert.ok(Math.abs(pitched[1] - base[1]) > 50, 'vertical drag must change pitch');
      assert.ok(Math.abs(pitched[0] - base[0]) < 1e-6, 'pure vertical drag must not change yaw');
      // Shift+drag pans both x and y directly
      canvasEl.onpointerdown({ pointerId: 2, pointerType: 'mouse', button: 0, clientX: 200, clientY: 200, shiftKey: true });
      canvasEl.onpointermove({ pointerId: 2, pointerType: 'mouse', buttons: 1, clientX: 245, clientY: 230, shiftKey: true });
      canvasEl.onpointerup({ pointerId: 2 });
      const panned = sample();
      assert.ok(Math.abs((panned[0] - pitched[0]) - 45) < 1e-6, 'shift-drag must pan X');
      assert.ok(Math.abs((panned[1] - pitched[1]) - 30) < 1e-6, 'shift-drag must pan Y');
      // Middle-button drag pans without shift
      canvasEl.onpointerdown({ pointerId: 3, pointerType: 'mouse', button: 1, clientX: 100, clientY: 100, shiftKey: false, preventDefault() {} });
      canvasEl.onpointermove({ pointerId: 3, pointerType: 'mouse', buttons: 4, clientX: 80, clientY: 125, shiftKey: false });
      canvasEl.onpointerup({ pointerId: 3 });
      const midPanned = sample();
      assert.ok(Math.abs((midPanned[0] - panned[0]) + 20) < 1e-6, 'middle-drag must pan X');
      assert.ok(Math.abs((midPanned[1] - panned[1]) - 25) < 1e-6, 'middle-drag must pan Y');
      // Right-button drag pans
      canvasEl.onpointerdown({ pointerId: 31, pointerType: 'mouse', button: 2, clientX: 100, clientY: 100, shiftKey: false, preventDefault() {} });
      canvasEl.onpointermove({ pointerId: 31, pointerType: 'mouse', buttons: 2, clientX: 115, clientY: 90, shiftKey: false });
      canvasEl.onpointerup({ pointerId: 31 });
      const rightPanned = sample();
      assert.ok(Math.abs((rightPanned[0] - midPanned[0]) - 15) < 1e-6, 'right-drag must pan X');
      assert.ok(Math.abs((rightPanned[1] - midPanned[1]) + 10) < 1e-6, 'right-drag must pan Y');
      // Double-click resets camera
      canvasEl.ondblclick();
      const reset = sample();
      assert.ok(Math.abs(reset[0] - base[0]) < 1e-6 && Math.abs(reset[1] - base[1]) < 1e-6, 'dblclick must reset camera');
      // Fusion 360 orbit: dragging right rotates front point (0, +80) right
      const frontSample = () => lineFrames.at(-1)[160];
      const frontBase = frontSample();
      canvasEl.onpointerdown({ pointerId: 32, pointerType: 'mouse', button: 0, clientX: 200, clientY: 200, shiftKey: false });
      canvasEl.onpointermove({ pointerId: 32, pointerType: 'mouse', buttons: 1, clientX: 240, clientY: 200, shiftKey: false });
      canvasEl.onpointerup({ pointerId: 32 });
      const frontOrbited = frontSample();
      assert.ok(frontOrbited[0] > frontBase[0] + 10, 'dragging right must orbit front point right (Fusion 360)');
      // Shift + Middle-drag orbits (Fusion 360)
      canvasEl.onpointerdown({ pointerId: 33, pointerType: 'mouse', button: 1, clientX: 200, clientY: 200, shiftKey: true, preventDefault() {} });
      canvasEl.onpointermove({ pointerId: 33, pointerType: 'mouse', buttons: 4, clientX: 240, clientY: 200, shiftKey: true });
      canvasEl.onpointerup({ pointerId: 33 });
      const frontShiftMid = frontSample();
      assert.ok(frontShiftMid[0] > frontOrbited[0] + 10, 'Shift+middle drag must orbit');
      canvasEl.ondblclick();
      // Pitching to horizon (pitch ≈ 0) must fade/cull grid lines (no 322-line grey slab)
      canvasEl.onpointerdown({ pointerId: 34, pointerType: 'mouse', button: 0, clientX: 200, clientY: 200, shiftKey: false });
      canvasEl.onpointermove({ pointerId: 34, pointerType: 'mouse', buttons: 1, clientX: 200, clientY: 115, shiftKey: false });
      canvasEl.onpointerup({ pointerId: 34 });
      assert.ok(frames.at(-1).length < 40, 'horizon pitch must cull grid lines instead of stacking 322 lines');
      canvasEl.ondblclick();
      // Escape cancels running job
      let killed = 0;
      play.child = { kill() { killed++; } };
      inputEl.onkeydown({ key: 'Escape', preventDefault() {} });
      assert.equal(killed, 1);
      assert.equal(play.child, null);
      assert.equal(logText, 'Stopped.');
      // Projectile 3D arc rendering: verify readout and 3D Z height shifts screen Y with pitch
      const projPayload = {
        experiment: 'projectile', device: 'cpu', speed_m_s: 20, angle_deg: 45, samples: 16,
        min_range_m: 31.2, max_range_m: 40.0, max_height_m: 10.0,
        trajectories: [[[0, 0], [20, 10], [40, 0]]],
        markdown: '```lua dugerior\nreturn { summary = "Projectile" }\n```',
      };
      assert.equal(play.setResult(projPayload, 'return projectile(20, 45, 16)'), true);
      assert.deepEqual(readoutSpans, ['Range  31.2–40 m', 'Peak  10 m', 'Angle  45°']);
      // In lineFrames.at(-1): 322 grid lines + 1 launch line + 1 ground shadow = 324; index 324 is peak (x=0, y=0, z>0)
      const peakAtBase = lineFrames.at(-1)[324];
      assert.ok(peakAtBase && peakAtBase[1] < -20, '3D projectile peak must project above ground (negative screen Y)');
      canvasEl.onpointerdown({ pointerId: 4, pointerType: 'mouse', button: 0, clientX: 200, clientY: 200, shiftKey: false });
      canvasEl.onpointermove({ pointerId: 4, pointerType: 'mouse', buttons: 1, clientX: 200, clientY: 280, shiftKey: false });
      canvasEl.onpointerup({ pointerId: 4 });
      const peakAtSteeperPitch = lineFrames.at(-1)[324];
      assert.ok(peakAtSteeperPitch[1] > peakAtBase[1] + 10, 'increasing pitch must shift 3D Z peak downward toward ground');
      // Terminal help & save naming for projectile
      inputEl.value = 'help';
      inputEl.onkeydown({ key: 'Enter', preventDefault() {} });
      assert.match(logText, /projectile/i);
      assert.match(logText, /orbit\(/i);
      assert.match(logText, /colab gpu/i);
      assert.match(logText, /\bssh\b/i);
      inputEl.value = 'save';
      inputEl.onkeydown({ key: 'Enter', preventDefault() {} });
      assert.equal(createdFiles.length, 1);
      assert.match(createdFiles[0][0], /^projectile-\d+\.md$/);
      // Orbit 3D rendering and readout
      const orbitFramesBefore = lineFrames.length;
      assert.equal(play.setResult({
        experiment: 'orbit', device: 'mps', v_ratio: 1.0, tilt_deg: 25, samples: 4096,
        bound_orbits: 4000, escaped: 64, crashed: 32,
        orbits: [
          { status: 'bound', pts: [[1, 0, 0], [0, 0.9, 0.42], [-1, 0, 0]] },
          { status: 'escaped', pts: [[1, 0, 0], [1.5, 2.0, 0.9], [2.4, 3.1, 1.2]] },
          { status: 'crashed', pts: [[1, 0, 0], [0.5, 0.2, 0.1], [0.2, 0.05, 0]] },
        ],
      }, 'return orbit(1.0, 25, 4096)'), true);
      assert.deepEqual(readoutSpans, ['Bound  4000/4096', 'Escaped  64', 'Crashed  32']);
      assert.ok(lineFrames.length > orbitFramesBefore && lineFrames.at(-1).length > 350, 'orbit must render crash ring, equatorial shadows, and 3D orbital paths');
      // Generic 3D Lua scene rendering and readout
      const sceneFramesBefore = lineFrames.length;
      assert.equal(play.setResult({
        experiment: 'scene', device: 'lua', title: 'Custom Lua',
        readout: [['Bodies', '3'], ['Steps', '200']],
        rings: [{ r: 2.0, color: '#ffbf69', z: 0 }],
        curves: [{ pts: [[0, 0, 0], [1, 1, 1.5], [2, 0, 0]], color: '#57dec4', width: 2 }],
        points: [{ x: 0, y: 0, z: 0, color: '#ffbf69', r: 5 }],
      }, 'scene.title("Custom Lua")\nscene.point(0,0,0)'), true);
      assert.deepEqual(readoutSpans, ['Bodies  3', 'Steps  200']);
      assert.match(logText, /Custom Lua/);
      assert.ok(lineFrames.length > sceneFramesBefore && lineFrames.at(-1).length > 360, 'scene must render rings and 3D curves');
      // Braking rendering stays working
      assert.equal(play.setResult({
        experiment: 'braking', device: 'cpu', samples_per_group: 4,
        low_friction_pass: 1, high_friction_pass: 4, limit_m: 2,
        distances: [[1.5, 2.5], [1.0, 1.2]],
      }, 'return braking(4, 2, 8)'), true);
      assert.deepEqual(readoutSpans, ['Low friction  1/4', 'High friction  4/4', 'Limit  2 m']);
      // Stage ↔ memory note HUD with mocked eklenti
      const inspected = [];
      play.eklenti = {
        info(name) { inspected.push(name); },
        veri() {
          return {
            harita: Promise.resolve({
              notlar: [{ ad: 'projectile-model' }, { ad: 'other-note' }],
              baglar: [[0, 1, '='], [0, 1, '≠']],
            }),
            bulgular: Promise.resolve({ bosluk: [{ a: 'projectile-model', b: 'other-note' }] }),
          };
        },
      };
      assert.equal(play.setResult(projPayload, 'return projectile(20, 45, 16)'), true);
      await new Promise(r => setImmediate(r));
      assert.equal(linkButtons.length, 1);
      assert.equal(linkButtons[0].text, 'projectile-model');
      assert.deepEqual(linkBadges, ['= 1', '≠ 1', '? 1']);
      linkButtons[0].onclick();
      assert.deepEqual(inspected, ['projectile-model']);
      inputEl.value = 'clear';
      inputEl.onkeydown({ key: 'Enter', preventDefault() {} });
      assert.equal(linkButtons.length, 0);
      assert.equal(linkBadges.length, 0);
      play.onClose();
    } finally {
      global.window = prevWin;
      global.ResizeObserver = prevRO;
    }
  }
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
  const rerunBtn = buttons.find(b => b.text === 'Run in Playground');
  assert.ok(rerunBtn, 'info modal must show Run in Playground when card has rerun');
  const ranJobs = [];
  const prevAc = plugin.ac;
  plugin.ac = async tur => { assert.equal(tur, 'dugerior-play'); };
  plugin.app.workspace.getLeavesOfType = () => [{ view: { runJob(code) { ranJobs.push(code); } } }];
  await rerunBtn.onclick();
  assert.deepEqual(ranJobs, ['return braking(4, 2, 1024)']);
  plugin.ac = prevAc;
  await buttons.find(b => b.text === 'patience-pays').onclick();
  assert.equal(title, 'patience-pays');
  assert.equal(buttons.some(b => b.text === 'Run in Playground'), false);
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
  // NotSekmesi renders Run in Playground for rerun cards without auto-running on open
  const noteButtons = [];
  const notePane = {
    empty() { noteButtons.length = 0; }, addEventListener() {},
    createDiv() { return notePane; }, createSpan() {},
    createEl(tag, opts) { const el = { text: opts?.text }; if (tag === 'button') noteButtons.push(el); return el; }
  };
  const notView = views.get('dugerior-not')({});
  notView.app = plugin.app;
  notView.ad = 'fast-menu';
  notView.contentEl = notePane;
  const noteRan = [];
  const prevAc2 = plugin.ac;
  plugin.ac = async tur => { assert.equal(tur, 'dugerior-play'); };
  plugin.app.workspace.getLeavesOfType = () => [{ view: { runJob(code) { noteRan.push(code); } } }];
  await notView.yenile();
  assert.deepEqual(noteRan, [], 'opening a note must never auto-run its rerun command');
  const noteRerunBtn = noteButtons.find(b => b.text === 'Run in Playground');
  assert.ok(noteRerunBtn, 'NotSekmesi must render Run in Playground when note card has rerun');
  await noteRerunBtn.onclick();
  assert.deepEqual(noteRan, ['return braking(4, 2, 1024)']);
  plugin.ac = prevAc2;
  await assert.rejects(source.sor('sistem', 'yeniden'));
  await assert.rejects(source.sor('betik'));
  await assert.rejects(source.sor('yaz', 'overwrite'));
  const trialText = ['```lua dugerior','return {','  summary = "Board trial",',
    '  rerun = "return braking(4, 2, 1024)",','  low_friction_pass = 0,','}','```'].join('\n');
  const board = new source.constructor({kaynak:'kopru', kopru:path.resolve('test-bridge.py'), python:'python3'});
  fs.writeFileSync(board.ayar.kopru, [
    'import sys, pathlib', 'cmd = sys.argv[1:]',
    'if cmd == ["oku","trial","1"]: print("Header"); print('+JSON.stringify(trialText)+')',
    'elif cmd[0] == "yaz": pathlib.Path(cmd[1]+".md").write_text(sys.stdin.read())',
    'elif cmd == ["sistem","surecler"]: print("Linux test")',
    'else: sys.exit(1)'
  ].join('\n'));
  assert.equal((await board.card('trial')).low_friction_pass, 0);
  assert.equal((await board.sor('sistem','surecler')).trim(), 'Linux test');
  await assert.rejects(board.saveTrial('not a result'));
  const saved = await board.saveTrial(trialText);
  assert.match(saved, /^run-[a-f0-9]{32}$/);
  assert.equal(fs.readFileSync(saved+'.md','utf8'), trialText);
  for (const response of ['total 400 KB, free 90 KB, processes 5, uptime 123 s', 'toplam 400 KB, bos 90 KB, surec 5, acik kalma 123']) {
    source.sor = async () => response;
    assert.deepEqual(await source.durum(), { total: 400, free: 90, processes: 5, uptime: 123 });
  }
  fs.writeFileSync(modulePath, 'custom');
  assert.notEqual(setup().status, 0);
  assert.equal(fs.readFileSync(modulePath, 'utf8'), 'custom');
  console.log('OK: temporary setup, engine, relations, findings, read-only commands, board formats, existing plugin protection');
}
