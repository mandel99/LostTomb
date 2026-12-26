/** Tests of the water lift port (sim/waterLifts.js): intake, placement orientation and the lift-to-canal irrigation chain. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  determineWaterOrientation, liftHasIntake, stepWaterLifts,
} from "../js/sim/waterLifts.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { listBuildings, listedBuildingIds } from "../js/sim/buildingList.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const WATER = 4;
const CANAL = 256;
const IRRIGATED = 2 ** 24;
const CANAL_BASE = 1000;
const WET_CANAL = CANAL_BASE;
const DRY_CANAL = CANAL_BASE + 48;
const NO_FLOOD = () => null;

/**
 * Builds a synthetic city with the grids of a map of the full grid size.
 * @returns {Object} city state with grids, buildings and map size
 */
function makeState() {
  return {
    mapOrigin: 0,
    mapWidth: MAP_SIDE,
    mapHeight: MAP_SIDE,
    buildings: [],
    grids: {
      terrain: new Uint32Array(CELLS),
      images: new Uint32Array(CELLS),
      buildingIds: new Uint16Array(CELLS),
      footprints: new Uint8Array(CELLS),
      imageBases: { canal: CANAL_BASE },
    },
  };
}

/**
 * Places a water lift record at a map tile with the given orientation and workers.
 * @param {Object} state city state
 * @param {number} x map x
 * @param {number} y map y
 * @param {number} orientation lift orientation 0..3
 * @param {number} workers workers of the lift
 * @returns {number} the building id
 */
function addLift(state, x, y, orientation, workers) {
  const id = Math.max(1, state.buildings.length);
  state.buildings[id] = {
    state: BuildingState.InUse, buildingType: BuildingType.WaterLift, x, y,
    gridOffset: y * MAP_SIDE + x, orientation, numWorkers: workers, waterAccessState: 0,
  };
  return id;
}

test("a water lift has an intake when its front or back tile is water", () => {
  const terrain = new Uint32Array(CELLS);
  const tile = 10 * MAP_SIDE + 10;
  const lift = { gridOffset: tile, orientation: 0 };
  assert.equal(liftHasIntake(terrain, lift), false);
  terrain[tile - MAP_SIDE] = WATER;
  assert.equal(liftHasIntake(terrain, lift), true);
  terrain[tile - MAP_SIDE] = 0;
  terrain[tile - MAP_SIDE + 1] = WATER;
  assert.equal(liftHasIntake(terrain, lift), true, "the back intake of orientation 0 is the tile above and to the right");
});

test("a water placement finds the orientation whose water edge fits the footprint", () => {
  const terrain = new Uint32Array(CELLS);
  const base = 10 * MAP_SIDE + 10;
  for (let dy = -1; dy <= 0; dy++) {
    for (let dx = -1; dx <= 2; dx++) terrain[base + dy * MAP_SIDE + dx] = WATER;
  }
  const bounds = { x: 10, y: 10, width: MAP_SIDE, height: MAP_SIDE };
  assert.equal(determineWaterOrientation(terrain, base, bounds, NO_FLOOD, 0), 0);
  assert.equal(determineWaterOrientation(terrain, base, bounds, NO_FLOOD, 2), 3, "a quarter turn of the view shifts the result");
  assert.equal(determineWaterOrientation(terrain, base, { ...bounds, x: MAP_SIDE - 1 }, NO_FLOOD, 0), -1, "footprints beyond the map fail");
});

test("a lift with an intake and workers irrigates the canal at its front and marks its square", () => {
  const state = makeState();
  const { terrain, images } = state.grids;
  const tile = 10 * MAP_SIDE + 10;
  terrain[tile - MAP_SIDE] = WATER;
  const canal = tile + 2 * MAP_SIDE;
  terrain[canal] = CANAL;
  images[canal] = WET_CANAL;
  const lift = addLift(state, 10, 10, 0, 2);
  stepWaterLifts(state);
  assert.equal(state.buildings[lift].waterAccessState, 1);
  assert.equal(images[canal], WET_CANAL, "a canal that the lift reaches is wet again after the reset");
  assert.notEqual(terrain[tile] & IRRIGATED, 0, "the centre of the lift square is irrigated");
  assert.notEqual(terrain[8 * MAP_SIDE + 8] & IRRIGATED, 0, "the square reaches two tiles beyond the centre");
  assert.equal(terrain[7 * MAP_SIDE + 7] & IRRIGATED, 0, "the square stops two tiles beyond the 2x2 footprint");
});

test("a lift without an intake or without workers leaves the canal dry", () => {
  const state = makeState();
  const { terrain, images } = state.grids;
  const tile = 10 * MAP_SIDE + 10;
  const canal = tile + 2 * MAP_SIDE;
  terrain[canal] = CANAL;
  images[canal] = WET_CANAL;
  const lift = addLift(state, 10, 10, 0, 2);
  stepWaterLifts(state);
  assert.equal(state.buildings[lift].waterAccessState, 0);
  assert.equal(images[canal], DRY_CANAL, "no intake: the reset dries the canal and no walk wets it");
  assert.equal(terrain[tile] & IRRIGATED, 0);

  state.buildings[lift].numWorkers = 0;
  terrain[tile - MAP_SIDE] = WATER;
  images[canal] = WET_CANAL;
  stepWaterLifts(state);
  assert.equal(state.buildings[lift].waterAccessState, 2, "an intake without workers keeps the source state");
  assert.equal(images[canal], DRY_CANAL, "without workers the lift does not walk the canal, so the reset leaves it dry");
  assert.equal(terrain[tile] & IRRIGATED, 0);
});

test("the flood lists refill the canals reached by a flood and mark the lifts beside them", () => {
  const state = makeState();
  const canal = 5 * MAP_SIDE + 5;
  state.grids.terrain[canal] = CANAL;
  state.grids.images[canal] = WET_CANAL;
  const lift = addLift(state, 6, 5, 0, 0);
  state.buildings[lift].waterAccessState = 0;
  state.grids.buildingIds[canal + 1] = lift;
  state.grids.terrain[canal + 1] = 0;
  state.flood = { currentList: 0, lists: Array.from({ length: 30 }, () => ({ tiles: [], recedePasses: 0 })) };
  stepWaterLifts(state);
  assert.equal(state.grids.images[canal], DRY_CANAL, "a canal without a flood or water dries");
  state.flood.lists[0].tiles.push({ gridOffset: canal });
  stepWaterLifts(state);
  assert.equal(state.grids.images[canal], WET_CANAL, "a flood list tile on a canal refills it");
  assert.equal(state.buildings[lift].waterAccessState, 2, "the lift beside the flooded canal gets water access");
});

test("a lift fed by the canal of a later lift starts in the next pass, and the last flood list feeds canals without a flood", () => {
  const state = makeState();
  const { terrain, buildingIds } = state.grids;
  // Lift 1 stands on the canal of lift 2; the lifts are visited in id order.
  const canal = 12 * MAP_SIDE + 10;
  terrain[canal] = CANAL;
  terrain[canal + MAP_SIDE] = CANAL;
  const first = addLift(state, 10, 14, 0, 2);
  const second = addLift(state, 10, 10, 0, 2);
  buildingIds[canal + 2 * MAP_SIDE] = first;
  terrain[10 * MAP_SIDE + 10 - MAP_SIDE] = WATER;
  stepWaterLifts(state);
  assert.equal(state.buildings[second].waterAccessState, 1);
  assert.equal(state.buildings[first].waterAccessState, 1, "the chained lift runs");
  assert.notEqual(terrain[17 * MAP_SIDE + 13] & IRRIGATED, 0, "the chained lift irrigates its square");
  state.sweepCountdown = 5;
  stepWaterLifts(state);
  assert.equal(state.buildings[second].waterAccessState, 0, "no lift draws water during the river of blood");

  const bank = 30 * MAP_SIDE + 30;
  terrain[bank] = CANAL;
  state.grids.images[bank] = DRY_CANAL;
  state.flood = { currentList: 30, lists: Array.from({ length: 30 }, () => ({ tiles: [], recedePasses: 0 })) };
  state.flood.lists[29].tiles.push({ gridOffset: bank });
  stepWaterLifts(state);
  assert.equal(state.grids.images[bank], WET_CANAL);
});

test("wells get their water access in the lift pass", () => {
  const state = makeState();
  state.buildings[1] = { state: BuildingState.InUse, buildingType: BuildingType.Well, x: 5, y: 5, waterAccessState: 0 };
  stepWaterLifts(state);
  assert.equal(state.buildings[1].waterAccessState, 1);
});

test("the canal walk reads the canal water bytes as its visited flags: a canal tile under the flood is neither marked nor entered", () => {
  const state = makeState();
  const { terrain, images } = state.grids;
  state.grids.canalWater = new Uint8Array(CELLS);
  const start = 20 * MAP_SIDE + 20;
  const flooded = start + 1;
  const below = start + MAP_SIDE;
  const end = below + MAP_SIDE;
  for (const tile of [start, below, end]) {
    terrain[tile] = CANAL;
    images[tile] = DRY_CANAL;
  }
  // The reset clears the byte of a dry canal tile only, so the canal tile under the flood keeps the byte it had.
  terrain[flooded] = CANAL | WATER;
  state.grids.canalWater[flooded] = 6;
  state.flood = { currentList: 0, lists: Array.from({ length: 30 }, () => ({ tiles: [], recedePasses: 0 })) };
  state.flood.lists[0].tiles.push({ gridOffset: start });
  stepWaterLifts(state);
  assert.deepEqual([images[start], images[below], images[end]], [WET_CANAL, WET_CANAL, WET_CANAL], "the walk goes on past the flooded tile");
  assert.equal(state.grids.canalWater[flooded], 6, "the flooded canal tile keeps its byte");
  assert.equal(terrain[20 * MAP_SIDE + 23] & IRRIGATED, 0, "the square around the flooded canal tile is not marked");
  assert.notEqual(terrain[22 * MAP_SIDE + 22] & IRRIGATED, 0, "the square around a walked canal tile is marked");
});

test("the lift pass lists the lifts in the building list of the city and clears what the list held", () => {
  const state = makeState();
  // What the house rebuild of the day left in the shared list.
  listBuildings(state, [40, 41, 42]);
  const first = addLift(state, 10, 10, 0, 2);
  const second = addLift(state, 20, 20, 0, 0);
  stepWaterLifts(state);
  assert.deepEqual([...listedBuildingIds(state)], [first, second]);
  assert.deepEqual([...state.buildingListIds.subarray(0, 4)], [first, second, 0, 0]);
});

test("a lift is redrawn only when its water access moves", () => {
  const state = makeState();
  const { grids } = state;
  grids.waterLiftBases = { primary: [100, 200, 300, 400], alternate: [500, 600, 700, 800] };
  const tile = 10 * MAP_SIDE + 10;
  const lift = addLift(state, 10, 10, 0, 0);
  grids.images[tile] = 7;
  stepWaterLifts(state);
  assert.equal(grids.images[tile], 7, "a lift that stays dry keeps its picture");
  grids.terrain[tile - MAP_SIDE] = WATER;
  stepWaterLifts(state);
  assert.equal(state.buildings[lift].waterAccessState, 2);
  assert.equal(grids.images[tile], 100);
});
