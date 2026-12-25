/** Tests of the walker list pictures and the enemy panel kinds of the tile window: the runtime image of a walker picture
 * and the enemy layouts of the soldier and ship kinds. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { captureOrigin, enemyPanelKind, walkerRuntimeId } from "../js/ui/buildingInfo/walkerInfo.js";
import { WalkerKind } from "../js/ui/buildingInfo/walkerPhrase.js";

test("enemyPanelKind gives the ship layout to enemy ships and the soldier layout to enemy soldiers", () => {
  assert.equal(enemyPanelKind(WalkerKind.EnemyTransport), "ship");
  assert.equal(enemyPanelKind(WalkerKind.EnemyWarship), "ship");
  assert.equal(enemyPanelKind(WalkerKind.EgyptianWarship), "ship");
  assert.equal(enemyPanelKind(WalkerKind.EgyptianTransport), "ship");
  assert.equal(enemyPanelKind(WalkerKind.EnemyArcher), "soldier");
  assert.equal(enemyPanelKind(WalkerKind.EnemyEliteInfantry), "soldier");
  assert.equal(enemyPanelKind(WalkerKind.BedouinInfantry), "soldier");
});

test("enemyPanelKind leaves the other kinds to the default panel", () => {
  assert.equal(enemyPanelKind(WalkerKind.TradeCaravan), null);
  assert.equal(enemyPanelKind(WalkerKind.FishingBoat), null);
  assert.equal(enemyPanelKind(WalkerKind.DeliveryMan), null);
});

test("walkerRuntimeId is the image id the record stores, and none for a record without a picture", () => {
  assert.equal(walkerRuntimeId({ type: 1, imageId: 321, direction: 0, previousDirection: 0, animationFrame: 0 }), 321);
  assert.equal(walkerRuntimeId({ type: 1 }), 0);
  assert.equal(walkerRuntimeId({ type: 1, imageId: 0 }), 0);
  /* A picture the walker tick has not stored yet draws nothing. */
  assert.equal(walkerRuntimeId({ type: 1, imageId: -2 }), 0);
});

test("captureOrigin starts the crop at the walker sprite corner and clamps it to the view", () => {
  assert.deepEqual(captureOrigin({ left: 90.4, top: 59.6 }), { x: 90, y: 60 });
  assert.deepEqual(captureOrigin({ left: -6, top: -15 }), { x: 0, y: 0 });
  assert.deepEqual(captureOrigin({ left: 100, top: 5 }, 24), { x: 100, y: 24 });
});
