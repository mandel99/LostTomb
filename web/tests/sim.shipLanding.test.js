// Tests for the landing hooks of the transport ships (js/sim/shipLanding.js): the farthest land on the landing line, the
// nearest free land tile, and their supply through attachShipServices (state.shipHooks).
import { test } from "node:test";
import assert from "node:assert/strict";
import { landFarthestOnLine, nearestFreeLand } from "../js/sim/shipLanding.js";
import { attachShipServices } from "../js/sim/shipRouting.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/** Terrain flag of water (TerrainFlags.h). */
const WATER = 4;

/** First column of the sea in the line fixture. */
const SEA_FIRST_X = 18;

/**
 * Builds a grid of land with a sea that starts at a column.
 * @param {number} firstSeaX first column of water
 * @returns {{terrain: Uint32Array}} the terrain grid
 */
function makeSeaGrids(firstSeaX) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (let y = 0; y < MAP_SIDE; y += 1) {
    for (let x = firstSeaX; x < MAP_SIDE; x += 1) terrain[gridIndex(x, y)] = WATER;
  }
  return { terrain };
}

test("the landing line stops at the last clear land before the sea", () => {
  const state = { grids: makeSeaGrids(SEA_FIRST_X) };
  // The tile at column 17 is next to water, so the last clear land on row 10 is column 16.
  assert.deepEqual(landFarthestOnLine(state, 10, 10, 25, 10), { x: 16, y: 10 });
});

test("the landing line keeps the start when the start is the only point", () => {
  const state = { grids: makeSeaGrids(SEA_FIRST_X) };
  assert.deepEqual(landFarthestOnLine(state, 10, 10, 10, 10), { x: 10, y: 10 });
});

test("a start on water with no land on the line moves to the land neighbour", () => {
  const grids = makeSeaGrids(0);
  grids.terrain[gridIndex(10, 9)] = 0;
  assert.deepEqual(landFarthestOnLine({ grids }, 10, 10, 12, 10), { x: 10, y: 9 });
});

test("the nearest free land tile is the first passable tile of the ring order", () => {
  const routing = new Int8Array(MAP_SIDE * MAP_SIDE);
  routing[gridIndex(5, 5)] = -1;
  const state = { grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), citizenRouting: routing,
    buildingIds: new Uint16Array(MAP_SIDE * MAP_SIDE) } };
  assert.deepEqual(nearestFreeLand(state, 5, 5), { x: 4, y: 4 });
});

test("a building on a free tile keeps it out of the landing search", () => {
  const routing = new Int8Array(MAP_SIDE * MAP_SIDE);
  routing[gridIndex(5, 5)] = -1;
  const buildingIds = new Uint16Array(MAP_SIDE * MAP_SIDE);
  buildingIds[gridIndex(4, 4)] = 7;
  const state = { grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), citizenRouting: routing, buildingIds } };
  assert.deepEqual(nearestFreeLand(state, 5, 5), { x: 5, y: 4 });
});

test("a point with no routing grid is returned unchanged", () => {
  assert.deepEqual(nearestFreeLand({ grids: {} }, 3, 9), { x: 3, y: 9 });
});

test("attachShipServices supplies the landing hooks and keeps supplied ones", () => {
  const state = attachShipServices({ grids: makeSeaGrids(SEA_FIRST_X) });
  assert.equal(typeof state.shipHooks.landFarthestOnLine, "function");
  assert.equal(typeof state.shipHooks.nearestFreeLand, "function");
  const own = () => ({ x: 1, y: 1 });
  const kept = attachShipServices({ grids: {}, shipHooks: { nearestFreeLand: own } });
  assert.equal(kept.shipHooks.nearestFreeLand, own);
});

test("the to-standard order sends the ship of an embarked company to land at its fort", async () => {
  const { legionToStandard } = await import("../js/sim/legionRoute.js");
  const terrain = new Uint32Array(228 * 228).fill(4);
  const ship = { id: 1, x: 10, y: 10, actionState: 9, slotLinkId: 0 };
  const formation = { shipWalkerId: 1, homeX: 30, homeY: 10, x: 5, y: 5, memberIds: [0] };
  const state = { grids: { terrain }, walkers: [null, ship], formations: [null, formation], city: {}, mapWidth: 228, mapHeight: 228 };
  assert.equal(legionToStandard(state, 1), 1);
  assert.deepEqual([ship.actionState, ship.shipLandingX, ship.shipLandingY], [14, 30, 10]);
  assert.deepEqual([ship.destinationX, ship.destinationY], [30, 10]);
  legionToStandard(state, 1, -1);
  assert.deepEqual([ship.actionState, ship.shipLandingX, ship.shipLandingY], [255, 5, 5]);
});
