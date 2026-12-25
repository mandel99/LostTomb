// Tests for the migrant walker actions (js/sim/migrantWalkers.js) against the native MigrantActionsLive.c rules.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateImmigrant, updateEmigrant, updateHomeless } from "../js/sim/migrantWalkers.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { WalkerDirection } from "../js/sim/walkers.js";

const ACTION_START = 8;
const ACTION_WALKING = 9;
const ACTION_ENTERING = 10;
const ACTION_LEAVING = 11;
const GRID_ROW = 228;
const KINGDOM_EXIT_X = 3;
const KINGDOM_EXIT_Y = 4;
const OTHER_DIRECTION = 3;
const OTHER_PROGRESS = 7;

/**
 * Builds a migrant walker record with the fields the actions read.
 * @param {number} id walker id
 * @param {number} actionState migrant action
 * @param {Object} [fields] extra fields
 * @returns {Object} walker record
 */
function makeWalker(id, actionState, fields = {}) {
  return {
    id, type: 0, state: WalkerState.Alive, actionState, direction: OTHER_DIRECTION, progressOnTile: OTHER_PROGRESS,
    waitTicks: 0, animationFrame: 0, x: 0, y: 0, targetBuildingId: 1, terrainUsage: 0, cartImageId: 0,
    isGhost: 0, roamLength: 9, destinationX: 0, destinationY: 0, destinationGridOffset: 0,
    displacedPeople: 0, useCrossCountry: 0, crossCountryTerrainTimer: 0, ...fields,
  };
}

/**
 * Builds a house record in use with room for people.
 * @param {number} walkerId walker id that is heading for the house
 * @returns {Object} building record
 */
function makeHouse(walkerId) {
  return {
    state: BuildingState.InUse, houseSize: 1, size: 1, x: 5, y: 6, buildingType: 0, distanceFromEntry: 2,
    housePopulation: 0, housePopulationRoom: 5, immigrantWalkerId: walkerId, houseIsMerged: 0, subtype: 0,
  };
}

/**
 * Builds a city state without grids (no road can be found) and one city with kingdom points.
 * @param {number} highestBuildingId highest building id to search
 * @param {Array<Object>} buildings building records, index 0 unused
 * @returns {Object} city state
 */
function makeState(highestBuildingId, buildings) {
  return {
    buildings, highestBuildingId, gridStart: 0, currentCity: 0,
    cities: [{ kingdomExitX: KINGDOM_EXIT_X, kingdomExitY: KINGDOM_EXIT_Y, kingdomEntryX: 0, kingdomEntryY: 0 }],
  };
}

test("immigrant reroute restarts at the entry without a route (native MigrantActionsLive.c)", () => {
  const walker = makeWalker(1, ACTION_WALKING, { direction: WalkerDirection.reroute });
  const house = makeHouse(1);
  updateImmigrant(makeState(1, [null, house]), walker);
  assert.equal(walker.actionState, ACTION_START);
  assert.equal(walker.waitTicks, 1);
  assert.equal(walker.direction, WalkerDirection.reroute);
  assert.equal(walker.state, WalkerState.Alive);
});

test("immigrant lost frees its house and dies (native MigrantActionsLive.c)", () => {
  const walker = makeWalker(1, ACTION_WALKING, { direction: WalkerDirection.lost });
  const house = makeHouse(1);
  updateImmigrant(makeState(1, [null, house]), walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(house.immigrantWalkerId, 0);
  assert.equal(house.distanceFromEntry, 0);
});

test("immigrant sets terrain usage before the house check", () => {
  const walker = makeWalker(1, ACTION_WALKING, { terrainUsage: 2 });
  updateImmigrant(makeState(1, [null, { ...makeHouse(2) }]), walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.terrainUsage, 0);
});

test("emigrant without a road walks on and dies (native sets the walking action first)", () => {
  const walker = makeWalker(2, ACTION_START, { waitTicks: 4 });
  updateEmigrant(makeState(0, []), walker);
  assert.equal(walker.waitTicks, 5);
  assert.equal(walker.actionState, ACTION_WALKING);
  assert.equal(walker.state, WalkerState.Dead);
});

test("homeless without a house leaves at the kingdom exit, keeping direction and progress", () => {
  const walker = makeWalker(3, ACTION_START, { waitTicks: 51, destinationGridOffset: 4321 });
  updateHomeless(makeState(0, [null]), walker);
  assert.equal(walker.actionState, ACTION_LEAVING);
  assert.equal(walker.destinationX, KINGDOM_EXIT_X);
  assert.equal(walker.destinationY, KINGDOM_EXIT_Y);
  // The native writes the destination tile only; the grid offset of the record is not a route input and stays.
  assert.equal(walker.destinationGridOffset, 4321);
  assert.equal(walker.roamLength, 0);
  assert.equal(walker.waitTicks, 0);
  assert.equal(walker.direction, OTHER_DIRECTION);
  assert.equal(walker.progressOnTile, OTHER_PROGRESS);
});

test("homeless search stops at the highest building id (HousePopulationClosestWithRoom)", () => {
  const walkerOutOfRange = makeWalker(3, ACTION_START, { waitTicks: 51 });
  updateHomeless(makeState(0, [null, makeHouse(0)]), walkerOutOfRange);
  assert.equal(walkerOutOfRange.actionState, ACTION_LEAVING);

  const walkerInRange = makeWalker(4, ACTION_START, { waitTicks: 51 });
  const house = makeHouse(0);
  updateHomeless(makeState(1, [null, house]), walkerInRange);
  assert.equal(walkerInRange.state, WalkerState.Dead);
  assert.equal(walkerInRange.actionState, ACTION_START);
});

test("a migrant in open water swims, and one on land shows its walk or corpse pictures", () => {
  const state = makeState(1, [null, makeHouse(1)]);
  state.orientation = 0;
  state.grids = { terrain: new Uint32Array(GRID_ROW * GRID_ROW), tileDirection: new Uint8Array(GRID_ROW * GRID_ROW) };
  const cell = GRID_ROW + 1;
  const dying = (fields) => makeWalker(1, 4, { gridOffset: cell, x: 1, y: 1, direction: 2, ...fields });
  const onLand = dying({ waitTicks: 1 });
  updateHomeless(state, onLand);
  assert.equal(onLand.imageGroup, 52);
  state.grids.terrain[cell] = 4;
  const drowning = dying({ waitTicks: 2 });
  updateHomeless(state, drowning);
  assert.deepEqual([drowning.imageGroup, drowning.imageOffset], [178, 1]);
  const sunk = dying({ waitTicks: 39 });
  updateHomeless(state, sunk);
  assert.deepEqual([sunk.imageGroup, sunk.imageOffset], [588, 7]);
  const onBridge = dying({ waitTicks: 1 });
  state.grids.tileDirection[cell] = 1;
  updateHomeless(state, onBridge);
  assert.equal(onBridge.imageGroup, 52);
});

test("an emigrant heading for the kingdom entry keeps the far-side cart offsets, and a drowning migrant shows no cart", () => {
  const state = makeState(1, [null, makeHouse(1)]);
  state.orientation = 0;
  const emigrant = makeWalker(1, ACTION_ENTERING, { direction: 2, cartOffsetX: 0, cartOffsetY: 0 });
  updateEmigrant(state, emigrant);
  // Facing 2 turned to the far side is facing 6 of the native cartOffsets table.
  assert.deepEqual([emigrant.cartOffsetX, emigrant.cartOffsetY], [-13, -7]);
  const waiting = makeWalker(2, ACTION_START, { direction: 2, cartOffsetX: 1, cartOffsetY: 1 });
  updateEmigrant(state, waiting);
  assert.deepEqual([waiting.cartOffsetX, waiting.cartOffsetY], [1, 1]);
  state.grids = { terrain: new Uint32Array(GRID_ROW * GRID_ROW), tileDirection: new Uint8Array(GRID_ROW * GRID_ROW) };
  const cell = GRID_ROW + 1;
  state.grids.terrain[cell] = 4;
  const drowning = makeWalker(3, 4, { gridOffset: cell, x: 1, y: 1, direction: 2, waitTicks: 2, cartImageId: 9 });
  updateHomeless(state, drowning);
  assert.equal(drowning.cartImageId, 0);
});
