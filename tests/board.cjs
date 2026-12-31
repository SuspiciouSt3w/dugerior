// SPDX-License-Identifier: Apache-2.0
'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');

const home = fs.mkdtempSync(path.join(os.tmpdir(), 'dugerior-board-'));
const dir = path.join(home, 'notes');
fs.mkdirSync(dir);

const hidden = 'NEVER_RETURN_THIS_PASSAGE';
const expectedBoardCard = {
  summary: 'Board card summary',
  condition: 'board fixture',
  result: 'pass',
  samples: 4,
};

const boardNoteMarkdown = [
  '```lua dugerior',
  'return {',
  `  summary = "${expectedBoardCard.summary}",`,
  `  condition = "${expectedBoardCard.condition}",`,
  `  result = "${expectedBoardCard.result}",`,
  `  samples = ${expectedBoardCard.samples},`,
  '}',
  '```',
  '',
  hidden,
  '',
].join('\n');

const recordMarkdown = [
  '```lua dugerior',
  'return {',
  '  summary = "Recorded board run",',
  '  condition = "fake python",',
  '  result = "pass",',
  '  samples = 3,',
  '}',
  '```',
  '',
  '# Recorded run',
  'Recorded detail.',
  '',
].join('\n');

const bridgeLog = path.join(home, 'bridge.jsonl');
const bridgePath = path.join(home, 'bridge.py');
fs.writeFileSync(
  bridgePath,
  [
    'import json',
    'import sys',
    '',
    `LOG_PATH = ${JSON.stringify(bridgeLog)}`,
    `MARKDOWN = ${JSON.stringify(boardNoteMarkdown)}`,
    '',
    'argv = sys.argv[1:]',
    "cmd = argv[0] if argv else ''",
    "stdin_data = sys.stdin.read()",
    '',
    "with open(LOG_PATH, 'a', encoding='utf-8') as fh:",
    "    fh.write(json.dumps({'argv': argv, 'stdin': stdin_data}) + '\\n')",
    '',
    "if cmd == 'noktalar':",
    "    sys.stdout.write('x\\ty\\tscore\\tchunks\\tnote\\n0\\t0\\t-/-\\t1\\ttest\\n')",
    "elif cmd == 'cizgiler':",
    "    sys.stdout.write('Done.\\n')",
    "elif cmd == 'oku':",
    "    if len(argv) < 3 or argv[1] != 'test' or argv[2] != '1':",
    "        sys.stderr.write(f'unexpected oku args: {argv!r}\\n')",
    '        sys.exit(1)',
    "    sys.stdout.write('test 1/1\\n' + MARKDOWN)",
    "elif cmd == 'score-prefix': print('MD:' + MARKDOWN.encode().hex())",
    "elif cmd == 'degistir': print('OK')",
    "elif cmd == 'kaydet':",
    "    sys.stdout.write('change 1: test.md (undo number: 1)\\n')",
    "elif cmd == 'yaz':",
    '    if len(argv) < 2:',
    "        sys.stderr.write(f'missing yaz name: {argv!r}\\n')",
    '        sys.exit(1)',
    "    sys.stdout.write('OK\\n')",
    'else:',
    "    sys.stderr.write(f'unexpected command: {argv!r}\\n')",
    '    sys.exit(1)',
    '',
  ].join('\n')
);

const fakePython = path.join(home, 'fake-python.cjs');
fs.writeFileSync(
  fakePython,
  [
    `#!${process.execPath}`,
    "'use strict';",
    `process.stdout.write(JSON.stringify({ markdown: ${JSON.stringify(recordMarkdown)} }) + '\\n');`,
    '',
  ].join('\n'),
  { mode: 0o755 }
);
fs.chmodSync(fakePython, 0o755);

function run(args, extraEnv = {}, success = true) {
  const result = spawnSync(
    process.execPath,
    [path.resolve(__dirname, '../cli.js'), ...args],
    {
      env: {
        HOME: home,
        MEMORY_DIR: dir,
        DUGERIOR_BOARD_BRIDGE: bridgePath,
        PATH: process.env.PATH || '/usr/bin:/bin',
        ...extraEnv,
      },
      encoding: 'utf8',
      timeout: 10000,
    }
  );
  assert.equal(
    result.status,
    success ? 0 : 1,
    result.error ? String(result.error) : result.stderr || result.stdout
  );
  assert.ok(!result.stdout.includes(hidden), 'stdout leaked note body');
  return result.stdout;
}

const cli = (args, extraEnv) => JSON.parse(run(args, extraEnv));

try {
  assert.deepEqual(cli(['info','test']).card, expectedBoardCard);
  assert.deepEqual(cli(['brief']).notes[0].card, expectedBoardCard);
  run(['write','test','overwrite'], {}, false);
  run(['card','test','new card'], {}, false);
  assert.equal(cli(['feedback','test','fast']).changed, true);
  assert.match(run(['save','test','s Short lines\nt worked']), /undo number/);
  const recordOut = run(['record', 'return braking(4,2,1024)'], { DUGERIOR_PYTHON: fakePython });
  assert.match(JSON.parse(recordOut).note, /^run-/);
  const calls = fs
    .readFileSync(bridgeLog, 'utf8')
    .trim()
    .split('\n')
    .filter(Boolean)
    .map((line) => JSON.parse(line));

  assert.ok(calls.some((call) => call.argv[0] === 'noktalar'));
  assert.ok(calls.some((call) => call.argv[0] === 'cizgiler'));
  assert.ok(
    calls.some((call) => call.argv[0] === 'oku' && call.argv[1] === 'test' && call.argv[2] === '1')
  );

  assert.equal(calls.find(call => call.argv[0] === 'kaydet').stdin, 's Short lines\nt worked');
  const change = calls.find(call => call.argv[0] === 'degistir');
  const [before,after] = change.stdin.split('\0');
  assert.ok(boardNoteMarkdown.startsWith(before));
  assert.ok(after.startsWith('---\nhiz: 5\n'));
  assert.ok(after.endsWith(before));
  const writes = calls.filter((call) => call.argv[0] === 'yaz');
  assert.equal(writes.length, 1);
  assert.match(
    writes[0].argv[1],
    /^run-[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i
  );
  assert.equal(writes[0].stdin, recordMarkdown);

  assert.deepEqual(fs.readdirSync(dir), []);
} finally {
  fs.rmSync(home, { recursive: true, force: true });
}
