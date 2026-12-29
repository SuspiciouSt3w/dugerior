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
    const metric = /^ *(speed_m_s|limit_m|samples_per_group|low_friction_pass|high_friction_pass|angle_deg|samples|min_range_m|max_range_m|max_height_m) *= *(\d{1,5}(?:\.\d{1,4})?),? *$/.exec(line);
    if (metric) {
      if (Object.hasOwn(card, metric[1])) return;
      card[metric[1]] = Number(metric[2]);
      continue;
    }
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

module.exports = { readCard, parseCard, formatCard, upsertCardText, findNoteFile, readNoteText };
