/** Tests of the walker list selection of the tile window: the index of the shown walker stays inside the list. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { selectedWalkerIndex } from "../js/ui/buildingInfo/walkerInfo.js";

test("selectedWalkerIndex keeps the first walker until a choice is made", () => {
  assert.equal(selectedWalkerIndex(undefined, 3), 0);
  assert.equal(selectedWalkerIndex(undefined, 0), 0);
});

test("selectedWalkerIndex keeps a chosen index inside the list", () => {
  assert.equal(selectedWalkerIndex(2, 3), 2);
  assert.equal(selectedWalkerIndex(5, 3), 2);
  assert.equal(selectedWalkerIndex(-1, 3), 0);
  assert.equal(selectedWalkerIndex(1, 0), 0);
});
