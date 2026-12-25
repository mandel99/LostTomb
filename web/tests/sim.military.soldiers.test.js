// Tests for the player soldier and standard bearer updates (js/sim/military/soldiers.js) on synthetic records:
// the spot and turn tables, the rest, return, march, charge and dismiss states, the ferry drown and the standard bearer.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateSoldier, updateStandardBearer, spotOf, spotRow, turnOffsetOf, WALKER_UPDATES, SoldierAction, SOLDIER_TYPES,
  STANDARD_BEARER_TYPE,
} from "../js/sim/military/soldiers.js";
import { SOLDIER_FORMATION_SPOTS, SOLDIER_TURN_OFFSETS } from "../js/sim/military/soldierTables.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { walkerImage } from "../js/sim/walkerImages.js";

/**
 * Builds a city state with one formation (id 1) and the walkers given, the terrain all clear.
 * @param {Object[]} walkers walker records, placed at ids 1 and up
 * @param {Object} [formation] overrides of the formation record
 * @returns {Object} city state
 */
function makeState(walkers, formation = {}) {
  const record = {
    state: 1, layout: FormationLayout.Column, homeX: 10, homeY: 10, orderX: 20, orderY: 20, morale: 50,
    walkerType: SOLDIER_TYPES.infantry, moveOrderActive: 0, moveOrderTicks: 0, shipWalkerId: 0, isAtFort: 0,
    allMembersInPlace: 1, ...formation,
  };
  return {
    city: { soldiers: 0 },
    grids: { terrain: new Uint32Array(100000) },
    formations: [null, record],
    walkers: [null, ...walkers],
    figureSpeeds: { [SOLDIER_TYPES.archer]: 4, [SOLDIER_TYPES.infantry]: 4, [SOLDIER_TYPES.charioteer]: 6, [STANDARD_BEARER_TYPE]: 4 },
    orientation: 0,
    imageGroupBases: {},
    gridStart: 0,
  };
}

/**
 * Builds a soldier walker record with the defaults of a soldier on its rest spot.
 * @param {Object} [fields] overrides
 * @returns {Object} walker record
 */
function soldier(fields = {}) {
  return {
    type: SOLDIER_TYPES.infantry, state: 1, formationIndex: 1, indexInFormation: 0, actionState: SoldierAction.atRest,
    x: 0, y: 0, gridOffset: 0, direction: 0, previousDirection: 0, animationFrame: 0, alternativeLocationIndex: 0,
    formationAtRest: 1, waitTicks: 0, sourceX: 1, sourceY: 1, destinationX: 0, destinationY: 0, destinationGridOffset: 0,
    marchLastX: 0, marchLastY: 0, marchTilesMoved: 0, targetWalkerId: 0, ...fields,
  };
}

/**
 * Places a soldier on its formation position so that the rest state does not move it.
 * @param {Object} state city state with the formation at formationIndex 1
 * @param {Object} walker walker record to place
 * @returns {void}
 */
function placeOnSpot(state, walker) {
  const formation = state.formations[1];
  const [x, y] = spotOf(spotRow(walker.type, FormationLayout.AtRest), walker.indexInFormation);
  walker.x = x + formation.homeX;
  walker.y = y + formation.homeY;
}

test("spot and turn tables keep the native sizes and first entries", () => {
  assert.equal(SOLDIER_FORMATION_SPOTS.length, 353);
  assert.equal(SOLDIER_TURN_OFFSETS.length, 384);
  assert.deepEqual(spotOf(0, 0), [0, 0]);
  assert.deepEqual(spotOf(0, 1), [1, 0]);
  assert.deepEqual(turnOffsetOf(0), [-1, -6]);
  assert.deepEqual(spotOf(100000, 0), [0, 0]);
});

test("charioteers use their own rows in the wide and deep layouts", () => {
  assert.equal(spotRow(SOLDIER_TYPES.charioteer, FormationLayout.TightLine), 13);
  assert.equal(spotRow(SOLDIER_TYPES.charioteer, FormationLayout.TightLineTurned), 14);
  assert.equal(spotRow(SOLDIER_TYPES.infantry, FormationLayout.TightLine), FormationLayout.TightLine);
});

test("registered walker types are the soldiers and the standard bearer", () => {
  assert.deepEqual(Object.keys(WALKER_UPDATES).map(Number).sort((a, b) => a - b), [11, 12, 13, 14]);
});

test("a soldier on its rest spot stays at rest and counts as a soldier", () => {
  const walker = soldier({ animationFrame: 11 });
  const state = makeState([walker]);
  placeOnSpot(state, walker);
  updateSoldier(state, walker);
  assert.equal(walker.actionState, SoldierAction.atRest);
  assert.equal(walker.animationFrame, 0);
  assert.equal(state.city.soldiers, 1);
});

test("a soldier away from its rest spot returns to rest", () => {
  const walker = soldier({ x: 0, y: 0 });
  const state = makeState([walker]);
  state.soldierHooks = { move: (_s, w) => { w.direction = WalkerDirection.arrived; } };
  updateSoldier(state, walker);
  assert.equal(walker.actionState, SoldierAction.returningToRest);
  walker.actionState = SoldierAction.returningToRest;
  placeOnSpot(state, walker);
  updateSoldier(state, walker);
  assert.equal(walker.actionState, SoldierAction.atRest);
});

test("a dying formation sends the soldier to the corpse tick", () => {
  const walker = soldier({ actionState: SoldierAction.atRest });
  const state = makeState([walker], { state: 0 });
  let corpse = 0;
  state.soldierHooks = { corpseTick: () => { corpse += 1; } };
  updateSoldier(state, walker);
  assert.equal(walker.actionState, 4);
  assert.equal(corpse, 1);
});

test("a marching soldier that arrives deploys, or engages when the layout is the charge", () => {
  const walker = soldier({ actionState: SoldierAction.marching, formationAtRest: 0 });
  const state = makeState([walker]);
  state.soldierHooks = { move: (_s, w) => { w.direction = WalkerDirection.arrived; } };
  updateSoldier(state, walker);
  assert.equal(walker.actionState, SoldierAction.deployed);
  const charging = soldier({ actionState: SoldierAction.marching, formationAtRest: 0 });
  const state2 = makeState([charging], { layout: FormationLayout.Charge });
  state2.soldierHooks = { move: (_s, w) => { w.direction = WalkerDirection.arrived; } };
  updateSoldier(state2, charging);
  assert.equal(charging.actionState, SoldierAction.chargeEngaging);
});

test("a marching soldier that loses its route moves to the next alternative point", () => {
  const walker = soldier({ actionState: SoldierAction.marching, formationAtRest: 0, alternativeLocationIndex: 5 });
  const state = makeState([walker]);
  state.soldierHooks = { move: (_s, w) => { w.direction = WalkerDirection.lost; } };
  updateSoldier(state, walker);
  assert.equal(walker.alternativeLocationIndex, 6);
  assert.equal(walker.state, 1);
  walker.alternativeLocationIndex = 168;
  updateSoldier(state, walker);
  assert.equal(walker.state, 2);
});

test("a charging soldier runs at double speed between the sixth and the nineteenth tile", () => {
  const walker = soldier({ actionState: SoldierAction.charging, formationAtRest: 0, marchTilesMoved: 6, x: 3, y: 3 });
  const state = makeState([walker], { layout: FormationLayout.Column });
  const speeds = [];
  state.soldierHooks = { move: (_s, w, speed) => { speeds.push(speed); w.direction = 1; } };
  walker.marchLastX = 3;
  walker.marchLastY = 3;
  updateSoldier(state, walker);
  assert.deepEqual(speeds, [8]);
  assert.equal(state.formations[1].layout, FormationLayout.Column);
});

test("a dismissed soldier is removed on arrival at its source tile", () => {
  const walker = soldier({ actionState: SoldierAction.dismissed, formationAtRest: 0 });
  const state = makeState([walker]);
  state.soldierHooks = { move: (_s, w) => { w.direction = WalkerDirection.arrived; } };
  updateSoldier(state, walker);
  assert.equal(walker.state, 2);
});

test("a soldier on a ferry tile is drowned and not counted", () => {
  const walker = soldier({ gridOffset: 7 });
  const state = makeState([walker]);
  state.grids.terrain[7] = 65540;
  let drowned = 0;
  state.soldierHooks = { ferryDrown: () => { drowned += 1; } };
  updateSoldier(state, walker);
  assert.equal(drowned, 1);
  assert.equal(state.city.soldiers, 0);
});

test("the move order clears after more than 2000 ticks", () => {
  const walker = soldier();
  const state = makeState([walker], { moveOrderActive: 1, moveOrderTicks: 2001 });
  placeOnSpot(state, walker);
  updateSoldier(state, walker);
  assert.equal(state.formations[1].moveOrderActive, 0);
  assert.equal(state.formations[1].moveOrderTicks, 2002);
});

test("the standard bearer stands at the fort home and draws the flag and the pole", () => {
  const bearer = { type: STANDARD_BEARER_TYPE, state: 1, formationIndex: 1, animationFrame: 15, direction: 0 };
  const state = makeState([bearer], { isAtFort: 1, homeX: 5, homeY: 6, morale: 50, walkerType: SOLDIER_TYPES.infantry });
  state.imageGroupBases = { 323: 1000, 395: 2000 };
  updateStandardBearer(state, bearer);
  assert.equal(bearer.animationFrame, 0);
  assert.equal(bearer.x, 5);
  assert.equal(bearer.y, 6);
  assert.equal(bearer.gridOffset, 5 + 6 * 228);
  assert.equal(bearer.crossCountryX, 5 * 15 + 7);
  assert.equal(bearer.imageId, 1000 - 10 + 20);
  assert.equal(bearer.cartImageId, 2000 + 0 + 8);
});

test("the standard bearer copies the walker the legion follows", () => {
  const leader = { x: 9, y: 8, crossCountryX: 1, crossCountryY: 2, progressOnTile: 3, direction: 4 };
  const bearer = { type: STANDARD_BEARER_TYPE, state: 1, formationIndex: 1, animationFrame: 0, direction: 0 };
  const state = makeState([bearer, leader], { shipWalkerId: 2, allMembersInPlace: 0, walkerType: SOLDIER_TYPES.charioteer });
  state.walkers[2] = leader;
  state.imageGroupBases = { 395: 3000 };
  updateStandardBearer(state, bearer);
  assert.equal(bearer.x, 9);
  assert.equal(bearer.direction, 4);
  assert.equal(bearer.progressOnTile, 3);
  assert.equal(bearer.cartImageId, 3000 + 18 + 0);
});

test("soldier walk images use the walk group of the type with 12 frames of 8 facings", () => {
  const image = walkerImage({ type: SOLDIER_TYPES.archer, direction: 0, previousDirection: 0, animationFrame: 3 }, { orientation: 0 });
  assert.equal(image.group, 100);
  assert.equal(image.offset, 3 * 8 + image.offset % 8);
  assert.equal(walkerImage({ type: SOLDIER_TYPES.infantry, direction: 0, previousDirection: 0, animationFrame: 0 }).group, 103);
  assert.equal(walkerImage({ type: SOLDIER_TYPES.charioteer, direction: 0, previousDirection: 0, animationFrame: 0 }).group, 106);
});

test("a soldier that walks back to rest stores the tile pair of its rest spot and its grid offset", () => {
  const walker = soldier({ x: 0, y: 0, actionState: SoldierAction.returningToRest, destinationGridOffset: 4321 });
  const state = makeState([walker]);
  state.gridStart = 1000;
  state.soldierHooks = { move: () => {} };
  updateSoldier(state, walker);
  const [x, y] = spotOf(spotRow(walker.type, FormationLayout.AtRest), walker.indexInFormation);
  assert.deepEqual([walker.destinationX, walker.destinationY], [x + 10, y + 10]);
  assert.equal(walker.destinationGridOffset, 1000 + walker.destinationX + walker.destinationY * 228);
});

test("a marching soldier stores the grid offset of its spot at the ordered tile", () => {
  const walker = soldier({ actionState: SoldierAction.marching, formationAtRest: 0, destinationGridOffset: 4321 });
  const state = makeState([walker]);
  state.gridStart = 1000;
  state.soldierHooks = { move: () => {} };
  updateSoldier(state, walker);
  const [x, y] = spotOf(spotRow(walker.type, FormationLayout.Column), walker.indexInFormation);
  assert.deepEqual([walker.destinationX, walker.destinationY], [x + 20, y + 20]);
  assert.equal(walker.destinationGridOffset, 1000 + walker.destinationX + walker.destinationY * 228);
});
