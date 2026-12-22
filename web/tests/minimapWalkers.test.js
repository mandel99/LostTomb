import { test } from "node:test";
import assert from "node:assert/strict";
import { LandKind, minimapWalkerLandKind, minimapWalkerOtherKind, minimapWalkerShipKind } from "../js/render/minimapWalkers.js";
import { OVERLAYS } from "../js/render/overlays.js";

/** Builds a walker table from `[type, next, extra]` rows; id 0 is unused. */
function table(rows) {
  return [null, ...rows.map(([type, next = 0, extra = {}]) => ({ type, nextWalkerIdOnSameTile: next, ...extra }))];
}

test("land kind: hostile soldier, dangerous animal and formation soldiers", () => {
  assert.equal(minimapWalkerLandKind(table([[43]]), [], 1), LandKind.hostile);
  assert.equal(minimapWalkerLandKind(table([[82]]), [], 1), LandKind.animal);
  assert.equal(minimapWalkerLandKind(table([[5]]), [], 1), 0);
  const soldiers = table([[11, 0, { formationIndex: 1 }]]);
  assert.equal(minimapWalkerLandKind(soldiers, [null, { requestEventId: -1 }], 1), 1);
  assert.equal(minimapWalkerLandKind(soldiers, [null, { requestEventId: 3 }], 1), 0);
});

test("land kind follows the tile chain to the first deciding walker", () => {
  assert.equal(minimapWalkerLandKind(table([[5, 2], [83]]), [], 1), LandKind.animal);
});

test("ship kind: friendly 1, enemy 2", () => {
  assert.equal(minimapWalkerShipKind(table([[25]]), 1), 1);
  assert.equal(minimapWalkerShipKind(table([[93]]), 1), 2);
  assert.equal(minimapWalkerShipKind(table([[5]]), 1), 0);
});

test("other kind: criminals show without an overlay, overlay walkers with theirs, none with hidden cliffs", () => {
  assert.equal(minimapWalkerOtherKind(OVERLAYS.None, table([[23]]), [], 1), 1);
  assert.equal(minimapWalkerOtherKind(OVERLAYS.None, table([[5]]), [], 1), 0);
  assert.equal(minimapWalkerOtherKind(OVERLAYS.Fire, table([[10]]), [], 1), 1);
  assert.equal(minimapWalkerOtherKind(OVERLAYS.Fire, table([[23]]), [], 1), 0);
  assert.equal(minimapWalkerOtherKind(OVERLAYS.HideCliffs, table([[23]]), [], 1), 0);
});
