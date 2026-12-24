/** Tests of the legion boarding, landing and drowning of the transport ships (sim/shipLegion.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { legionReady, boardLegion, landLegion, drownLegion, TRANSPORT_DROWN_TICK, LEGION_WALKER_SLOTS } from "../js/sim/shipLegion.js";
import { SoldierAction } from "../js/sim/military/soldiers.js";
import { WalkerState } from "../js/sim/cityState.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { WalkerAction } from "../js/sim/military/combat.js";
import { ensureTileChain } from "../js/sim/tileChain.js";

/**
 * Builds a city state with one legion of the given soldier ids and a transport that carries it.
 * @param {number[]} soldierIds walker ids of the legion members
 * @returns {Object} city state with walkers, formations and the transport at id 40 with shipFormationId 1
 */
function makeState(soldierIds) {
  const walkers = Array.from({ length: 60 }, (_, id) => ({
    id, state: WalkerState.Alive, actionState: SoldierAction.atRest, direction: 0, x: 0, y: 0,
    gridOffset: 0, previousX: 0, previousY: 0, crossCountryX: 0, crossCountryY: 0, actionStateBeforeWait: 0,
  }));
  const memberIds = Array.from({ length: LEGION_WALKER_SLOTS }, (_, i) => soldierIds[i] ?? 0);
  for (const id of soldierIds) walkers[id].state = WalkerState.Alive;
  walkers[40] = { id: 40, state: WalkerState.Alive, actionState: 11, direction: 0, x: 10, y: 10, shipFormationId: 1 };
  return {
    walkers,
    gridStart: 0,
    formations: [null, { memberIds, memberCount: soldierIds.length, shipWalkerId: 0, isAtFort: 1, orderX: 0, orderY: 0 }],
  };
}

test("legionReady returns the formation only when every member has arrived", () => {
  const state = makeState([1, 2, 3]);
  state.walkers[1].direction = WalkerDirection.arrived;
  state.walkers[2].direction = WalkerDirection.arrived;
  assert.equal(legionReady(state, state.walkers[40]), 0);
  state.walkers[3].direction = WalkerDirection.arrived;
  assert.equal(legionReady(state, state.walkers[40]), 1);
});

test("legionReady does not count a dying member as arrived", () => {
  const state = makeState([1, 2]);
  state.walkers[1].direction = WalkerDirection.arrived;
  state.walkers[2].actionState = WalkerAction.dying;
  assert.equal(legionReady(state, state.walkers[40]), 0);
});

test("legionReady returns 0 for a ship without a legion", () => {
  const state = makeState([1]);
  state.walkers[40].shipFormationId = 0;
  assert.equal(legionReady(state, state.walkers[40]), 0);
});

test("boardLegion puts living soldiers on the ship and keeps their action", () => {
  const state = makeState([1, 2]);
  state.walkers[2].actionState = WalkerAction.dying;
  state.walkers[1].actionState = SoldierAction.deployed;
  boardLegion(state, 1);
  assert.equal(state.walkers[1].actionState, SoldierAction.onShip);
  assert.equal(state.walkers[1].actionStateBeforeWait, SoldierAction.deployed);
  assert.equal(state.walkers[2].actionState, WalkerAction.dying);
  assert.equal(state.formations[1].isAtFort, 0);
});

test("landLegion places living soldiers on the tile and restores their action", () => {
  const state = makeState([1, 2]);
  state.walkers[1].actionState = SoldierAction.deployed;
  boardLegion(state, 1);
  landLegion(state, 1, 5, 6);
  const soldier = state.walkers[1];
  assert.equal(soldier.x, 5);
  assert.equal(soldier.y, 6);
  assert.equal(soldier.previousX, 5);
  assert.equal(soldier.crossCountryX, 5 * 15);
  assert.equal(soldier.crossCountryY, 6 * 15);
  assert.equal(soldier.actionState, SoldierAction.deployed);
});

test("drownLegion kills the legion only at the drown tick", () => {
  const state = makeState([1, 2]);
  state.walkers[40].hasLegionAboard = 1;
  state.formations[1].shipWalkerId = 40;
  state.walkers[40].waitTicks = TRANSPORT_DROWN_TICK - 1;
  drownLegion(state, state.walkers[40]);
  assert.equal(state.walkers[1].state, WalkerState.Alive);
  state.walkers[40].waitTicks = TRANSPORT_DROWN_TICK;
  drownLegion(state, state.walkers[40]);
  assert.equal(state.walkers[1].state, WalkerState.Dead);
  assert.equal(state.walkers[2].state, WalkerState.Dead);
  assert.equal(state.formations[1].shipWalkerId, 0);
});

test("drownLegion does nothing for a ship with no legion aboard", () => {
  const state = makeState([1]);
  let recounts = 0;
  state.recruitHooks = { recountFigures: () => { recounts += 1; } };
  state.walkers[40].waitTicks = TRANSPORT_DROWN_TICK;
  drownLegion(state, state.walkers[40]);
  assert.equal(state.walkers[1].state, WalkerState.Alive);
  assert.equal(recounts, 1, "the formations are counted again all the same");
});

test("boarding takes the soldiers off their tile chain and landing puts them on the landing tile (TransportBoats.c)", () => {
  const state = makeState([1, 2]);
  state.grids = { terrain: new Uint32Array(228 * 228) };
  for (const id of [1, 2]) state.walkers[id].gridOffset = 229;
  const chain = ensureTileChain(state);
  assert.equal(chain.gridHeads[229], 1);
  boardLegion(state, 1);
  assert.equal(chain.gridHeads[229], 0);
  landLegion(state, 1, 3, 4);
  const landing = 4 * 228 + 3;
  assert.equal(chain.gridHeads[landing], 1);
  assert.equal(state.walkers[1].nextWalkerIdOnSameTile, 2);
});
