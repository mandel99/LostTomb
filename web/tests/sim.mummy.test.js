// Tests of the mummy walker and its spawn effect (js/sim/walkerTypes/mummy.js) and the criminal config.
import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnMummyEffect, updateMummy, MUMMY_TYPE, MummyAction, MUMMY_IMAGES } from "../js/sim/walkerTypes/mummy.js";
import { createCriminalConfig } from "../js/sim/criminalConfig.js";
import { WalkerState, WALKER_CAPACITY } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { scenarioInfo } from "../js/assets/saveFile.js";
import { updateMarketImage, carrierTick } from "../js/sim/bazaar.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

const ROAD = 64;

/**
 * Builds a minimal city state with one temple whose road access has a road.
 * @returns {Object} state
 */
function makeState() {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  terrain[20 * MAP_SIDE + 25] = ROAD;
  const walkers = Array.from({ length: WALKER_CAPACITY }, () => ({ state: WalkerState.Unused, type: 0 }));
  const buildings = [null, { buildingType: BuildingType.TempleBast, roadAccessX: 24, roadAccessY: 20, x: 22, y: 20, size: 2,
    state: 1, walkerRoamDirection: 0 }];
  return { grids: { terrain }, walkers, buildings, highestBuildingId: 1, rng: createRandomGenerator(12345, 6789),
    mapOrigin: 0, mapWidth: 100, mapHeight: 100, orientation: 0, currentPlayer: 0 };
}

test("the spawn effect raises a roaming mummy at a road near an eligible building and keeps the limit", () => {
  const state = makeState();
  const id = spawnMummyEffect(state, 3);
  assert.ok(id > 0);
  const mummy = state.walkers[id];
  assert.equal(mummy.type, MUMMY_TYPE);
  assert.equal(mummy.actionState, MummyAction.roaming);
  assert.equal(mummy.buildingId, 1);
  assert.deepEqual([mummy.x, mummy.y], [25, 20]);
  assert.equal(state.mummyLimit, 3);
});

test("without an eligible building nothing spawns and no random number is drawn", () => {
  const state = makeState();
  state.buildings[1].buildingType = BuildingType.Well;
  const before = state.rng.values.seed1;
  assert.equal(spawnMummyEffect(state, 2), 0);
  assert.equal(state.rng.values.seed1, before);
});

test("a roaming mummy takes the walk image and dies when its roam is used up with no road near", () => {
  const state = makeState();
  const id = spawnMummyEffect(state, 1);
  const mummy = state.walkers[id];
  updateMummy(state, mummy);
  assert.equal(mummy.imageGroup, MUMMY_IMAGES.walk);
  state.grids.terrain.fill(0);
  mummy.roamLength = mummy.maxRoamLength;
  updateMummy(state, mummy);
  assert.equal(mummy.state, WalkerState.Dead);
});

test("a fighting mummy raises another where its opponent fell, up to the limit", () => {
  const state = makeState();
  const id = spawnMummyEffect(state, 2);
  const mummy = state.walkers[id];
  const victim = state.walkers[5];
  Object.assign(victim, { state: WalkerState.Dead, type: 1, x: 30, y: 30, actionState: 0 });
  Object.assign(mummy, { actionState: 5, opponentId: 5 });
  updateMummy(state, mummy);
  const count = state.walkers.filter((w) => w.type === MUMMY_TYPE && w.state).length;
  assert.equal(count, 2);
  updateMummy(state, mummy);
  assert.equal(state.walkers.filter((w) => w.type === MUMMY_TYPE && w.state).length, 2);
});

test("the criminal config finds the road around a house and creates a walker there", () => {
  const state = makeState();
  const cfg = createCriminalConfig();
  assert.equal(cfg.roadWithin(state, 22, 20, 2, 2), true);
  assert.deepEqual(cfg.roadEntry(), { x: 25, y: 20 });
  const id = cfg.createWalker(state, 0, 23, 25, 20, 4);
  assert.ok(id > 0);
  assert.equal(state.walkers[id].type, 23);
});

test("scenarioInfo reads the kingdom grain supply flag from the scenario metadata", () => {
  const data = new Uint8Array(4096);
  new DataView(data.buffer).setInt32(740, 1, true);
  const info = scenarioInfo({ sections: { scenario: { data }, scenarioEvents: { data: new Uint8Array(0) } } });
  assert.equal(info.kingdomSuppliesGrain, 1);
});

test("a bazaar places its fancy or plain image over its footprint and keeps its building id", () => {
  const state = makeState();
  const cells = MAP_SIDE * MAP_SIDE;
  state.grids = { terrain: new Uint32Array(cells), images: new Uint32Array(cells), buildingIds: new Int16Array(cells),
    footprints: new Uint8Array(cells), edges: new Uint8Array(cells), orientation: 0 };
  state.desirabilityGrid = new Int8Array(cells);
  const bazaar = { id: 7, state: 1, x: 10, y: 10, size: 2, gridOffset: 10 * MAP_SIDE + 10 };
  assert.equal(updateMarketImage(state, bazaar), false);
  state.desirabilityGrid[bazaar.gridOffset] = 31;
  assert.equal(updateMarketImage(state, bazaar), true);
  bazaar.state = 0;
  assert.equal(updateMarketImage(state, bazaar), false);
});

test("a dying delivery boy draws the corpse frames of the carrier sprite group", () => {
  const state = makeState();
  const carrier = { id: 3, state: WalkerState.Alive, type: 66, actionState: 4, waitTicks: 8, leadingWalkerId: 0, animationFrame: 0,
    buildingId: 1, isGhost: 0, direction: 0, previousDirection: 0 };
  state.walkers[3] = carrier;
  carrierTick(state, carrier);
  assert.equal(carrier.imageGroup, 48);
  assert.equal(carrier.imageOffset, 96 + 4);
});
