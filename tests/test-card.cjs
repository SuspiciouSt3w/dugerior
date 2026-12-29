// SPDX-License-Identifier: Apache-2.0
const assert = require("node:assert/strict");
const {parseCard}=require("../card.js");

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
