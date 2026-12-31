// SPDX-License-Identifier: Apache-2.0
'use strict';
const fs = require('node:fs'), path = require('node:path');

// A deliberately small subset of Lua. Never evaluate a note as a program.
function parseCard(prefix) {
  let text = prefix.replace(/^\uFEFF/, '').replace(/\r\n/g, '\n');
  if (text.startsWith('---\n')) {
    const end = text.indexOf('\n---\n', 3);
    if (end < 0) return;
    text = text.slice(end + 5);
  }
  const block = /^```lua dugerior\nreturn \{\n([^{}]*?)\n\}\n```[ \t]*(?:\n|$)/.exec(text.trimStart());
  if (!block) return;
  const card = {};
  const lines = block[1].split('\n');
  for (const [i, line] of lines.entries()) {
    if (i < lines.length - 1 && !line.trimEnd().endsWith(',')) return;
    const metric = /^ *([A-Za-z_][A-Za-z0-9_]{0,31}) *= *(-?\d{1,9}(?:\.\d{1,6})?|"[a-z_çğıöşü][a-z0-9_çğıöşü]*"),? *$/.exec(line);
    if (metric && !/^(?:summary|condition|result|evidence|next|rerun|check)$/.test(metric[1])) {
      if (Object.hasOwn(card, metric[1])) return;
      if (Buffer.byteLength(metric[2]) > 26) return;
      Object.defineProperty(card, metric[1], { enumerable:true, writable:true, configurable:true,
        value:metric[2][0] === '"' ? metric[2].slice(1,-1) : Number(metric[2]) });
      continue;
    }
    const check = /^ *check *= *function\(n\) return ([^"\\\x00-\x1f]{1,160}) end,? *$/u.exec(line);
    if (check && !Object.hasOwn(card, "check")) { card.check = check[1]; continue; } // shown as text, only the board runs it
    const rel = /^ *(if[1-6]) *= *rel\("([=≈≠])", "([^"\\\x00-\x1f]{1,160})", function\(n, m\) return ([^"\\\x00-\x1f]{1,160}) end\),? *$/u.exec(line);
    if (rel && !Object.hasOwn(card, rel[1])) { card[rel[1]] = `${rel[2]} ${rel[3]} if ${rel[4]}`; continue; }
    const pair = /^ *(summary|condition|result|evidence|next|rerun) *= *"([^"\\\x00-\x1f]{1,160})",? *$/u.exec(line);
    if (!pair || Object.hasOwn(card, pair[1]) || !pair[2].trim()) return;
    card[pair[1]] = pair[2].trim();
  }
  if (card.summary) return card;
}

// The engine shortens unique filenames and keeps paths for duplicates.
function findNoteFile(root, name) {
  const parts = name.split('/');
  if (parts.some(p => !p || /^[._]/.test(p))) return;
  const file = parts.pop() + '.md';
  function find(dir, depth) {
    for (const item of fs.readdirSync(dir, { withFileTypes: true })) {
      if (/^[._]/.test(item.name)) continue;
      const full = path.join(dir, item.name);
      if (item.isFile() && item.name === file && depth >= parts.length) return full;
      if (item.isDirectory() && depth < 8 && (!parts.length || parts[depth] === item.name)) {
        const hit = find(full, depth + 1);
        if (hit) return hit;
      }
    }
  }
  return find(root, 0);
}

function readNoteText(root, name) {
  let fd;
  try {
    const target = findNoteFile(root, name);
    if (!target) return;
    fd = fs.openSync(target, fs.constants.O_RDONLY | fs.constants.O_NOFOLLOW | fs.constants.O_NONBLOCK);
    if (!fs.fstatSync(fd).isFile()) return;
    return fs.readFileSync(fd, 'utf8');
  } catch { return; }
  finally { if (fd !== undefined) fs.closeSync(fd); }
}

function readCard(root, name) {
  let fd;
  try {
    const target = findNoteFile(root, name);
    if (!target) return;
    fd = fs.openSync(target, fs.constants.O_RDONLY | fs.constants.O_NOFOLLOW | fs.constants.O_NONBLOCK);
    if (!fs.fstatSync(fd).isFile()) return;
    const buf = Buffer.alloc(4096);
    return parseCard(buf.toString('utf8', 0, fs.readSync(fd, buf, 0, buf.length, 0)));
  } catch { return; }
  finally { if (fd !== undefined) fs.closeSync(fd); }
}
const STRING_FIELDS = ['summary', 'condition', 'result', 'evidence', 'next', 'rerun'];
const NUMERIC_FIELDS = [
  'speed_m_s', 'limit_m', 'samples_per_group', 'low_friction_pass', 'high_friction_pass',
  'angle_deg', 'samples', 'min_range_m', 'max_range_m', 'max_height_m',
  'v_ratio', 'tilt_deg', 'bound_orbits', 'escaped', 'crashed',
];
const ALLOWED_FIELDS = new Set([...STRING_FIELDS, ...NUMERIC_FIELDS]);

function formatCard(fields) {
  if (!fields || typeof fields !== 'object' || Array.isArray(fields)) {
    throw new Error('Card fields must be an object.');
  }
  for (const key of Object.keys(fields)) {
    if (fields[key] !== undefined && !ALLOWED_FIELDS.has(key)) {
      throw new Error(`Unsupported card field: ${key}`);
    }
  }
  const lines = [];
  for (const key of STRING_FIELDS) {
    const val = fields[key];
    if (val === undefined || val === null) continue;
    if (typeof val !== 'string') throw new Error(`Card field "${key}" must be a string.`);
    const trimmed = val.trim();
    if (!trimmed || trimmed.length > 160 || /["\\\x00-\x1f]/.test(trimmed)) {
      throw new Error(`Invalid card field "${key}": 1..160 chars, no quotes, backslashes, or control characters.`);
    }
    lines.push(`  ${key} = "${trimmed}",`);
  }
  for (const key of NUMERIC_FIELDS) {
    const val = fields[key];
    if (val === undefined || val === null) continue;
    if (typeof val !== 'number' || !Number.isFinite(val) || val < 0) {
      throw new Error(`Card field "${key}" must be a non-negative finite number.`);
    }
    const formatted = Number.isInteger(val) ? String(val) : String(Number(val.toFixed(4)));
    if (!/^\d{1,5}(?:\.\d{1,4})?$/.test(formatted)) {
      throw new Error(`Card field "${key}" is out of range.`);
    }
    lines.push(`  ${key} = ${formatted},`);
  }
  if (!lines.some(line => line.startsWith('  summary = '))) {
    throw new Error('Card requires a non-empty summary.');
  }
  const block = '```lua dugerior\nreturn {\n' + lines.join('\n') + '\n}\n```';
  if (!parseCard(block)) throw new Error('Formatted card failed verification.');
  return block;
}

function upsertCardText(markdown, fields) {
  if (typeof markdown !== 'string') throw new Error('Markdown must be a string.');
  const cardBlock = formatCard(fields);
  const bom = markdown.startsWith('\uFEFF') ? '\uFEFF' : '';
  let text = (bom ? markdown.slice(1) : markdown).replace(/\r\n/g, '\n');
  let frontmatter = '';
  if (text.startsWith('---\n')) {
    const end = text.indexOf('\n---\n', 3);
    if (end >= 0) {
      frontmatter = text.slice(0, end + 5);
      text = text.slice(end + 5);
    }
  }
  const leading = /^[ \t\n]*```lua dugerior\nreturn \{\n[^{}]*?\n\}\n```[ \t]*(?:\n|$)/;
  const match = leading.exec(text);
  const rest = (match ? text.slice(match[0].length) : text).replace(/^\n+/, '');
  return bom + frontmatter + cardBlock + (rest ? '\n\n' + rest : '\n');
}

function scoreFeedback(text, reaction) {
  if (typeof text !== 'string') {
    throw new TypeError('text must be a string');
  }
  if (typeof reaction !== 'string' || !['worked','failed','fast','slow'].includes(reaction)) {
    throw new Error('Invalid reaction: expected worked, failed, fast, or slow');
  }

  const axis = ['worked','failed'].includes(reaction) ? 'basari' : 'hiz';
  const sign = ['worked','fast'].includes(reaction) ? 1 : -1;
  const source = `dugerior_${axis}_source`;
  const last = `dugerior_${axis}_last`;
  const eol = text.includes('\r\n') ? '\r\n' : '\n';
  const header = text.match(/^---\r?\n([\s\S]*?)^---(?:\r?\n|$)/m);
  const hasHeader = header?.index === 0;
  if (/^\uFEFF|^---(?:\s|$)/.test(text) && !hasHeader) throw new Error('Unsupported Markdown header.');
  const lines = hasHeader ? header[1].split(/\r?\n/).slice(0,-1) : [];
  const fields = new Map();
  for (const [i,line] of lines.entries()) {
    if (/^\s*(?:#|$)/.test(line)) continue;
    const match = /^([\w.-]+):(?:\s+(.*))?$/.exec(line);
    if (!match || fields.has(match[1])) throw new Error('Expected unique, flat YAML fields.');
    fields.set(match[1], { index:i, value:(match[2] || '').trim() });
  }
  const previous = fields.get(axis)?.value;
  if ((previous || fields.has(source)) && !['feedback', 'check'].includes(fields.get(source)?.value)) {
    throw new Error('This axis already has a manual or experimental score.');
  }
  if (previous && !/^-?(?:[0-9]|10)$/.test(previous)) throw new Error('Invalid prior score.');
  const value = previous ? Math.max(-10, Math.min(10, Number(previous) + 2 * sign)) : 5 * sign;
  for (const [key, val] of [[axis,value],[source,'feedback'],[last,reaction]]) {
    lines[fields.get(key)?.index ?? lines.length] = key + ': ' + val;
  }
  const body = hasHeader ? text.slice(header[0].length) : text;
  return ['---',...lines,'---',''].join(eol) + body;
}

module.exports = { scoreFeedback, readCard, parseCard, formatCard, upsertCardText, findNoteFile, readNoteText };
