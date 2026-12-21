// Tests for the god effects of js/sim/godEffects.js: the flood quality clamp and the storage yard count, plus the
// victory movie path of js/ui/outcomeFlow.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createGodEffects, floodQualityAdd, storageYardCount } from "../js/sim/godEffects.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { VICTORY_MOVIE } from "../js/ui/outcomeFlow.js";

test("floodQualityAdd changes the next flood quality and clamps it to 0..100", () => {
  const state = { flood: { settings: { nextQuality: 50 } } };
  assert.equal(floodQualityAdd(state, 20), 70);
  assert.equal(state.flood.settings.nextQuality, 70);
  assert.equal(floodQualityAdd(state, 500), 100);
  assert.equal(floodQualityAdd(state, -500), 0);
});

test("floodQualityAdd does nothing without flood settings", () => {
  assert.equal(floodQualityAdd({}, 10), 0);
});

test("storageYardCount counts only storage yards in use", () => {
  const state = {
    buildings: [
      { state: BuildingState.InUse, buildingType: BuildingType.StorageYard },
      { state: BuildingState.InUse, buildingType: BuildingType.StorageYard },
      { state: BuildingState.Unused, buildingType: BuildingType.StorageYard },
      { state: BuildingState.InUse, buildingType: BuildingType.StorageRoom },
      null,
    ],
  };
  assert.equal(storageYardCount(state), 2);
  assert.equal(storageYardCount({}), 0);
});

test("createGodEffects exposes the ported effects", () => {
  const effects = createGodEffects();
  assert.equal(typeof effects.floodQualityAdd, "function");
  assert.equal(typeof effects.storageYardCount, "function");
  assert.equal(typeof effects.sinkAllShips, "function");
  assert.equal(typeof effects.bastMajorBlessing, "function");
  assert.equal(typeof effects.ptahMinorBlessing, "function");
});

test("the victory movie is the high-resolution win_grand movie of the mission data", () => {
  assert.equal(VICTORY_MOVIE, "BINKS/High/win_grand_big.bik");
});
