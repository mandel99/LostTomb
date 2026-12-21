import test from "node:test";
import assert from "node:assert/strict";
import { buildingAnimationOffset } from "../js/render/buildingAnimationOffset.js";
import { housesWaterInRadius } from "../js/render/animationSource.js";
import { genericAnimationOffset } from "../js/render/cityRenderer.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Builds a context with one building on tile 5. */
function context(building, extra = {}) {
  return {
    buildingIds: Uint16Array.of(0, 0, 0, 0, 0, 1),
    sprites: new Uint8Array(6),
    buildings: [null, building],
    record: () => ({ sprites: 4, speed: 0, canReverse: false }),
    shouldAdvance: () => true,
    advance: (sprite) => (sprite + 1 > 4 ? 1 : sprite + 1),
    laborers: () => 10,
    isFloodplainFarm: () => false,
    housesWaterInRadius: () => 0,
    isPalace: () => false,
    mainBuilding: (id) => id,
    ...extra,
  };
}

test("a well shows its pool frame only while a house in range lacks water", () => {
  const well = { buildingType: BuildingType.Well, numWorkers: 0 };
  assert.equal(buildingAnimationOffset(context(well, { housesWaterInRadius: () => 0 }), 100, 5), 1);
  assert.equal(buildingAnimationOffset(context(well, { housesWaterInRadius: () => 1 }), 100, 5), 0);
  assert.equal(buildingAnimationOffset(context(well, { housesWaterInRadius: () => 2 }), 100, 5), 0);
});

test("a workshop animates only with workers and a stored load", () => {
  const potter = { buildingType: BuildingType.Potter, numWorkers: 3, storedAmount: 0 };
  assert.equal(buildingAnimationOffset(context(potter), 100, 5), 0);
  potter.storedAmount = 100;
  const c = context(potter);
  assert.equal(buildingAnimationOffset(c, 100, 5), 1);
  assert.equal(c.sprites[5], 1);
});

test("a booth animates while its show runs", () => {
  const booth = { buildingType: BuildingType.Booth, numWorkers: 2, jugglerShowDays: 0 };
  assert.equal(buildingAnimationOffset(context(booth), 100, 5), 0);
  booth.jugglerShowDays = 5;
  assert.equal(buildingAnimationOffset(context(booth), 100, 5), 1);
});

test("housesWaterInRadius reports a dry house, watered houses and no house", () => {
  const ids = new Uint16Array(228 * 228);
  const state = { buildings: [null, { x: 5, y: 5 }, { x: 6, y: 5, houseSize: 1, houseWaterService: 0 }], grids: { buildingIds: ids }, mapOrigin: 0, mapWidth: 50, mapHeight: 50 };
  assert.equal(housesWaterInRadius(state, 1, 2), 2);
  ids[5 * 228 + 6] = 2;
  assert.equal(housesWaterInRadius(state, 1, 2), 0);
  state.buildings[2].houseWaterService = 1;
  assert.equal(housesWaterInRadius(state, 1, 2), 1);
});

test("the generic animation sits 30 pixels plus 15 per footprint step below the offset top", () => {
  assert.deepEqual(genericAnimationOffset({ offsetX: 43, offsetY: 37, height: 73 }, 1), { dx: 43, dy: 9 });
});
