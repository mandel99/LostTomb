/** Tests of the city overlay metrics, column pieces, column rules and the walker-pass draw. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  OVERLAYS, OverlayStyle, OverlayBuildingType, columnFor, columnPieces, columnSpriteOffset, crimeHeight,
  desirabilityHeight, drawOverlay, fertilityHeight, foodStockHeight, malariaHeight,
} from "../js/render/overlays.js";

test("overlay ids keep the native numbering used by the menus", () => {
  assert.equal(OVERLAYS.Religion, 4);
  assert.equal(OVERLAYS.Fire, 8);
  assert.equal(OVERLAYS.Physician, 22);
  assert.equal(OVERLAYS.HideCliffs, 51);
});

test("fertility and desirability bands step one level each", () => {
  assert.equal(fertilityHeight(0), 0);
  assert.equal(fertilityHeight(5), 1);
  assert.equal(fertilityHeight(10), 2);
  assert.equal(fertilityHeight(79), 8);
  assert.equal(fertilityHeight(80), 9);
  assert.equal(desirabilityHeight(0, false), 0);
  assert.equal(desirabilityHeight(0, true), 3);
  assert.equal(desirabilityHeight(-11, true), 0);
  assert.equal(desirabilityHeight(-6, true), 1);
  assert.equal(desirabilityHeight(25, true), 9);
});

test("risk metrics scale hundredths to levels and skip non-house buildings", () => {
  assert.equal(malariaHeight({ houseSize: 0, houseMalariaRisk: 250 }), 0);
  assert.equal(malariaHeight({ houseSize: 1, houseMalariaRisk: 250 }), 2);
  assert.equal(crimeHeight({ buildingType: OverlayBuildingType.PoliceStation, houseSize: 1, houseCrimeRisk: 900 }), 0);
  assert.equal(crimeHeight({ buildingType: 1, houseSize: 1, houseCrimeRisk: 900 }), 9);
});

test("food stock shows 1 when the stock covers the population, 10 when none is held", () => {
  const houseModels = [{ foodTypes: 1 }];
  const food = (stock) => [{ buildingType: 0, houseSize: 1, subtype: 0, housePopulation: 10, houseFood: [stock, 0, 0, 0, 0, 0, 0, 0] }];
  assert.equal(foodStockHeight(food(10), houseModels, 0, true), 1);
  assert.equal(foodStockHeight(food(0), houseModels, 0, true), 10);
  assert.equal(foodStockHeight(food(0), houseModels, 0, false), 0);
});

test("column pieces stack one middle piece per level under the base", () => {
  assert.deepEqual(columnPieces(0), [{ piece: "cap", dx: 9, dy: -8 }]);
  assert.equal(columnPieces(1).length, 2);
  const three = columnPieces(3);
  assert.equal(three.length, 2 + 2);
  assert.equal(three.filter((p) => p.piece === "middle").length, 2);
  assert.equal(columnPieces(14).length, 2 + 9, "heights above the cap draw ten levels");
});

test("column sprite offsets follow the height band of the risk style", () => {
  assert.equal(columnSpriteOffset(9, OverlayStyle.Risk), 9);
  assert.equal(columnSpriteOffset(6, OverlayStyle.Risk), 3);
  assert.equal(columnSpriteOffset(2, OverlayStyle.Risk), 0);
  assert.equal(columnSpriteOffset(9, OverlayStyle.Service), 0);
  assert.equal(columnSpriteOffset(1, OverlayStyle.Water), 12);
});

test("column rules show the access of houses and nothing for other buildings", () => {
  assert.deepEqual(columnFor(OVERLAYS.Physician, { houseSize: 1, housePhysicianAccess: 50 }),
    { height: 5, style: OverlayStyle.Service });
  assert.equal(columnFor(OVERLAYS.Physician, { houseSize: 0, housePhysicianAccess: 50 }), null);
  assert.equal(columnFor(OVERLAYS.Education, { houseSize: 1 }), null, "undecoded fields show nothing");
  assert.deepEqual(columnFor(OVERLAYS.Fire, { prevPartBuildingId: 0, fireRisk: 250 }), { height: 2, style: OverlayStyle.Risk });
  assert.equal(columnFor(OVERLAYS.Fire, { prevPartBuildingId: 3, fireRisk: 250 }), null);
  assert.deepEqual(columnFor(OVERLAYS.Labor, { houseSize: 0, housesCovered: 150 }), { height: 50, style: OverlayStyle.Service });
});

test("bazaar access counts the stock of the foods the city can supply", () => {
  const building = { houseSize: 1, subtype: 0, housePopulation: 10, houseInventory: [20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] };
  const context = { houseModels: [{ foodTypes: 1 }], canProduce: (resource) => resource === 1 };
  assert.deepEqual(columnFor(OVERLAYS.BazaarAccess, building, context), { height: 2, style: OverlayStyle.Service });
});

test("drawOverlay draws one column per standing house at its tile centre", () => {
  const calls = [];
  const ctx = { fillStyle: "", fillRect: (...args) => calls.push(args) };
  const renderer = { tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }) };
  const state = {
    buildings: [
      { state: 1, gridOffset: 228 + 2, houseSize: 1, houseMalariaRisk: 300 },
      { state: 0, gridOffset: 0, houseSize: 1, houseMalariaRisk: 300 },
    ],
  };
  drawOverlay(ctx, renderer, state, OVERLAYS.Malaria);
  assert.ok(calls.length > 0);
  assert.ok(calls.every(([x]) => x >= 20 && x <= 40), "only the standing house is drawn");
  const before = calls.length;
  drawOverlay(ctx, renderer, state, OVERLAYS.Grain);
  assert.equal(calls.length, before, "tile overlays draw nothing in this port");
});
