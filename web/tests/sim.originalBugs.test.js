// Tests for bugs of the original game that the web fixes on purpose: store orders freed twice, two obelisks that share
// their work spots, burnt farms on the floodplain and walkers that leave by another road than the one of their building.
import { test } from "node:test";
import assert from "node:assert/strict";
import { releaseBuildingLinks } from "../js/sim/buildingLinks.js";
import { obeliskFindWork, obeliskBindings, obeliskResetWorkSpots, OBELISK_DONE, OBELISK_START } from "../js/sim/obeliskWork.js";
import { createMonumentRegistry } from "../js/sim/monumentRegistry.js";
import { clearBuildingRect } from "../js/sim/destruction.js";
import { destroyByFire } from "../js/sim/fire.js";
import { findHomeRoad } from "../js/sim/walkerTypes/homeRoad.js";
import { findRoadAccess } from "../js/sim/walkerSpawn.js";
import { findRoadWithin } from "../js/sim/walkerTypes/common.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const SIDE = 228;
const WATER = 4;
const ROAD = 64;
const FLOODPLAIN = 65536;
const CARPENTER = 79;

/** Builds empty city grids. */
function makeGrids() {
  const cells = SIDE * SIDE;
  return {
    terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), images: new Uint32Array(cells),
    footprints: new Uint8Array(cells), edges: new Uint8Array(cells), random: new Uint8Array(cells),
  };
}

test("clearing a demolished store leaves the orders to the store that took them over", () => {
  const orders = { buildingId: 2, inUse: 1 };
  const state = { storages: [null, orders], buildings: [null, { storageId: 1 }, { storageId: 1 }] };
  releaseBuildingLinks(state, 1);
  assert.equal(orders.inUse, 1);
  releaseBuildingLinks(state, 2);
  assert.equal(orders.inUse, 0);
});

test("the second of two obelisks placed together still has work after the first is done", () => {
  const obelisk = (progress) => ({
    state: BuildingState.InUse, buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: progress, roadAccessX: 1, roadAccessY: 2, gridOffset: 9,
  });
  const state = { buildings: [null, obelisk(OBELISK_DONE), obelisk(OBELISK_START)], walkers: [], city: { monumentBuildingIds: [1, 2, 0] } };
  state.monumentAnimation = createMonumentRegistry(state);
  obeliskResetWorkSpots(state, state.buildings[2]);
  for (const entry of obeliskBindings(state, state.buildings[2])) entry.spot.workRemaining = 0;
  const walker = { id: 1, type: CARPENTER };
  assert.equal(obeliskFindWork(state, walker), 2);
  assert.ok(obeliskBindings(state, state.buildings[2]).every((entry) => entry.spot.workRemaining > 0));
});

test("a ruin that is cleared in the flood keeps its floodplain tile", () => {
  const grids = makeGrids();
  const tile = 20 * SIDE + 20;
  grids.terrain[tile] = WATER | FLOODPLAIN;
  grids.buildingIds[tile] = 1;
  const state = { grids, gridStart: 0, mapWidth: SIDE, mapHeight: SIDE, buildings: [null, { buildingType: BuildingType.BurningRuin }] };
  clearBuildingRect(state, 1, 20, 20, 1, 1);
  assert.equal(grids.terrain[tile], WATER | FLOODPLAIN);
  assert.equal(grids.buildingIds[tile], 0);
});

test("a farm burnt on the floodplain leaves no ruins, one on dry land does", () => {
  for (const [ground, ruins] of [[FLOODPLAIN, 0], [0, 9]]) {
    const grids = makeGrids();
    const farm = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.GrainFarm, x: 10, y: 10, size: 3, gridOffset: 10 * SIDE + 10,
      houseSize: 0, housePopulation: 0 };
    const state = { grids, mapOrigin: 0, buildings: [null, farm] };
    let placed = 0;
    state.fireHooks = {
      placeRubble: () => { placed += 1; return 0; },
      squareOffset: (city, index, size) => [index % size, Math.trunc(index / size)],
    };
    for (let y = 10; y < 13; y++) for (let x = 10; x < 13; x++) grids.terrain[y * SIDE + x] = ground;
    destroyByFire(state, 1, 0);
    assert.equal(placed, ruins);
    assert.equal(farm.state === BuildingState.DeletedByGame, ground === FLOODPLAIN);
  }
});

test("a walker leaves and enters its home by the road access, not by another road two tiles away", () => {
  const grids = makeGrids();
  const home = { x: 10, y: 10, size: 2 };
  for (let x = 5; x < 16; x++) grids.terrain[8 * SIDE + x] = ROAD;
  for (let x = 5; x < 16; x++) grids.terrain[12 * SIDE + x] = ROAD;
  const state = { grids, mapOrigin: 0, buildings: [] };
  const access = findRoadAccess(grids, home, 0, state);
  assert.deepEqual(findHomeRoad(state, home), access ?? findRoadWithin(state, 10, 10, 2, 2));
  if (access) assert.equal(access.y, 12);
  assert.equal(findHomeRoad(state, null), null);
});
