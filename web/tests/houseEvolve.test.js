/** Tests of the house evolution port (sim/houseEvolve.js) on synthetic grids and house records. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  calculateHouseCulture, changeHouseToVacantLots, changeHouseType, consumeHouseGoods, decayHouseCulture, evolveHouses,
  houseRequirementsMet, toInt8, updateBuildingDesirability,
} from "../js/sim/houseEvolve.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { registerFerryLinkUpdate } from "../js/sim/routingGrids.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const GOODS_SLOTS = 12;
const TERRAIN_BUILDING = 8;
const PER_ORIGIN_TILES = 1;
const BASE_ENTERTAINMENT = 1;
const CRUDE_LEVEL = 0;
const DEVOLVE_TICKS = 3;
const MERGE_POPULATION = 2;
const MERGE_NEIGHBOUR_POPULATION = 3;
const BEER_QUANTITY = 4;
const BEER_STOCK = 5;
const VENUE_EQUAL = 5;
const VENUE_COUNT = 5;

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

/**
 * A house model row with the given thresholds and zero requirements.
 * @param {number} devolve desirability at or below which a house devolves
 * @param {number} evolve desirability at which a house evolves
 * @returns {Object} the model entry
 */
function houseModel(devolve, evolve) {
  return {
    devolveDesirability: devolve, evolveDesirability: evolve, entertainment: 0, water: 0, religion: 0,
    education: 0, dentist: 0, courthouse: 0, health: 0, foodTypes: 0, pottery: 0, linen: 0, jewelry: 0, beer: 0,
  };
}

/** @returns {Object[]} house models for the 30 levels, devolve at 0 and evolve at 10 */
function models() {
  return Array.from({ length: 30 }, () => houseModel(0, 10));
}

/**
 * A house record with named fields.
 * @param {number} id record index
 * @param {number} type house BuildingType
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {Object} [extra] fields to override
 * @returns {Object} the record
 */
function house(id, type, x, y, extra = {}) {
  return {
    id, state: BuildingState.InUse, player: 0, size: PER_ORIGIN_TILES, houseSize: PER_ORIGIN_TILES, x, y,
    gridOffset: gridIndex(x, y), buildingType: type, subtype: type - BuildingType.HouseCrudeHut,
    housePopulation: 0, houseDesirability: 15, houseInventory: Array.from({ length: GOODS_SLOTS }, () => 0),
    houseDevolveDelay: 0, houseIsMerged: 0, houseEntertainment: 0, houseEducationLevel: 0, houseGodCount: 0,
    houseHealthLevel: 0, houseFoodVariety: 0, housePottery: 0, houseLinen: 0, houseJewelry: 0, houseBeer: 0,
    waterAccessState: 1, ...extra,
  };
}

/**
 * Paints a building's footprint on the grids (id, terrain bit) as placement does.
 * @param {Object} grids construction grids
 * @param {number} id record index
 * @param {number} x corner column
 * @param {number} y corner row
 * @param {number} size side in tiles
 * @returns {void}
 */
function paint(grids, id, x, y, size) {
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      grids.buildingIds[index] = id;
      grids.terrain[index] |= TERRAIN_BUILDING;
    }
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

test("toInt8 wraps values to the signed byte range", () => {
  assert.equal(toInt8(127), 127);
  assert.equal(toInt8(128), -128);
  assert.equal(toInt8(200), -56);
  assert.equal(toInt8(-1), -1);
});

test("houseRequirementsMet fails on missing water and passes once water is reached", () => {
  const ctx = { models: models(), luxuryKinds: 2 };
  ctx.models[CRUDE_LEVEL].water = 2;
  const dry = house(1, BuildingType.HouseCrudeHut, 10, 10, { waterAccessState: 0 });
  assert.equal(houseRequirementsMet(ctx, dry, false), false);
  const watered = { ...dry, waterAccessState: 1 };
  assert.equal(houseRequirementsMet(ctx, watered, false), true);
});

test("a crude hut with population and enough desirability evolves to a sturdy hut", () => {
  const grids = emptyGrids();
  const record = house(1, BuildingType.HouseCrudeHut, 20, 20, { housePopulation: 3 });
  paint(grids, 1, 20, 20, 1);
  const state = stateOf([record]);
  const result = evolveHouses(state, { grids, houseModels: models() });
  assert.equal(record.buildingType, BuildingType.HouseSturdyHut);
  assert.equal(result.changes, 1);
});

test("an empty crude hut does not evolve", () => {
  const grids = emptyGrids();
  const record = house(1, BuildingType.HouseCrudeHut, 20, 20, { housePopulation: 0 });
  paint(grids, 1, 20, 20, 1);
  evolveHouses(stateOf([record]), { grids, houseModels: models() });
  assert.equal(record.buildingType, BuildingType.HouseCrudeHut);
});

test("a house below the devolve threshold devolves after the delay counter fires", () => {
  const grids = emptyGrids();
  const record = house(1, BuildingType.HouseMeagerShanty, 20, 20, { houseDesirability: 0, housePopulation: 1 });
  paint(grids, 1, 20, 20, 1);
  const state = stateOf([record]);
  const levels = models();
  levels.forEach((m) => { m.devolveDesirability = 5; });
  for (let tick = 1; tick < DEVOLVE_TICKS; tick++) {
    evolveHouses(state, { grids, houseModels: levels });
    assert.equal(record.buildingType, BuildingType.HouseMeagerShanty, `tick ${tick}`);
  }
  evolveHouses(state, { grids, houseModels: levels });
  assert.equal(record.buildingType, BuildingType.HouseSturdyHut);
});

test("frozen houses keep their type and skip the evolve rules", () => {
  const grids = emptyGrids();
  const record = house(1, BuildingType.HouseCrudeHut, 20, 20, { housePopulation: 3 });
  paint(grids, 1, 20, 20, 1);
  evolveHouses(stateOf([record]), { grids, houseModels: models(), housesFrozen: true });
  assert.equal(record.buildingType, BuildingType.HouseCrudeHut);
});

test("four unmerged houses of one level merge into a 2x2 house and absorb the others", () => {
  const grids = emptyGrids();
  const records = [
    house(1, BuildingType.HouseCrudeHut, 40, 40, { housePopulation: MERGE_POPULATION }),
    house(2, BuildingType.HouseCrudeHut, 41, 40, { housePopulation: MERGE_NEIGHBOUR_POPULATION }),
    house(3, BuildingType.HouseCrudeHut, 40, 41, { housePopulation: MERGE_NEIGHBOUR_POPULATION }),
    house(4, BuildingType.HouseCrudeHut, 41, 41, { housePopulation: MERGE_NEIGHBOUR_POPULATION }),
  ];
  records.forEach((r) => paint(grids, r.id, r.x, r.y, 1));
  const state = stateOf(records);
  evolveHouses(state, { grids, houseModels: models() });
  assert.equal(records[0].houseIsMerged, 1);
  assert.equal(records[0].size, 2);
  assert.equal(records[0].housePopulation, MERGE_POPULATION + 3 * MERGE_NEIGHBOUR_POPULATION);
  for (const r of records.slice(1)) assert.equal(r.state, BuildingState.DeletedByGame);
});

test("culture access decays by one step and stops at one", () => {
  const b = house(1, BuildingType.HouseCrudeHut, 5, 5, { houseBoothAccess: 1, houseSchoolAccess: 3, houseGodAccess: [2, 0, 0, 0, 0] });
  decayHouseCulture(stateOf([b]));
  assert.equal(b.houseBoothAccess, 0);
  assert.equal(b.houseSchoolAccess, 2);
  assert.equal(b.houseGodAccess[0], 1);
});

test("culture computes the base entertainment from venue coverage and the access bonuses", () => {
  const b = house(1, BuildingType.HouseCrudeHut, 5, 5, {
    houseBoothAccess: 1, houseSchoolAccess: 1, houseLibraryAccess: 1, houseGodAccess: [1, 0, 0, 0, 0],
    housePhysicianAccess: 1,
  });
  calculateHouseCulture(stateOf([b]), Array.from({ length: VENUE_COUNT }, () => VENUE_EQUAL));
  assert.equal(b.houseEntertainment, BASE_ENTERTAINMENT + 10);
  assert.equal(b.houseEducationLevel, 2);
  assert.equal(b.houseGodCount, 1);
  assert.equal(b.houseHealthLevel, 1);
});

test("desirability reads the tile, then the elevation step on the tile value (native shared byte)", () => {
  const b = house(1, BuildingType.HouseCrudeHut, 7, 7, { houseDesirability: 5 });
  const desirability = new Array(CELLS).fill(0);
  const elevation = new Array(CELLS).fill(0);
  desirability[b.gridOffset] = 20;
  elevation[b.gridOffset] = 2;
  updateBuildingDesirability(stateOf([b]), { desirability, elevation });
  assert.equal(b.houseDesirability, 20 + 12);
});

test("goods consumption takes the daily share from the house stock", () => {
  const levels = models();
  levels[CRUDE_LEVEL].beer = BEER_QUANTITY;
  const b = house(1, BuildingType.HouseCrudeHut, 5, 5, { houseBeer: BEER_STOCK });
  consumeHouseGoods(stateOf([b]), 1, 0, levels);
  assert.equal(b.houseBeer, BEER_STOCK - 1);
});

test("the house tick consumes goods on days 0 and 7 of the month only", () => {
  const levels = models();
  levels[CRUDE_LEVEL].beer = 4;
  for (const [day, left] of [[0, 19], [1, 20], [6, 20], [7, 19], [8, 20], [15, 20]]) {
    const grids = emptyGrids();
    const record = house(1, BuildingType.HouseCrudeHut, 20, 20, { housePopulation: 0, houseBeer: 20 });
    paint(grids, 1, 20, 20, 1);
    const state = stateOf([record]);
    state.day = day;
    evolveHouses(state, { grids, houseModels: levels });
    assert.equal(record.houseBeer, left, `day ${day}`);
  }
});

test("a one-tile house expands to a 2x2 square at the first direction that fits, from the square origin", () => {
  const grids = emptyGrids();
  const record = house(1, BuildingType.HouseSpaciousApartment, 40, 40, { housePopulation: 3 });
  paint(grids, 1, 40, 40, 1);
  grids.terrain[gridIndex(41, 41)] |= TERRAIN_BUILDING;
  evolveHouses(stateOf([record]), { grids, houseModels: models() });
  assert.equal(record.buildingType, BuildingType.HouseCommonResidence);
  assert.equal(record.size, 2);
  assert.equal(record.x, 39);
  assert.equal(record.y, 39);
});

test("a house holding a food resource counts it for the food requirement", () => {
  const record = house(1, BuildingType.HouseCrudeHut, 10, 10, { houseInventory: Array.from({ length: GOODS_SLOTS }, () => 0) });
  const ctx = { models: models(), luxuryKinds: 2, foods: [ResourceId.Pottery] };
  ctx.models[CRUDE_LEVEL].foodTypes = 1;
  assert.equal(houseRequirementsMet(ctx, record, false), false);
  record.houseInventory[9] = 1;
  assert.equal(houseRequirementsMet(ctx, record, false), true);
});

test("a merged house that empties splits into four vacant lots and an immigrant turns a lot into a crude hut", () => {
  const grids = emptyGrids();
  const merged = house(1, BuildingType.HouseSturdyHut, 10, 10, { size: 2, houseSize: 2, houseIsMerged: 1 });
  for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) {
    grids.buildingIds[gridIndex(10 + dx, 10 + dy)] = 1;
    grids.terrain[gridIndex(10 + dx, 10 + dy)] = TERRAIN_BUILDING;
  }
  const state = { buildings: [null, merged], grids, highestBuildingId: 1, gridStart: 0, houseModels: models(), city: { healthRating: 50 } };
  changeHouseToVacantLots(state, 1);
  assert.equal(merged.buildingType, BuildingType.HouseCrudeHut);
  assert.equal(merged.size, 1);
  assert.equal(merged.houseIsMerged, 0);
  const ids = [[1, 0], [0, 1], [1, 1]].map(([dx, dy]) => grids.buildingIds[gridIndex(10 + dx, 10 + dy)]);
  assert.ok(ids.every((id) => id > 1 && state.buildings[id].buildingType === BuildingType.HouseCrudeHut));
  changeHouseType(state, 1, BuildingType.HouseCrudeHut);
  assert.equal(merged.subtype, 0);
});

test("a 3x3 house that shrinks refreshes the ferry links with its routing rectangle", () => {
  const grids = emptyGrids();
  const type = BuildingType.HouseCommonManor;
  const record = house(1, type, 20, 20, { size: 3, houseSize: 3, houseDesirability: 0, housePopulation: 12 });
  paint(grids, 1, 20, 20, 3);
  const state = stateOf([record]);
  const levels = models();
  levels.forEach((m) => { m.devolveDesirability = 5; });
  let updates = 0;
  registerFerryLinkUpdate(() => { updates += 1; });
  for (let tick = 1; tick <= DEVOLVE_TICKS; tick++) evolveHouses(state, { grids, houseModels: levels });
  registerFerryLinkUpdate(null);
  assert.equal(record.buildingType, BuildingType.HouseFancyResidence);
  assert.equal(record.size, 2);
  assert.ok(updates > 0);
});

test("a house above the recorded highest id is evolved as well (the native pass visits every record)", () => {
  const grids = emptyGrids();
  const record = house(3, BuildingType.HouseCrudeHut, 20, 20, { housePopulation: 3 });
  paint(grids, 3, 20, 20, 1);
  const state = stateOf([record]);
  state.buildings[1] = { id: 1, state: BuildingState.Unused };
  state.buildings[2] = { id: 2, state: BuildingState.Unused };
  state.highestBuildingId = 1;
  evolveHouses(state, { grids, houseModels: models() });
  assert.equal(record.buildingType, BuildingType.HouseSturdyHut);
});
