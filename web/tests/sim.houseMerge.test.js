/** Tests of the house merge rule (native HouseTryMerge, building/HouseMerge.c) in sim/houseEvolve.js. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { evolveHouses } from "../js/sim/houseEvolve.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const GOODS_SLOTS = 12;
const TERRAIN_BUILDING = 8;
const UNIT = 1;
const POP_A = 2;
const POP_B = 3;

/** @returns {Object} empty construction grids of the city size */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random: new Uint8Array(CELLS),
  };
}

/** @returns {Object[]} house models for the 30 levels, devolve at 0 and evolve at 10 */
function models() {
  const row = () => ({
    devolveDesirability: 0, evolveDesirability: 10, entertainment: 0, water: 0, religion: 0, education: 0,
    dentist: 0, courthouse: 0, health: 0, foodTypes: 0, pottery: 0, linen: 0, jewelry: 0, beer: 0,
  });
  return Array.from({ length: 30 }, row);
}

/**
 * A one-tile house record with named fields.
 * @param {number} id record index
 * @param {number} type house BuildingType
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {number} population house population
 * @returns {Object} the record
 */
function house(id, type, x, y, population) {
  return {
    id, state: BuildingState.InUse, player: 0, size: UNIT, houseSize: UNIT, x, y, gridOffset: gridIndex(x, y),
    buildingType: type, subtype: type - BuildingType.HouseCrudeHut, housePopulation: population,
    houseDesirability: 15, houseInventory: Array.from({ length: GOODS_SLOTS }, () => 0), houseDevolveDelay: 0,
    houseIsMerged: 0, houseEntertainment: 0, houseEducationLevel: 0, houseGodCount: 0, houseHealthLevel: 0,
    houseFoodVariety: 0, housePottery: 0, houseLinen: 0, houseJewelry: 0, houseBeer: 0, waterAccessState: 1,
  };
}

/**
 * Paints the one-tile footprints of the records on the grids.
 * @param {Object} grids construction grids
 * @param {Object[]} records house records
 * @returns {void}
 */
function paintAll(grids, records) {
  for (const r of records) {
    const index = gridIndex(r.x, r.y);
    grids.buildingIds[index] = r.id;
    grids.terrain[index] |= TERRAIN_BUILDING;
  }
}

/**
 * City state with the given records (index 0 is the unused slot).
 * @param {Object[]} records house records with ids
 * @returns {Object} state with buildings, city and highest id
 */
function stateOf(records) {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (const r of records) buildings[r.id] = r;
  return { buildings, city: { treasury: 0, luxuryKindsAvailable: 2 }, highestBuildingId: records.length, onEvent: null };
}

test("a square of four crude huts with a different level neighbour does not merge", () => {
  const grids = emptyGrids();
  const records = [
    house(1, BuildingType.HouseCrudeHut, 40, 40, POP_A),
    house(2, BuildingType.HouseCrudeHut, 41, 40, POP_B),
    house(3, BuildingType.HouseCrudeHut, 40, 41, POP_B),
    house(4, BuildingType.HouseSturdyHut, 41, 41, POP_B),
  ];
  paintAll(grids, records);
  evolveHouses(stateOf(records), { grids, houseModels: models() });
  assert.equal(records[0].houseIsMerged, 0);
  assert.equal(records[0].size, UNIT);
  assert.equal(records[0].housePopulation, POP_A);
});

test("a merged house is not merged again and its neighbours keep their own records", () => {
  const grids = emptyGrids();
  const records = [
    house(1, BuildingType.HouseCrudeHut, 40, 40, POP_A),
    house(2, BuildingType.HouseCrudeHut, 41, 40, POP_B),
    house(3, BuildingType.HouseCrudeHut, 40, 41, POP_B),
    house(4, BuildingType.HouseCrudeHut, 41, 41, POP_B),
  ];
  paintAll(grids, records);
  const state = stateOf(records);
  evolveHouses(state, { grids, houseModels: models() });
  const absorbed = POP_A + 3 * POP_B;
  assert.equal(records[0].housePopulation, absorbed);
  evolveHouses(state, { grids, houseModels: models() });
  assert.equal(records[0].housePopulation, absorbed);
  assert.equal(records[0].houseIsMerged, 1);
  assert.equal(records[1].state, BuildingState.DeletedByGame);
});

test("the tiles of a merged house hold their place in it, so that a turned view finds its drawn corner", () => {
  const grids = emptyGrids();
  const records = [
    house(1, BuildingType.HouseCrudeHut, 100, 100, POP_A),
    house(2, BuildingType.HouseCrudeHut, 101, 100, POP_B),
    house(3, BuildingType.HouseCrudeHut, 100, 101, POP_B),
    house(4, BuildingType.HouseCrudeHut, 101, 101, POP_B),
  ];
  paintAll(grids, records);
  evolveHouses(stateOf(records), { grids, houseModels: models() });
  assert.equal(records[0].houseIsMerged, 1);
  const edges = records.map((record) => grids.edges[gridIndex(record.x, record.y)]);
  assert.deepEqual(edges.map((edge) => edge % 64), [0, 1, 8, 9]);
  assert.deepEqual(edges.map((edge) => edge >= 64), [false, false, true, false]);
});
