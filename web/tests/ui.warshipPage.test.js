/** Tests of the wharf and warship info pages (ui/buildingInfo/pages): the wharf types, the order titles and the
 * selected order of the warship panel. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WarshipAction } from "../js/sim/warships.js";
import { WarshipOrder } from "../js/sim/warshipOrders.js";
import { isWharfType } from "../js/ui/buildingInfo/pages/wharfPage.js";
import { selectedOrder, orderTitleEntry } from "../js/ui/buildingInfo/pages/warshipPage.js";
import { hullEntry, crewEntry } from "../js/ui/buildingInfo/walkerInfo.js";

test("the transport and warship wharves have a wharf page, the other kinds do not", () => {
  assert.equal(isWharfType(BuildingType.TransportWharf), true);
  assert.equal(isWharfType(BuildingType.WarshipWharf), true);
  assert.equal(isWharfType(BuildingType.Dock), false);
});

test("the selected order follows the ship's action like the native fallback order", () => {
  assert.equal(selectedOrder(WarshipAction.holdingPosition), WarshipOrder.hold);
  assert.equal(selectedOrder(WarshipAction.patrolling), WarshipOrder.patrol);
  assert.equal(selectedOrder(WarshipAction.hunting), WarshipOrder.hunt);
  assert.equal(selectedOrder(WarshipAction.returningToDock), WarshipOrder.repair);
  assert.equal(selectedOrder(WarshipAction.waitingAtWharf), WarshipOrder.dock);
});

test("the order title entries of the warship panel are the native 9, 11, 13, 15 and 17", () => {
  assert.equal(orderTitleEntry(WarshipAction.holdingPosition), 9);
  assert.equal(orderTitleEntry(WarshipAction.patrolling), 11);
  assert.equal(orderTitleEntry(WarshipAction.hunting), 13);
  assert.equal(orderTitleEntry(WarshipAction.returningToDock), 15);
  assert.equal(orderTitleEntry(WarshipAction.sailing), 17);
});

test("the hull entry follows the native percentage bands from 8 (emptiest) to 3 (fullest)", () => {
  const bands = [[0, 8], [15, 8], [16, 7], [30, 7], [31, 6], [50, 6], [51, 5], [70, 5], [71, 4], [90, 4], [91, 3], [100, 3]];
  for (const [percent, entry] of bands) assert.equal(hullEntry(percent, 100), entry, `hull ${percent} percent`);
});

test("a warship without a maximum hit point count counts as empty", () => {
  assert.equal(hullEntry(5, 0), 8);
});

test("the crew entry is rested, tired or exhausted by the movement phase, other phases exhausted", () => {
  assert.equal(crewEntry(0), 28);
  assert.equal(crewEntry(1), 29);
  assert.equal(crewEntry(2), 30);
  assert.equal(crewEntry(7), 30);
});
