import { test } from "node:test";
import assert from "node:assert/strict";
import { WALKER_UPDATES, CrossCountryRoamerType, CrossCountryRoamerAction } from "../js/sim/walkerTypes/crossCountryRoamers.js";
import { spawnTaxCollector } from "../js/sim/walkerSpawn.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

test("a tax collector without a road near its office is removed when it leaves home", () => {
  const office = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.TaxCollector, x: 5, y: 5, size: 2, walkerId: 1 };
  const state = { buildings: [null, office], grids: { terrain: new Int32Array(228 * 228) }, mapOrigin: 0 };
  const walker = { id: 1, type: CrossCountryRoamerType.taxCollector, buildingId: 1, state: WalkerState.Alive,
    actionState: CrossCountryRoamerAction.atHome, waitTicks: 1, animationFrame: 0 };
  WALKER_UPDATES[CrossCountryRoamerType.taxCollector](state, walker);
  assert.equal(walker.maxRoamLength, 512);
  assert.equal(walker.state, WalkerState.Dead);
});

test("a palace without a road sends no tax collector", () => {
  const palace = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.VillagePalace, x: 5, y: 5, size: 4,
    walkerId: 0, numWorkers: 10, walkerSpawnDelay: 0, housesCovered: 0 };
  const state = { buildings: [null, palace], walkers: [null], grids: { terrain: new Int32Array(228 * 228) }, mapOrigin: 0,
    city: { palaceBuildingId: 1 }, laborConfig: { laborersOf: () => 10 } };
  spawnTaxCollector(state, palace);
  assert.equal(palace.walkerId, 0);
  assert.equal(palace.problemFlag, 2);
});
