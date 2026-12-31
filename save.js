// SPDX-License-Identifier: Apache-2.0
'use strict';
// The desktop twin of esp32/programs/kaydet.c: one short request becomes a finished note. Both must give the same text,
// tests/save.cjs holds the shared examples. Nothing here runs a note as a program.
const FIELDS = ['summary', 'condition', 'result', 'evidence', 'next', 'rerun'];
const LETTER = { s: 0, c: 1, r: 2, n: 4, e: 3, x: 5 };
const SIGN = { '-': '', '=': '=', '~': '≈', '≈': '≈', '!': '≠', '≠': '≠' };
const REACTION = { worked: ['basari', 1], failed: ['basari', -1], fast: ['hiz', 1], slow: ['hiz', -1] };
const RESERVED = new Set(('and break do else elseif end false for function goto if in local nil not or repeat return then true until while check ' + FIELDS.join(' ')).split(' '));
const bytes = s => Buffer.byteLength(s, 'utf8');
const stop = message => { throw new Error(message); };

// Text that looks like a key or password. Notes are stored as plain text.
const SECRET = [
  /(?<![A-Za-z0-9_])(?:-----BEGIN |sk-[\w.-]{16}|gh[pousr]_[\w.-]{20}|github_pat_[\w.-]{20}|AKIA[\w.-]{16}|AIza[\w.-]{30}|xox[\w.-]{12}|hf_[\w.-]{20}|npm_[\w.-]{20}|eyJ[\w.-]{30})/,
  /(?<![A-Za-z0-9_])[0-9a-fA-F]{32,}(?![A-Za-z0-9_])/,
  /(?<![A-Za-z0-9_])(?:parola|sifre|şifre|password|passwd|secret|token|api[_ -]?key|anahtar) *[:=][ "']*[^\x00-\x20"']{6}/i,
];
const secret = text => SECRET.some(r => r.test(text));

function checkText(name, text) {
  if (/["\\\x00-\x1f]/.test(text)) stop(`${name} cannot contain quotes, backslashes or control characters`);
  if (!text || text.length > 160) stop(`${name} must have 1 to 160 characters, got ${text.length}`);
}

function parseRequest(input) {
  const req = { fields: {}, values: new Map(), links: [], reactions: {}, body: null }, rows = input.split('\n');
  let used = 0;
  while (rows.length) {
    const raw = rows.shift(), row = raw.replace(/\r$/, '');
    used += bytes(raw) + 1;
    if (used > 2041) stop('fields exceed 2 KB');
    if (row === 'b') { req.body = rows.join('\n'); break; }
    if (!row) continue;
    if (row[1] !== ' ') stop('bad field line: ' + row.slice(0, 60));
    const kind = row[0], text = row.slice(1).replace(/^ +| +$/g, ''), words = text.split(/ +/).filter(Boolean);
    if (secret(text)) stop('looks like a password or key, nothing written');
    if (kind === 'b') stop('text starts on the line after b');
    else if (Object.hasOwn(LETTER, kind)) { const name = FIELDS[LETTER[kind]]; checkText(name, text); req.fields[name] = text; }
    else if (kind === 'f' || kind === 'i') stop('checks (f) and conditional relations (i) run on the ESP32 board only, leave them out');
    else if (kind === 'v') for (const w of words) {
      const m = /^([A-Za-z_][A-Za-z0-9_]{0,31})=(-?\d{1,9}(?:\.\d{1,6})?|[a-z_çğıöşü][a-z0-9_çğıöşü]*)$/.exec(w);
      if (!m || Buffer.byteLength(m[2])>24 || RESERVED.has(m[1]) || /^if[1-6]$/.test(m[1])) stop(`bad value: ${w.slice(0, 60)} (use key=number)`);
      if (req.values.size === 24) stop('too many values');
      if (req.values.has(m[1])) stop('value given twice: ' + m[1]);
      req.values.set(m[1], /^[-0-9]/.test(m[2]) ? m[2] : JSON.stringify(m[2]));
    } else if (kind === 't') for (const w of words) {
      const r = Object.hasOwn(REACTION, w) && REACTION[w];
      if (!r || req.reactions[r[0]]) stop('bad reaction: ' + w.slice(0, 60));
      req.reactions[r[0]] = [r[1], w];
    } else if (kind === 'l') {
      if (words.length !== 2 || !Object.hasOwn(SIGN, words[0]) || /[[\]|#]/.test(words[1])) stop('a link is a sign and one note name');
      if (req.links.length === 12) stop('too many links');
      req.links.push({ sign: SIGN[words[0]], name: words[1], there: false });
    } else stop('unknown field: ' + kind);
  }
  if (req.body?.includes('\0')) stop('text contains a zero byte');
  if (secret(req.body || '')) stop('looks like a password or key, nothing written');
  return req;
}

// Front matter: every other line stays as it is.
function header(lines, reactions, messages) {
  const read = name => lines.find(l => l.startsWith(name + ':'))?.slice(name.length + 1).trim();
  const fresh = [];
  for (const axis of ['basari', 'hiz']) if (reactions[axis]) {
    const [sign, word] = reactions[axis], old = read(axis), source = read(`dugerior_${axis}_source`);
    if ((old || source !== undefined) && source !== 'feedback' && source !== 'check') { messages.push(`score kept: ${axis} was set by hand or by an experiment`); continue; }
    if (old && !/^[+-]?0*(?:\d|10)$/.test(old)) stop('invalid old score in ' + axis);
    const value = Math.max(-10, Math.min(10, old ? Number(old) + 2 * sign : 5 * sign));
    fresh.push(`${axis}: ${value}`, `dugerior_${axis}_source: feedback`, `dugerior_${axis}_last: ${word}`);
    messages.push(`score: ${axis} ${value}`);
  }
  if (!lines.length && !fresh.length) return '';
  const out = lines.map(l => {
    const i = fresh.findIndex(f => l.startsWith(f.slice(0, f.indexOf(':') + 1)));
    return i < 0 ? l : fresh.splice(i, 1)[0];
  });
  return ['---', ...out, ...fresh, '---', ''].join('\n');
}

// Old card lines stay in place unless the request replaces them.
function card(lines, { fields, values }) {
  if (!Object.keys(fields).length && !values.size && !lines) return '';
  const out = [], seen = new Set(), text = name => `  ${name} = "${fields[name]}",`;
  if (fields.summary) { out.push(text('summary')); seen.add('summary'); }
  for (const line of lines || []) {
    const body = line.replace(/^ +/, ''), name = /^[A-Za-z0-9_]*/.exec(body)[0];
    if (!name) continue;
    if (Object.hasOwn(fields, name)) { if (!seen.has(name)) out.push(text(name)); seen.add(name); continue; }
    if (values.has(name)) { out.push(`  ${name} = ${values.get(name)},`); seen.add(name); continue; }
    seen.add(name);
    out.push('  ' + body.replace(/[ ,]+$/, '') + ',');
  }
  if (!seen.has('summary')) stop('a card needs a summary (s)');
  for (const name of FIELDS) if (fields[name] && !seen.has(name)) out.push(text(name));
  for (const [name, value] of values) if (!seen.has(name)) out.push(`  ${name} = ${value},`);
  return '```lua dugerior\nreturn {\n' + out.join('\n') + '\n}\n```\n';
}

// A relation line that holds only a link the request restates with another sign is replaced.
function keepLine(line, links) {
  const names = [...line.matchAll(/\[\[(.*?)\]\]/g)].map(m => m[1]);
  if (line.startsWith('Brain-Eq:') && names.length === 1) {
    let keep = true;
    for (const l of links) if (l.name === names[0]) { if (!l.sign || line.slice(9).includes(l.sign)) l.there = true; else keep = false; }
    return keep;
  }
  if (!line.startsWith('Brain-Eq:') || names.length > 1) for (const l of links) if (!l.sign && names.includes(l.name)) l.there = true;
  return true;
}

// old: current note text or null. Returns the new text, messages for the agent and the link names.
function applySave(old, input, self) {
  if (typeof input !== 'string') stop('lines must be text');
  const req = parseRequest(input), messages = [];
  if (secret(self)) stop('looks like a password or key, nothing written');
  for (const l of req.links) if (self === l.name || self.endsWith('/' + l.name)) stop('a note cannot link to itself');
  let rest = old || '', top = [], lines = null;
  if (rest.includes('\r')) stop('this note has Windows line endings, use memory_replace');
  if (rest.startsWith('---\n')) {
    const end = rest.indexOf('\n---\n', 3);
    if (end < 0) stop('the --- block is not closed');
    top = end === 3 ? [] : rest.slice(4, end).split('\n');
    rest = rest.slice(end + 5);
  }
  const q = rest.replace(/^[\n ]+/, '');
  if (q.startsWith('```lua dugerior\n')) {
    const end = q.indexOf('\n}\n```');
    if (!q.startsWith('return {\n', 16) || end < 0) stop('the existing card is malformed, fix it with memory_replace');
    lines = q.slice(25, end).split('\n');
    rest = q.slice(end + 6).replace(/^ *\n?/, '');
  }
  const head = header(top, req.reactions, messages), block = card(lines, req);
  if (bytes(head + block) >= 4080) stop('header and card exceed 4 KB');
  let text = head + block;
  if (block && rest[0] !== '\n' && (rest || req.body !== null || req.links.length)) text += '\n';
  if (rest) {
    const all = rest.split('\n'), tail = all.pop();
    if (tail) all.push(tail);
    for (const line of all) if (keepLine(line, req.links)) text += line + '\n';
  }
  if (req.body) text += (rest ? '\n' : '') + req.body + (req.body.endsWith('\n') ? '' : '\n');
  const fresh = req.links.filter(l => !l.there);
  if (fresh.length && text) text += '\n';
  for (const l of fresh) text += `${l.sign ? `Brain-Eq: ${l.sign} ` : ''}[[${l.name}]]\n`;
  if (!text) stop('nothing to write');
  return { text, messages, links: req.links.map(l => l.name), words: Boolean(req.fields.summary || req.body) };
}

module.exports = { applySave };
