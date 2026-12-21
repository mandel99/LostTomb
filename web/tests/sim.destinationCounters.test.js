/** Monthly recount of the delivery destination counters (SceneRecordRebuild.c BuildingDestinationCountersRebuild). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { rebuildDestinationCounters } from "../js/sim/destinationCounters.js";

/**
 * Builds a state with the given building types in use at ids 1.. and walkers carrying to them.
 * @param {number[]} types building types
 * @param {Array<Object>} walkerRecords walker records after id 0
 * @returns {Object} state
 */
function makeState(types, walkerRecords) {
  const buildings = [{ state: 0, buildingType: 0 }, ...types.map((buildingType) => ({
    state: BuildingState.InUse, buildingType, destinationWalkerCount: 7, destinationPayloadTotal: 7 }))];
  const walkers = [{ state: WalkerState.Unused }, ...walkerRecords.map((walker) => ({ state: WalkerState.Alive, ...walker }))];
  return { buildings, walkers };
}

test("counters restart and each carrying walker is counted at its destination", () => {
  const state = makeState([BuildingType.Brewery, BuildingType.Brickworks, BuildingType.Granary, BuildingType.Firehouse], [
    { carriedAmount: 1, entertainmentBuildingId: 1, resourceId: ResourceId.Barley },
    { carriedAmount: 1, entertainmentBuildingId: 2, resourceId: ResourceId.Straw },
    { carriedAmount: 1, entertainmentBuildingId: 2, resourceId: ResourceId.Clay },
    { carriedAmount: 30, entertainmentBuildingId: 3, resourceId: ResourceId.Barley },
    { carriedAmount: 0, entertainmentBuildingId: 1, resourceId: ResourceId.Barley },
  ]);
  rebuildDestinationCounters(state);
  assert.deepEqual([state.buildings[1].destinationWalkerCount, state.buildings[1].destinationPayloadTotal], [1, 0]);
  assert.deepEqual([state.buildings[2].destinationWalkerCount, state.buildings[2].destinationPayloadTotal], [1, 1]);
  assert.deepEqual([state.buildings[3].destinationWalkerCount, state.buildings[3].destinationPayloadTotal], [1, 30]);
  assert.equal(state.buildings[4].destinationWalkerCount, 7, "an uncounted type keeps its fields");
});
