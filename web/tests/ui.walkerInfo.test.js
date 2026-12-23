/** Tests of the walker info helpers of the tile window: the warship hull and crew entries and the
 * walker name reference. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { hullEntry, crewEntry, walkerNameEntry, SHIP_TEXT } from "../js/ui/buildingInfo/walkerInfo.js";

test("the hull entry classifies the hit point percentage like UnitPanelHullText", () => {
  assert.equal(hullEntry(100, 100), 3);
  assert.equal(hullEntry(91, 100), 3);
  assert.equal(hullEntry(90, 100), 4);
  assert.equal(hullEntry(70, 100), 5);
  assert.equal(hullEntry(50, 100), 6);
  assert.equal(hullEntry(30, 100), 7);
  assert.equal(hullEntry(15, 100), 8);
  assert.equal(hullEntry(0, 0), 8);
});

test("the crew entry follows the movement phase: rested, tired, exhausted", () => {
  assert.equal(crewEntry(0), SHIP_TEXT.crewRested);
  assert.equal(crewEntry(1), SHIP_TEXT.crewTired);
  assert.equal(crewEntry(2), SHIP_TEXT.crewExhausted);
  assert.equal(SHIP_TEXT.crewRested, 28);
  assert.equal(SHIP_TEXT.crewExhausted, 30);
});

test("a walker has a name only when it has a name group", () => {
  assert.equal(walkerNameEntry({ nameGroup: -1, nameId: 0 }), null);
  assert.equal(walkerNameEntry({}), null);
  assert.deepEqual(walkerNameEntry({ nameGroup: 5, nameId: 2 }), { group: 5, entry: 2 });
});
