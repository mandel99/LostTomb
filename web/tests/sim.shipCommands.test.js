import test from "node:test";
import assert from "node:assert/strict";
import { UnitWindow, selectUnitAtTile, shipCursorSelector, warshipTargetInput } from "../js/sim/military/shipCommands.js";
import { WarshipAction } from "../js/sim/warships.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Builds a state whose walkers stand on given tiles: [id, walker, x, y] rows, linked one per tile. */
function stateWith(rows, formations = [{}]) {
  const gridHeads = new Int16Array(MAP_SIDE * MAP_SIDE);
  const walkers = [{}];
  for (const [id, walker, x, y] of rows) {
    walkers[id] = { nextWalkerIdOnSameTile: 0, x, y, ...walker };
    gridHeads[y * MAP_SIDE + x] = id;
  }
  return { walkers, formations, grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), tileChain: { walkers, gridHeads } } };
}

test("a press on a soldier opens its legion, one on its request or on a ship does not", () => {
  const state = stateWith([[1, { type: 12, formationIndex: 2, actionState: 0 }, 10, 10]], [{}, {}, { requestEventId: -1, memberIds: [1] }]);
  assert.deepEqual(selectUnitAtTile(state, { x: 10, y: 10 }), { window: UnitWindow.legion, id: 2 });
  state.formations[2].requestEventId = 0;
  assert.equal(selectUnitAtTile(state, { x: 10, y: 10 }), null);
  state.formations[2].requestEventId = -1;
  state.walkers[1].actionState = 18;
  assert.equal(selectUnitAtTile(state, { x: 10, y: 10 }), null);
});

test("a transport is found on a neighbour tile, an idle warship only on a neighbour", () => {
  const transport = stateWith([[3, { type: 77 }, 11, 10]]);
  assert.deepEqual(selectUnitAtTile(transport, { x: 10, y: 10 }), { window: UnitWindow.transport, id: 3 });
  const warship = stateWith([[4, { type: 78, requestEventId: -1 }, 10, 10]]);
  assert.equal(selectUnitAtTile(warship, { x: 10, y: 10 }), null);
  assert.deepEqual(selectUnitAtTile(warship, { x: 10, y: 11 }), { window: UnitWindow.warship, id: 4 });
});

test("a warship press on an enemy starts the chase and ends the active window", () => {
  const state = stateWith([
    [4, { type: 78, requestEventId: -1, actionState: WarshipAction.sailing }, 5, 5],
    [6, { type: 93, actionState: 0 }, 20, 20],
  ]);
  const command = { window: UnitWindow.warship, id: 4, active: true };
  assert.equal(shipCursorSelector(state, command, { x: 20, y: 20 }), 9);
  warshipTargetInput(state, command, { x: 20, y: 20 });
  const ship = state.walkers[4];
  assert.equal(ship.actionState, WarshipAction.attackingShip);
  assert.equal(ship.actionStateBeforeWait, WarshipAction.sailing);
  assert.equal(ship.shipOrder, 16);
  assert.equal(ship.targetWalkerId, 6);
  assert.equal(command.active, false);
});

test("a warship order aims at the map coordinates of the pressed grid tile", () => {
  const originX = 40;
  const originY = 44;
  const origin = originY * MAP_SIDE + originX;
  const water = 4;
  const state = stateWith([]);
  state.walkers[4] = { type: 78, requestEventId: -1, actionState: WarshipAction.sailing, x: 10, y: 10, nextWalkerIdOnSameTile: 0 };
  state.grids.terrain.fill(water);
  state.grids.mapOrigin = origin;
  Object.assign(state, { gridStart: origin, mapOrigin: origin });
  warshipTargetInput(state, { window: UnitWindow.warship, id: 4, active: true }, { x: 20 + originX, y: 10 + originY });
  assert.deepEqual([state.walkers[4].destinationX, state.walkers[4].destinationY], [20, 10]);
});
