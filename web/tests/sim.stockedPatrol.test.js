import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnStockedPatrol } from "../js/sim/walkerSpawn.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

test("a library without papyrus for its walker cost spawns no librarian", () => {
  const library = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.Library, x: 5, y: 5, size: 2,
    walkerId: 0, storedAmount: 0, numWorkers: 10, housesCovered: 0, walkerSpawnDelay: 200 };
  const state = {
    buildings: [null, library], walkers: [null], mapOrigin: 0,
    grids: { terrain: new Int32Array(228 * 228) },
    buildingModels: { [BuildingType.Library]: { walkerCost: 20 } },
    laborConfig: { laborersOf: () => 10 },
  };
  spawnStockedPatrol(state, library);
  assert.equal(library.walkerId, 0);
  assert.equal(library.problemFlag, 2);
});
