// Tests for the royal tomb work (js/sim/royalTombWorkers.js): the claim test, the spot search, the work step on the spot
// tables, the stage advance and the guild dispatch of a tomb artisan.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  royalTombWorkerActive, royalTombFindSpot, royalTombCheckWork, royalTombFindWork, royalTombWork, dispatchTombArtisan,
  updateTombArtisan, TombWorkerType, TombArtisanAction,
} from "../js/sim/royalTombWorkers.js";
import { createMonumentRegistry } from "../js/sim/monumentRegistry.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { ROYAL_TOMB_PART_DATA } from "../js/sim/royalTombPartData.js";
import { ROYAL_TOMB_SPOT_TABLE } from "../js/sim/monumentSceneData.js";

/** Builds a state with a small royal tomb of two parts (chamber kind of table five), a registry and one stone mason. */
function makeState() {
  const state = { buildings: [], walkers: [], monumentAnimation: null, rng: { advance: () => ({ random1_15Bit: 0 }) } };
  state.monumentAnimation = createMonumentRegistry(state);
  const part = (subtype, stage, can) => ({
    state: BuildingState.InUse, buildingType: BuildingType.SmallRoyalTomb, subtype, royalTombChamberKind: 0,
    royalTombProgress: stage, tombCanTakeWorkers: can, royalTombRemainingWork: [2, 0, 0], royalTombStock: 400,
    royalTombNeighbourOffsets: [-1, -1, -1, -1, -1, -1], monumentWorkerId: 0, roadAccessX: 7, roadAccessY: 8, gridOffset: 99,
  });
  state.buildings[1] = part(0, 1, 1);
  state.buildings[2] = part(1, 0, 0);
  state.walkers[5] = { id: 5, type: TombWorkerType.stoneMason, state: WalkerState.Alive, actionState: 8 };
  return state;
}

test("the generated part tables hold the part counts of the four tombs", () => {
  assert.equal(ROYAL_TOMB_PART_DATA.small.kinds.length, 167);
  assert.equal(ROYAL_TOMB_PART_DATA.medium.kinds.length, 158);
  assert.equal(ROYAL_TOMB_PART_DATA.large.kinds.length, 437);
  assert.equal(ROYAL_TOMB_PART_DATA.grand.neighbours.length, 513 * 6);
});

test("a part that takes workers offers its stage spot to a stone mason only", () => {
  const state = makeState();
  assert.equal(royalTombFindSpot(state, 1, state.walkers[5]), 1);
  assert.equal(royalTombFindSpot(state, 2, state.walkers[5]), 0);
  state.walkers[6] = { id: 6, type: 85, state: WalkerState.Alive, actionState: 8 };
  assert.equal(royalTombFindSpot(state, 1, state.walkers[6]), 0);
});

test("assigning work pays the spot cost, claims the part and sends the walker", () => {
  const state = makeState();
  assert.equal(royalTombCheckWork(state, 1, state.walkers[5], false), true);
  assert.equal(state.buildings[1].royalTombStock, 400);
  assert.equal(royalTombFindWork(state, state.walkers[5]), 1);
  assert.equal(state.buildings[1].royalTombStock, 300);
  assert.equal(state.buildings[1].monumentWorkerId, 5);
  assert.equal(state.walkers[5].actionState, 9);
  assert.equal(state.walkers[5].destinationX, 7);
  assert.equal(royalTombWorkerActive(state, 1), true);
  state.walkers[5].actionState = 8;
  assert.equal(royalTombWorkerActive(state, 1), false);
  state.walkers[5].type = 85;
  royalTombWorkerActive(state, 1);
  assert.equal(state.buildings[1].monumentWorkerId, 0);
});

test("a part without stock offers no work", () => {
  const state = makeState();
  state.buildings[1].royalTombStock = 50;
  assert.equal(royalTombCheckWork(state, 1, state.walkers[5], true), false);
});

test("the work step takes the spot, counts the work down and advances the stage at the end", () => {
  const state = makeState();
  state.buildings[1].royalTombNeighbourOffsets = [1, -1, -1, -1, -1, -1];
  const walker = state.walkers[5];
  walker.actionState = 11;
  royalTombWork(state, 1, walker, 12);
  const spot = state.monumentAnimation.royalTombBindings[15].spot;
  assert.equal(spot.walkerId, 5);
  assert.equal(state.buildings[1].royalTombRemainingWork[0], 1);
  assert.equal(walker.actionState, 11);
  royalTombWork(state, 1, walker, 12);
  assert.equal(state.buildings[1].royalTombRemainingWork[0], 0);
  assert.equal(walker.actionState, 12);
  assert.equal(state.buildings[1].royalTombProgress, 2);
});

test("every chamber kind works on the spots that the draw shows for it", () => {
  ROYAL_TOMB_SPOT_TABLE.forEach((table, kind) => {
    const state = makeState();
    Object.assign(state.buildings[1], { royalTombChamberKind: kind, royalTombRemainingWork: [2, 0, 0] });
    state.walkers[5].actionState = 11;
    royalTombWork(state, 1, state.walkers[5], 12);
    const held = state.monumentAnimation.royalTombBindings.flatMap((binding, index) => (binding.spot.walkerId === 5 ? [index] : []));
    assert.deepEqual(held, table < 0 ? [] : [table * 3], `kind ${kind}`);
  });
});

test("the guild sends an artisan to a painting task and gives up one load, or makes it a ghost", () => {
  const state = makeState();
  state.buildings[1].royalTombProgress = 2;
  state.buildings[1].royalTombRemainingWork = [0, 1, 0];
  state.walkers[7] = { id: 7, type: TombWorkerType.artisan, state: WalkerState.Alive, actionState: 8 };
  const guild = { secondaryInputStock: 250, storedAmount: 0 };
  dispatchTombArtisan(state, guild, state.walkers[7]);
  assert.equal(state.walkers[7].actionState, TombArtisanAction.goingToTomb);
  assert.equal(guild.secondaryInputStock, 150);
  const ghost = { id: 8, type: TombWorkerType.artisan, state: WalkerState.Alive, actionState: 8 };
  dispatchTombArtisan(state, { secondaryInputStock: 0, storedAmount: 0 }, ghost);
  assert.equal(ghost.isGhost, 1);
  assert.equal(ghost.actionState, 4);
});

test("a dead artisan of a guild without a count wraps the guild count as the unsigned byte does", () => {
  const state = makeState();
  state.buildings[9] = { id: 9, state: BuildingState.InUse, buildingType: BuildingType.ArtisansGuild, assignedWalkerCount: 0 };
  const walker = { id: 6, type: TombWorkerType.artisan, state: WalkerState.Alive, buildingId: 9, actionState: 4, waitTicks: 200, animationFrame: 0, direction: 0 };
  state.walkers[6] = walker;
  updateTombArtisan(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(state.buildings[9].assignedWalkerCount, 255);
});
