// SPDX-License-Identifier: Apache-2.0
const assert = require("node:assert/strict");
const { parseCard, formatCard, upsertCardText } = require("../card.js");

const makeCard = (fields, eol = "\n") =>
  ["```lua dugerior", "return {", ...fields, "}", "```"].join(eol);

const validFields = [
  'summary = "Test",',
  "speed_m_s = 4.0000,",
  "low_friction_pass = 0,",
];
const expected = { summary: "Test", speed_m_s: 4, low_friction_pass: 0 };

const parsed = parseCard(makeCard(validFields));
assert.deepEqual(parsed, expected);
assert.strictEqual(parsed.low_friction_pass, 0);

const crlf = parseCard(makeCard(validFields, "\r\n"));
assert.deepEqual(crlf, expected);

assert.strictEqual(parseCard(makeCard([...validFields, 'summary = "Dup",'])), undefined);
assert.strictEqual(parseCard(makeCard(['summary = os.execute("id"),', "speed_m_s = 4.0000,", "low_friction_pass = 0,"])), undefined);
assert.strictEqual(parseCard(["```lua dugerior", 'os.execute("id")', "return {", ...validFields, "}", "```"].join("\n")), undefined);

const projectileFields = [
  'summary = "Simulated projectile v1, drag=0..0.08",',
  "speed_m_s = 20.0000,",
  "angle_deg = 45.0000,",
  "samples = 1024,",
  "min_range_m = 33.9722,",
  "max_range_m = 40.7747,",
  "max_height_m = 10.1937,",
  'rerun = "return projectile(20, 45, 1024)",',
];
assert.deepEqual(parseCard(makeCard(projectileFields)), {
  summary: "Simulated projectile v1, drag=0..0.08",
  speed_m_s: 20,
  angle_deg: 45,
  samples: 1024,
  min_range_m: 33.9722,
  max_range_m: 40.7747,
  max_height_m: 10.1937,
  rerun: "return projectile(20, 45, 1024)",
});
assert.strictEqual(parseCard(makeCard(['summary = "Bad rerun",', 'rerun = "return \\"bad\\"",'])), undefined);
assert.strictEqual(parseCard(makeCard(['summary = "Bad rerun",', 'rerun = os.execute("id"),'])), undefined);

// formatCard & upsertCardText
const formatted = formatCard({
  summary: "  Braking check  ",
  result: "Passed",
  rerun: "return braking(4, 2, 1024)",
  speed_m_s: 4,
  low_friction_pass: 208,
});
assert.deepEqual(parseCard(formatted), {
  summary: "Braking check",
  result: "Passed",
  rerun: "return braking(4, 2, 1024)",
  speed_m_s: 4,
  low_friction_pass: 208,
});

for (const badFields of [
  {},
  { summary: "   " },
  { summary: 'Has "quote"' },
  { summary: "Has \\slash" },
  { summary: "Line\nbreak" },
  { summary: "x".repeat(161) },
  { summary: "Ok", unknown: "nope" },
  { summary: "Ok", speed_m_s: -1 },
  { summary: "Ok", speed_m_s: Number.NaN },
  { summary: "Ok", speed_m_s: 100000 },
]) {
  assert.throws(() => formatCard(badFields));
}

const plainNote = "# Heading\n\nBody text.\n";
const withCard = upsertCardText(plainNote, { summary: "Plain summary" });
assert.deepEqual(parseCard(withCard), { summary: "Plain summary" });
assert.ok(withCard.endsWith("\n\n# Heading\n\nBody text.\n"));

const fmNote = "---\nbasari: 5\nhiz: 2\n---\n# Heading\nBody\n";
const withFmCard = upsertCardText(fmNote, { summary: "FM summary", next: "Verify" });
assert.ok(withFmCard.startsWith("---\nbasari: 5\nhiz: 2\n---\n```lua dugerior\n"));
assert.deepEqual(parseCard(withFmCard), { summary: "FM summary", next: "Verify" });
assert.ok(withFmCard.endsWith("\n\n# Heading\nBody\n"));

const replaced = upsertCardText(withFmCard, { summary: "Updated summary", result: "Done" });
assert.ok(replaced.startsWith("---\nbasari: 5\nhiz: 2\n---\n```lua dugerior\n"));
assert.deepEqual(parseCard(replaced), { summary: "Updated summary", result: "Done" });
assert.strictEqual(replaced.match(/```lua dugerior/g).length, 1);
assert.ok(replaced.endsWith("\n\n# Heading\nBody\n"));
