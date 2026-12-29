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
    const metric = /^ *(speed_m_s|limit_m|samples_per_group|low_friction_pass|high_friction_pass) *= *(\d{1,5}(?:\.\d{1,4})?),? *$/.exec(line);
    if (metric) {
      if (Object.hasOwn(card, metric[1])) return;
      card[metric[1]] = Number(metric[2]);
      continue;
    }
    const pair = /^ *(summary|condition|result|evidence|next) *= *"([^"\\\x00-\x1f]{1,160})",? *$/u.exec(line);
    if (!pair || Object.hasOwn(card, pair[1]) || !pair[2].trim()) return;
    card[pair[1]] = pair[2].trim();
  }
  if (card.summary) return card;
}

// The engine shortens unique filenames and keeps paths for duplicates.
function readCard(root, name) {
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
  let fd;
  try {
    const target = find(root, 0);
    if (!target) return;
    fd = fs.openSync(target, fs.constants.O_RDONLY | fs.constants.O_NOFOLLOW | fs.constants.O_NONBLOCK);
    if (!fs.fstatSync(fd).isFile()) return;
    const buf = Buffer.alloc(4096);
    return parseCard(buf.toString('utf8', 0, fs.readSync(fd, buf, 0, buf.length, 0)));
  } catch { return; }
  finally { if (fd !== undefined) fs.closeSync(fd); }
}
module.exports = { readCard, parseCard };
