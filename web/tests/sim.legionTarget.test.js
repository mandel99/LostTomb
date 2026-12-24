import test from "node:test";
import assert from "node:assert/strict";
import { fighterAtTile, legionAtBuilding, legionMapInput, LegionCommandMode } from "../js/sim/military/legionTarget.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Builds a state with a fort on tile (5, 5) and an enemy archer on tile (9, 9). */
function stateWithFort() {
  const gridHeads = new Int16Array(MAP_SIDE * MAP_SIDE);
  gridHeads[9 * MAP_SIDE + 9] = 2;
  const walkers = [{}, { actionState: 0 }, { type: 43, actionState: 0, nextWalkerIdOnSameTile: 0, formationIndex: 3 }];
  const buildingIds = new Int16Array(MAP_SIDE * MAP_SIDE);
  buildingIds[5 * MAP_SIDE + 5] = 1;
  return {
    walkers, formations: [{}, { requestEventId: -1, cursedBySeth: 0 }], grids: { buildingIds, tileChain: { walkers, gridHeads } },
    buildings: [{}, { state: BuildingState.InUse, buildingType: BuildingType.Fort, formationId: 1 }],
  };
}

test("a fort tile names its formation and a fighter tile its walker", () => {
  const state = stateWithFort();
  assert.equal(legionAtBuilding(state, 5, 5), 1);
  assert.equal(legionAtBuilding(state, 6, 5), 0);
  assert.equal(fighterAtTile(state, 9, 9), 2);
  state.walkers[2].actionState = 4;
  assert.equal(fighterAtTile(state, 9, 9), 0);
});

test("a company with a pending request or a command lock ignores the map click", () => {
  const state = stateWithFort();
  state.formations[1].requestEventId = 0;
  assert.equal(legionMapInput(state, LegionCommandMode.target, 1, { x: 7, y: 7 }), false);
  state.formations[1].requestEventId = -1;
  state.commandLocked = 1;
  assert.equal(legionMapInput(state, LegionCommandMode.target, 1, { x: 7, y: 7 }), false);
});

test("a march order holds the map coordinates of the clicked grid tile", () => {
  const originX = 40;
  const originY = 44;
  const origin = originY * MAP_SIDE + originX;
  const state = stateWithFort();
  const cells = MAP_SIDE * MAP_SIDE;
  Object.assign(state.grids, { citizenRouting: new Int8Array(cells), terrain: new Uint32Array(cells) });
  Object.assign(state, { gridStart: origin, mapOrigin: origin });
  state.walkers[1] = { x: 10, y: 10, actionState: 0 };
  Object.assign(state.formations[1], { x: 10, y: 10, standardWalkerId: 1, shipWalkerId: 0, memberIds: [], morale: 60 });
  assert.equal(legionMapInput(state, LegionCommandMode.target, 1, { x: 14 + originX, y: 12 + originY }), true);
  assert.deepEqual([state.formations[1].orderX, state.formations[1].orderY], [14, 12]);
});
