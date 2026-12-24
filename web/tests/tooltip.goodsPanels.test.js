import test from "node:test";
import assert from "node:assert/strict";
import { luxuryPanelText, mapFlagOnTile, walkerGoodsEntry } from "../js/ui/tooltip/goodsText.js";
import { layoutSmallPanel, luxuryPanelWidth, walkerPanelWidth } from "../js/ui/tooltip/panelLayout.js";
import { advisorFocus, tradeAdvisorRows } from "../js/ui/tooltip/advisorRows.js";
import { countLuxuryKinds } from "../js/sim/luxuryKinds.js";

test("luxury panel text lists the kinds that have a city", () => {
  const counts = new Array(16).fill(0);
  counts[0] = 2;
  counts[3] = 1;
  assert.equal(luxuryPanelText(counts, (group, entry) => `${group}:${entry}`), "23:39,23:42");
  assert.equal(luxuryPanelText(new Array(16).fill(0), () => "x"), "");
});

test("walker goods text follows the id ranges", () => {
  assert.deepEqual(walkerGoodsEntry(1), { group: 49, entry: 3 });
  assert.deepEqual(walkerGoodsEntry(2), { group: 48, entry: 5 });
  assert.deepEqual(walkerGoodsEntry(14), { group: 48, entry: 23 });
  assert.deepEqual(walkerGoodsEntry(26), { group: 48, entry: 39 });
  assert.deepEqual(walkerGoodsEntry(30), { group: 48, entry: 56 });
  assert.deepEqual(walkerGoodsEntry(4), { group: 48, entry: -36 });
  assert.deepEqual(walkerGoodsEntry(60), { group: 48, entry: 50 });
});

test("small panel sits right of the pointer, below in the upper half", () => {
  assert.deepEqual(layoutSmallPanel({ mouseX: 10, mouseY: 100, width: luxuryPanelWidth(2) }), { x: 30, y: 110, width: 170, height: 20, text: { x: 35, y: 115 } });
  const low = layoutSmallPanel({ mouseX: 500, mouseY: 300, width: walkerPanelWidth(40) });
  assert.deepEqual([low.x, low.y, low.width], [420, 268, 60]);
});

test("trade rows: filter, back, marker and one row per listed resource", () => {
  const rows = tradeAdvisorRows(20, null);
  assert.equal(rows.length, 18);
  assert.deepEqual(rows[2], [506, 0, 606, 0]);
  assert.equal(advisorFocus(6, 410, 400, { trade: { listed: 20, luxuryRow: null } }), 1);
  assert.equal(advisorFocus(6, 200, 400, { trade: { listed: 20, luxuryRow: null } }), 2);
  assert.equal(advisorFocus(6, 100, 56 + 22 * 4 + 3, { trade: { listed: 20, luxuryRow: null } }), 8);
  assert.equal(advisorFocus(6, 550, 56 + 22 * 2 + 3, { trade: { listed: 20, luxuryRow: 2 } }), 3);
  assert.equal(advisorFocus(6, 550, 56 + 22 * 2 + 3, { trade: { listed: 20, luxuryRow: null } }), 0);
  assert.equal(tradeAdvisorRows(5, null).length, 8);
});

test("luxury kinds are counted for open selling cities while luxury goods are imported", () => {
  const city = { isOpen: true, sold: [19], nameId: 0, routeId: 1 };
  const state = {
    city: { tradeStatus: Object.assign(new Array(36).fill(0), { 19: 1 }) },
    empire: { objects: [null, city, { ...city, nameId: 2 }, { ...city, isOpen: false }], limits: [[], new Array(36).fill(100)] },
  };
  const result = countLuxuryKinds(state);
  assert.equal(result.total, 2);
  assert.equal(result.counts[0], 1);
  state.city.tradeStatus[19] = 2;
  assert.equal(countLuxuryKinds(state).total, 0);
});

test("the map flag of a tile is found behind the other walkers", () => {
  const walkers = [null, { type: 5, nextWalkerIdOnSameTile: 2 }, { type: 36, nextWalkerIdOnSameTile: 0, resourceId: 50 }, { type: 5, nextWalkerIdOnSameTile: 0 }];
  assert.equal(mapFlagOnTile(walkers, 1), walkers[2]);
  assert.equal(mapFlagOnTile(walkers, 3), null);
  assert.equal(mapFlagOnTile(walkers, 0), null);
});
