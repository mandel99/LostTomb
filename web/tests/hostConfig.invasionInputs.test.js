// Tests for the invasion launch inputs read from the scenario metadata (hostConfig.js invasionInputsOf).
import { test } from "node:test";
import assert from "node:assert/strict";
import { invasionInputsOf } from "../js/sim/hostConfig.js";

const SECTION_BYTES = 1592;

/**
 * Builds a metadata section with the invasion fields set.
 * @returns {{data: Uint8Array}} the section
 */
function section() {
  const data = new Uint8Array(SECTION_BYTES);
  const view = new DataView(data.buffer);
  view.setInt16(36, 12, true);
  view.setInt16(908, 16, true); view.setInt16(910, 53, true);
  view.setInt16(912, 109, true); view.setInt16(914, 39, true);
  for (let i = 0; i < 16; i += 1) { view.setInt16(744 + i * 2, -1, true); view.setInt16(776 + i * 2, -1, true); }
  view.setInt16(744, 15, true); view.setInt16(776, 56, true);
  view.setInt16(744 + 9 * 2, 40, true); view.setInt16(776 + 9 * 2, 41, true);
  view.setInt32(1260 + 8, 75, true); view.setInt32(1272 + 8, 47, true);
  view.setInt32(1260, -1, true); view.setInt32(1272, -1, true);
  return { data };
}

test("the invasion entry is the land exit tile and the exit the land entry tile", () => {
  const inputs = invasionInputsOf(section());
  assert.deepEqual(inputs.entry, { x: 109, y: 39 });
  assert.deepEqual(inputs.exit, { x: 16, y: 53 });
  assert.equal(inputs.enemyKind, 12);
});

test("the sixteen point slots are signed words, land first and sea after", () => {
  const { invasionPoints } = invasionInputsOf(section());
  assert.equal(invasionPoints.length, 16);
  assert.deepEqual(invasionPoints[0], { x: 15, y: 56 });
  assert.deepEqual(invasionPoints[1], { x: -1, y: -1 });
  assert.deepEqual(invasionPoints[9], { x: 40, y: 41 });
});

test("the three sea landing points read their x and y values", () => {
  const { seaPoints } = invasionInputsOf(section());
  assert.equal(seaPoints.length, 3);
  assert.deepEqual(seaPoints[0], { x: -1, y: -1 });
  assert.deepEqual(seaPoints[2], { x: 75, y: 47 });
  assert.equal(invasionInputsOf(undefined), null);
});
