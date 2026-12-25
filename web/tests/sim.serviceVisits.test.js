/** Tests of the service visit grid: the packed counts, the visit at a tile end and the crossing choice of roamers. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { serviceVisitGet, serviceVisitIncrement, decayPackedVisits, decayServiceVisits, SERVICE_VISIT_DECAY_DAYS } from "../js/sim/serviceDecay.js";
import { diamondRows } from "../js/sim/surfaceBounds.js";
import { provideServiceVisit } from "../js/sim/serviceProvision.js";
import { chooseRoamDirection } from "../js/sim/walkers.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const SIDE = 228;
const ROAD = 64;
const BUILDING = 8;

test("a visit counts up to seven and the native clear mask wipes the upper half", () => {
  const grid = new Uint32Array(4);
  for (let i = 0; i < 9; i += 1) serviceVisitIncrement(grid, 2, 1);
  assert.equal(serviceVisitGet(grid, 2, 1), 7);
  grid[2] = 7 << 21;
  serviceVisitIncrement(grid, 0, 2);
  assert.equal(grid[2], 1);
  assert.equal(decayPackedVisits(3 << 6), 2 << 6);
});

test("a walker visit counts its channel on its tile and a scribe visits nothing", () => {
  const visits = new Uint32Array(SIDE * SIDE);
  const state = { buildings: [null], grids: { serviceVisits: visits } };
  provideServiceVisit(state, { type: 10, x: 5, y: 5, gridOffset: 500, buildingId: 0 });
  assert.equal(serviceVisitGet(visits, 1, 500), 1);
  provideServiceVisit(state, { type: 40, x: 5, y: 5, gridOffset: 600, buildingId: 0 });
  assert.equal(visits[600], 0);
});

/**
 * Builds a crossing of four roads around the tile at (10, 10).
 * @returns {{terrain: Uint32Array, buildingIds: Uint16Array, serviceVisits: Uint32Array, random: Uint8Array}} grids
 */
function crossing() {
  const terrain = new Uint32Array(SIDE * SIDE);
  const center = 10 * SIDE + 10;
  for (const delta of [0, -SIDE, 1, SIDE, -1]) terrain[center + delta] = ROAD;
  return { terrain, buildingIds: new Uint16Array(SIDE * SIDE), serviceVisits: new Uint32Array(SIDE * SIDE), random: new Uint8Array(SIDE * SIDE) };
}

test("a roamer at a crossing takes the road with the fewest visits of its channel", () => {
  const grids = crossing();
  const center = 10 * SIDE + 10;
  for (const delta of [-SIDE, 1, -1]) serviceVisitIncrement(grids.serviceVisits, 1, center + delta);
  const walker = { type: 10, gridOffset: center, direction: 0, previousDirection: 0, roamRandomCounter: 0, roamTicksUntilTurn: 5, roamTurnDirection: 2 };
  assert.equal(chooseRoamDirection(walker, grids, { buildings: [] }), 4);
});

test("a gatehouse on a road blocks a roamer", () => {
  const grids = crossing();
  const center = 10 * SIDE + 10;
  grids.terrain[center + SIDE] |= BUILDING;
  grids.terrain[center - 1] = 0;
  grids.terrain[center + 1] = 0;
  grids.buildingIds[center + SIDE] = 1;
  const walker = { type: 10, gridOffset: center, direction: 4, previousDirection: 4, roamRandomCounter: 0, roamTicksUntilTurn: 5, roamTurnDirection: 2 };
  const state = { buildings: [null, { buildingType: BuildingType.Gatehouse }] };
  assert.equal(chooseRoamDirection(walker, grids, state), 0);
});

test("a fireman lowers the fire risk and an architect the damage risk of nearby buildings and walls", () => {
  const ids = new Uint16Array(SIDE * SIDE);
  const terrain = new Uint32Array(SIDE * SIDE);
  const heat = new Int16Array(SIDE * SIDE);
  ids[5 * SIDE + 6] = 1;
  terrain[6 * SIDE + 5] = 16384;
  heat[6 * SIDE + 5] = 30;
  const house = { prevPartBuildingId: 0, fireRisk: 50, damageRisk: 5, houseSize: 1, housePopulation: 3 };
  const state = {
    buildings: [null, house], mapWidth: 20, mapHeight: 20, mapOrigin: 0,
    buildingModels: { [BuildingType.Firehouse]: { serviceReduction: 20 }, [BuildingType.ArchitectPost]: { serviceReduction: 10 } },
    grids: { buildingIds: ids, terrain, heat },
  };
  const fireman = { type: 10, x: 5, y: 5, gridOffset: 5 * SIDE + 5, buildingId: 0, serviceMetric: 0 };
  assert.equal(provideServiceVisit(state, fireman), 1);
  assert.equal(house.fireRisk, 30);
  assert.equal(fireman.serviceMetric, 1);
  const architect = { type: 8, x: 5, y: 5, gridOffset: 5 * SIDE + 5, buildingId: 0, serviceMetric: 0 };
  provideServiceVisit(state, architect);
  assert.equal(house.damageRisk, 0);
  assert.equal(heat[6 * SIDE + 5], 20);
  assert.equal(architect.serviceMetric, 1000 & 255);
});

test("a plagued citizen spreads the plague to the houses it passes", () => {
  const ids = new Uint16Array(SIDE * SIDE);
  ids[5 * SIDE + 6] = 1;
  const house = { state: 1, buildingType: BuildingType.HouseCrudeHut, housePopulation: 4, houseDiseaseState: 0 };
  const infected = [];
  const state = { buildings: [null, house], mapWidth: 20, mapHeight: 20, mapOrigin: 0, grids: { buildingIds: ids },
    diseaseHooks: { infectHouse: (_state, id) => infected.push(id) } };
  provideServiceVisit(state, { type: 98, x: 5, y: 5, gridOffset: 5 * SIDE + 5, buildingId: 0 });
  assert.deepEqual(infected, [1]);
});

test("the decay walks the map rows only: a count outside them stays as the save brought it", () => {
  const size = 20;
  const rows = diamondRows(size, size);
  const grid = new Uint32Array(SIDE * SIDE).fill(2);
  const state = { mapWidth: size, mapHeight: size, serviceDecayCounter: SERVICE_VISIT_DECAY_DAYS - 2, grids: { serviceVisits: grid } };
  assert.equal(decayServiceVisits(state), false, "the counter is one short of the period");
  assert.equal(grid[rows[0].start], 2);
  assert.equal(decayServiceVisits(state), true);
  assert.equal(state.serviceDecayCounter, 0);
  for (const row of rows) {
    assert.equal(grid[row.start], 1, "the first tile of a map row decays");
    assert.equal(grid[row.start + row.count - 1], 1, "the last tile of a map row decays");
    assert.equal(grid[row.start - 1], 2, "the tile before a map row keeps its count");
    assert.equal(grid[row.start + row.count], 2, "the tile behind a map row keeps its count");
  }
  assert.equal(grid[0], 2, "a tile outside the map keeps its count");
});

test("a grid without a map size decays as a whole", () => {
  const grid = new Uint32Array(8).fill(3);
  const state = { serviceDecayCounter: SERVICE_VISIT_DECAY_DAYS - 1, grids: { serviceVisits: grid } };
  assert.equal(decayServiceVisits(state), true);
  assert.deepEqual(Array.from(grid), new Array(8).fill(2));
});
