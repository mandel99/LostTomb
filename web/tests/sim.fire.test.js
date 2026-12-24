// Tests for the fire port (js/sim/fire.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { followLink, updateFire, updateBurningRuins, FireMessage } from "../js/sim/fire.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const BUILDING_IN_USE = 1;
const BUILDING_RUBBLE = 4;

/**
 * Builds a disaster state with a single building at id `id` (default 8, so its phase matches a zero seed).
 * @param {number} id building id
 * @param {Object} fields building overrides
 * @param {Object} overrides state overrides
 * @returns {Object} city state
 */
function makeState(id, fields, overrides = {}) {
  const buildings = [];
  for (let i = 0; i <= id; i += 1) buildings.push(undefined);
  buildings[id] = {
    state: BUILDING_IN_USE, buildingType: BuildingType.HouseCrudeHut, x: 3, y: 3, gridOffset: 3 * 228 + 3,
    size: 1, houseSize: 0, housePopulation: 0, subtype: 0, prevPartBuildingId: 0, nextPartBuildingId: 0,
    fireRisk: 0, damageRisk: 0, ruinTimer: 0, isFireProof: 0, spawnWaitRandom: 0, ruinHasPlague: 0,
    resourceId: 0, distanceFromEntry: 0, ...fields,
  };
  return {
    buildings, highestBuildingId: id, city: {}, buildingModels: [],
    grids: { terrain: new Array(228 * 40).fill(0), buildingIds: new Array(228 * 40).fill(0), random: new Array(228 * 40).fill(0) },
    rng: { advance: () => ({ seed1: 0, random1_15Bit: 0 }) },
    disaster: {
      lastFire: 0, lastCollapse: 0, fireCooldown: 0, collapseCooldown: 0, fireCount: 0, collapseCount: 0,
      messagePopup: false, messageFlag: true,
    },
    gameTick: 100000,
    mapOrigin: 0, mapWidth: 40, mapHeight: 40,
    ...overrides,
  };
}

test("the first part of a chain is found by following previous links", () => {
  const buildings = [undefined, { prevPartBuildingId: 0 }, { prevPartBuildingId: 1 }, { prevPartBuildingId: 2 }];
  assert.equal(followLink(buildings, 3), 1);
});

test("a frozen city has no risk updates", () => {
  const state = makeState(8, { damageRisk: 2000 }, { housesFrozen: true });
  updateFire(state);
  assert.equal(state.buildings[8].state, BUILDING_IN_USE);
});

test("a building past the damage limit collapses to rubble and posts the collapse", () => {
  const posted = [];
  const cleared = [];
  const state = makeState(8, { damageRisk: 995, buildingModels: undefined }, {
    buildingModels: [],
    fireHooks: {
      postDisaster: (_s, message) => posted.push(message),
      clearBuildingRect: (_s, id) => cleared.push(id),
    },
  });
  state.buildingModels[BuildingType.HouseCrudeHut] = { damageRiskIncrement: 10, fireRiskIncrement: 0 };
  updateFire(state);
  assert.equal(state.buildings[8].state, BUILDING_RUBBLE);
  assert.deepEqual(posted, [FireMessage.Collapse]);
  assert.deepEqual(cleared, [8]);
});

test("a building past the fire limit burns into a ruin with its fire message", () => {
  const posted = [];
  const state = makeState(8, { fireRisk: 600 }, { fireHooks: { postDisaster: (_s, message) => posted.push(message) } });
  state.buildingModels[BuildingType.HouseCrudeHut] = { damageRiskIncrement: 0, fireRiskIncrement: 500 };
  updateFire(state);
  const b = state.buildings[8];
  assert.equal(b.buildingType, BuildingType.BurningRuin);
  assert.equal(b.isFireProof, 1);
  assert.equal(b.ruinTimer, 1);
  assert.deepEqual(posted, [FireMessage.Fire]);
});

test("a burning ruin ages and is cleared when its timer reaches 33", () => {
  const cleared = [];
  const state = makeState(8, {
    buildingType: BuildingType.BurningRuin, ruinTimer: 32, ruinHasPlague: 0, size: 1,
  }, { fireHooks: { clearBuildingRect: (_s, id) => cleared.push(id) } });
  updateBurningRuins(state);
  assert.equal(state.buildings[8].state, BUILDING_RUBBLE);
  assert.deepEqual(cleared, [8]);
});

test("a young burning ruin ages by one tick and does not spread on an odd tick", () => {
  const state = makeState(8, { buildingType: BuildingType.BurningRuin, ruinTimer: 0, size: 1 });
  updateBurningRuins(state);
  assert.equal(state.buildings[8].ruinTimer, 1);
  assert.equal(state.buildings[8].state, BUILDING_IN_USE);
  assert.equal(state.burning.count, 1);
});

test("a destroyed building leaves a burning ruin with rubble tiles", async () => {
  const { createFireHooks } = await import("../js/sim/destruction.js");
  const { destroyByFire } = await import("../js/sim/fire.js");
  const state = makeState(8, { x: 3, y: 3, gridOffset: 3 * 228 + 3, size: 1 }, {
    fireHooks: createFireHooks(),
    city: { population: 10 },
    tutorialFlags: [0, 0, 0, 0],
  });
  Object.assign(state.grids, { footprints: new Array(228 * 40).fill(0), images: new Array(228 * 40).fill(0), edges: new Array(228 * 40).fill(0) });
  state.grids.buildingIds[3 * 228 + 3] = 8;
  state.grids.terrain[3 * 228 + 3] = 8;
  destroyByFire(state, 8, 0);
  assert.equal(state.buildings[8].buildingType, BuildingType.BurningRuin);
  assert.equal(state.grids.buildingIds[3 * 228 + 3], 8);
  assert.notEqual(state.buildings[8].ruinTimer, 0);
});

test("a destroyed square building clears its tiles and leaves rubble on each", async () => {
  const { createFireHooks } = await import("../js/sim/destruction.js");
  const { destroyByFire } = await import("../js/sim/fire.js");
  const state = makeState(8, { x: 5, y: 5, gridOffset: 5 * 228 + 5, size: 2 }, { fireHooks: createFireHooks() });
  Object.assign(state.grids, { footprints: new Array(228 * 40).fill(0), images: new Array(228 * 40).fill(0), edges: new Array(228 * 40).fill(0) });
  for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) {
    state.grids.buildingIds[(5 + dy) * 228 + 5 + dx] = 8;
  }
  destroyByFire(state, 8, 0);
  const ruins = Object.values(state.buildings).filter((b) => b && b.buildingType === BuildingType.BurningRuin);
  assert.ok(ruins.length >= 1);
  assert.equal(state.grids.buildingIds[5 * 228 + 5] !== 0, true);
});

test("a ruin tile that a spreading fire adds above the highest id ages in the same pass", () => {
  // The native loop reads the highest building id on every pass, so the rubble records of the burned neighbour count.
  const state = makeState(8, { buildingType: BuildingType.BurningRuin, ruinTimer: 7, size: 1 }, { spreadDirection: 0 });
  state.buildings[5] = {
    state: BUILDING_IN_USE, buildingType: BuildingType.Granary, x: 3, y: 1, gridOffset: 1 * 228 + 3, size: 2,
    houseSize: 0, housePopulation: 0, subtype: 0, prevPartBuildingId: 0, nextPartBuildingId: 0, fireRisk: 0,
    damageRisk: 0, ruinTimer: 0, isFireProof: 0, spawnWaitRandom: 0, ruinHasPlague: 0, resourceId: 0, distanceFromEntry: 0,
  };
  state.grids.buildingIds[2 * 228 + 3] = 5;
  state.fireHooks = {
    squareOffset: (_s, i) => [[0, 0], [1, 0], [0, 1], [1, 1]][i],
    placeRubble: (s, id) => {
      if (id !== 0) return id;
      const rubbleId = s.highestBuildingId + 1;
      s.buildings[rubbleId] = {
        state: BUILDING_IN_USE, buildingType: BuildingType.BurningRuin, size: 1, spawnWaitRandom: 0, ruinTimer: 0,
        ruinHasPlague: 0, gridOffset: 0, prevPartBuildingId: 0, nextPartBuildingId: 0,
      };
      s.highestBuildingId = rubbleId;
      return rubbleId;
    },
  };
  updateBurningRuins(state);
  assert.equal(state.buildings[5].buildingType, BuildingType.BurningRuin);
  assert.equal(state.highestBuildingId, 11);
  assert.deepEqual([9, 10, 11].map((id) => state.buildings[id].ruinTimer), [2, 2, 2]);
  assert.equal(state.burning.count, 4);
  assert.equal(state.buildings[5].ruinTimer, 1);
});
