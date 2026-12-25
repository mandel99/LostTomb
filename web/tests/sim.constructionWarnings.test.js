// Tests of the construction commit warnings (constructionWarnings.js) and the housing rectangle (housingConstruction.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { constructionWarnings, beginConstructionCommit } from "../js/sim/constructionWarnings.js";
import { buildHousingRectangle, commitHousing } from "../js/sim/housingConstruction.js";
import { enemyNearBuildingSite } from "../js/sim/enemyNearSite.js";
import { commitRoad } from "../js/sim/roadPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";

const SIDE = 228;

/**
 * Grids of an empty map.
 * @returns {Object} grids
 */
function emptyGrids() {
  const cells = SIDE * SIDE;
  return {
    terrain: new Uint32Array(cells), images: new Uint32Array(cells), buildingIds: new Uint16Array(cells),
    footprints: new Uint8Array(cells), edges: new Uint8Array(cells), walkerIds: new Uint16Array(cells),
    random: new Uint8Array(cells),
  };
}

/**
 * A city state with an open warning strip.
 * @param {Object} [extra] state fields
 * @returns {Object} the state
 */
function warningState(extra = {}) {
  const grids = emptyGrids();
  return {
    warningGate: { enabled: 1, constructionEnabled: 1, editorActive: 0 },
    city: { population: 100, treasury: 1000, resourcesStored: new Array(36).fill(0), tradeStatus: new Array(36).fill(0),
      militaryCounts: new Array(11).fill(0) },
    grids, mapOrigin: 0, gridStart: 0, mapWidth: SIDE, mapHeight: SIDE, buildingModels: {}, totalBuildings: [], activeBuildings: [],
    serviceTotals: [], serviceActives: [], empire: { objects: [] }, scenarioEvents: [], formations: [],
    buildings: Array.from({ length: 4000 }, (_, id) => ({ id, state: BuildingState.Unused })),
    allocation: { nextSerial: 1 }, highestBuildingId: 0, walkers: [],
    ...extra,
  };
}

/**
 * The warning ids on the strip.
 * @param {Object} state city state
 * @returns {number[]} the posted ids
 */
function posted(state) {
  return (state.cityWarnings ?? []).filter((slot) => slot.inUse).map((slot) => slot.warningId);
}

test("a brewery without barley asks for barley and a trade route, then for road access", () => {
  const state = warningState();
  beginConstructionCommit(state);
  constructionWarnings(state, BuildingType.Brewery, 50, 50, 2);
  assert.deepEqual(posted(state), [27, 31, 11]);
});

test("unfilled jobs warn first and keep the companion warnings quiet", () => {
  const state = warningState({ buildingModels: { [BuildingType.Granary]: { laborers: 12 } } });
  state.city.laborUnfilled = 10;
  beginConstructionCommit(state);
  constructionWarnings(state, BuildingType.Granary, 50, 50, 3);
  // The granary warning reads the posted flag, so only the workers and road access warnings remain.
  assert.deepEqual(posted(state), [17, 11]);
  const quiet = warningState();
  beginConstructionCommit(quiet);
  constructionWarnings(quiet, BuildingType.Granary, 50, 50, 3);
  assert.deepEqual(posted(quiet), [19, 11]);
});

test("a granary, a venue and a fort warn until the building they need works", () => {
  // The original reads the working count of the needed type: bazaars for a granary, the schools for the venues and
  // the recruiter for a fort. A building of the placed type, or a needed one without staff, changes nothing.
  const cases = [
    [BuildingType.Granary, BuildingType.Bazaar, 19],
    [BuildingType.Booth, BuildingType.JugglerSchool, 44],
    [BuildingType.Bandstand, BuildingType.Conservatory, 45],
    [BuildingType.Pavilion, BuildingType.DanceSchool, 46],
    [BuildingType.FortCharioteers, BuildingType.Recruiter, 42],
    [BuildingType.FortArchers, BuildingType.Recruiter, 42],
    [BuildingType.FortInfantry, BuildingType.Recruiter, 42],
  ];
  for (const [tool, needed, warning] of cases) {
    const missing = warningState();
    missing.totalBuildings[tool] = 3;
    missing.totalBuildings[needed] = 2;
    beginConstructionCommit(missing);
    constructionWarnings(missing, tool, 50, 50, 1);
    assert.equal(posted(missing)[0], warning, `tool ${tool} without a working building ${needed}`);
    const served = warningState();
    served.activeBuildings[needed] = 1;
    beginConstructionCommit(served);
    constructionWarnings(served, tool, 50, 50, 1);
    assert.ok(!posted(served).includes(warning), `tool ${tool} with a working building ${needed}`);
  }
});

test("a well needs groundwater and a temple warns of a running invasion without troops", () => {
  const well = warningState();
  beginConstructionCommit(well);
  constructionWarnings(well, BuildingType.Well, 50, 50, 1);
  assert.deepEqual(posted(well), [38]);
  well.grids.terrain[50 * SIDE + 50] = 128;
  well.cityWarnings = null;
  beginConstructionCommit(well);
  constructionWarnings(well, BuildingType.Well, 50, 50, 1);
  assert.deepEqual(posted(well), []);

  const temple = warningState({
    year: 0, month: 1, scenario: { startYear: 0 },
    scenarioEvents: [{ type: 2, flags: 0, yearRuntimeValue: 0, month: 0, monthsInitial: 5 }],
  });
  beginConstructionCommit(temple);
  constructionWarnings(temple, BuildingType.TempleOsiris, 50, 50, 2);
  assert.deepEqual(posted(temple), [104, 11]);
  assert.equal(temple.currentEventIndex, 0);
});

test("housing plots skip floodplain and walkers, and a plot far from a road is reported", () => {
  const state = warningState();
  state.grids.terrain[10 * SIDE + 11] = 65536;
  state.grids.walkerIds[10 * SIDE + 12] = 3;
  const result = buildHousingRectangle(state.grids, state, null, 13, 10, 10, 10);
  assert.equal(result.placed, 2);
  assert.notEqual(state.grids.buildingIds[10 * SIDE + 10], 0);
  assert.notEqual(state.grids.buildingIds[10 * SIDE + 13], 0);
  assert.equal(state.grids.buildingIds[10 * SIDE + 11], 0);
  const hut = state.buildings[state.grids.buildingIds[10 * SIDE + 10]];
  assert.equal(hut.buildingType, BuildingType.HouseCrudeHut);
  assert.equal(hut.state, BuildingState.Created);
  assert.equal(state.grids.terrain[10 * SIDE + 10] & 8, 8);
  assert.deepEqual(posted(state), [62]);
});

test("the housing commit charges each plot and refuses near enemies or without credit", () => {
  const state = warningState();
  state.grids.terrain[20 * SIDE + 22] = 64;
  const models = { [BuildingType.HouseCrudeHut]: { cost: 5 } };
  const result = commitHousing(state.grids, state, null, 20, 20, 21, 20, models);
  assert.equal(result.placed, 2);
  assert.equal(result.cost, 10);
  assert.equal(state.city.treasury, 990);
  assert.deepEqual(posted(state), []);

  const enemy = warningState({ walkers: [null, { state: WalkerState.Alive, type: 43, x: 30, y: 30 }] });
  assert.equal(enemyNearBuildingSite(enemy, 40, 40, 41, 41), true);
  assert.equal(commitHousing(enemy.grids, enemy, null, 40, 40, 41, 41, models).placed, 0);
  assert.deepEqual(posted(enemy), [50]);

  const broke = warningState();
  broke.city.treasury = -5000;
  assert.equal(commitHousing(broke.grids, broke, null, 40, 40, 41, 41, models).placed, 0);
  assert.deepEqual(posted(broke), [3]);
});

test("a road commit charges only new road tiles and refuses without credit or near enemies", () => {
  const state = warningState();
  state.grids.citizenRouting = new Int8Array(SIDE * SIDE).fill(4);
  state.grids.terrain[40 * SIDE + 41] = 64;
  state.grids.footprints[40 * SIDE + 40] = 16;
  const models = { [BuildingType.Road]: { cost: 2 } };
  const result = commitRoad(state.grids, state, null, { x: 40, y: 40 }, { x: 42, y: 40 }, models);
  assert.equal(result.laid, 2);
  assert.equal(result.cost, 4);
  assert.equal(state.city.treasury, 996);
  assert.equal(state.grids.footprints[40 * SIDE + 40], 0);

  const enemy = warningState({ walkers: [null, { state: WalkerState.Alive, type: 43, x: 30, y: 30 }] });
  assert.equal(commitRoad(enemy.grids, enemy, null, { x: 40, y: 40 }, { x: 42, y: 40 }, models), null);
  assert.deepEqual(posted(enemy), [50]);

  const broke = warningState();
  broke.city.treasury = -5000;
  assert.equal(commitRoad(broke.grids, broke, null, { x: 40, y: 40 }, { x: 42, y: 40 }, models), null);
  assert.deepEqual(posted(broke), [3]);
});
