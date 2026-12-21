/** Tests of the wharf and warship info pages (ui/buildingInfo/pages): the wharf types, the order titles and the
 * selected order of the warship panel. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WarshipAction } from "../js/sim/warships.js";
import { WarshipOrder } from "../js/sim/warshipOrders.js";
import { isWharfType } from "../js/ui/buildingInfo/pages/wharfPage.js";
import { selectedOrder, orderTitleEntry } from "../js/ui/buildingInfo/pages/warshipPage.js";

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
