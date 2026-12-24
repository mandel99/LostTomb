import test from "node:test";
import assert from "node:assert/strict";
import { StonemasonAction, WorkerType, findLayoutPair, pairWaitingMason } from "../js/sim/pyramidWorkerSelection.js";

/** A pyramid of the medium size whose root is building 1, with one stonemason (walker 1) on the paired part. */
function pairedSite(actionState) {
  const buildings = [null];
  for (let part = 0; part < 36; part += 1) {
    buildings.push({ id: part + 1, subtype: part, pyramidSizeVariant: 1, pyramidWorkerId: 0 });
  }
  const state = { buildings, walkers: [null, { type: WorkerType.stoneMason, actionState }], pyramidStyle: 3 };
  const left = buildings.findIndex((b, id) => id > 0 && findLayoutPair(state, id) > 0);
  const right = findLayoutPair(state, left);
  buildings[right].pyramidWorkerId = 1;
  return { state, left, right };
}

test("a stonemason waiting on the paired piece is found, so a laborer may bring its stone", () => {
  const { state, left, right } = pairedSite(StonemasonAction.waiting);
  assert.equal(pairWaitingMason(state, left, [left, right]), 1);
});

test("a stonemason that still selects its piece does not count as waiting", () => {
  const { state, left, right } = pairedSite(StonemasonAction.selectingPiece);
  assert.equal(pairWaitingMason(state, left, [left, right]), 0);
});
