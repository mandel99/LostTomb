// Tests for the native obelisk and sphinx construction: finders, work ticks, stage advance, progress and picture stage.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { createMonumentRegistry, loadSavedWorkSpots } from "../js/sim/monumentRegistry.js";
import {
  obeliskCreate, obeliskFindWork, obeliskWalkerWorkTick, obeliskPartNumber, obeliskStageImage, obeliskAddProgress,
  obeliskFirstUnfinished, OBELISK_DONE,
} from "../js/sim/obeliskWork.js";
import {
  sphinxFindWork, sphinxWalkerWorkTick, sphinxAdvanceStage, sphinxCheckStageDone, sphinxResetWorkSpots, sphinxStageLibraries,
} from "../js/sim/sphinxWork.js";
import { findCarpenterJob, findStonemasonJob } from "../js/sim/monumentBuilders.js";

const CARPENTER = 79;
const STONEMASON = 81;
const HOME = 9;

/** City state with one obelisk of the type (record 1) and a sphinx root (record 5) in use. */
function makeState(type = BuildingType.SmallObelisk) {
  const buildings = Array.from({ length: 10 }, () => ({ state: BuildingState.Unused }));
  buildings[1] = { state: BuildingState.InUse, buildingType: type, roadAccessX: 7, roadAccessY: 8, gridOffset: 1234, prevPartBuildingId: 0 };
  buildings[5] = { state: BuildingState.InUse, buildingType: BuildingType.Sphinx, roadAccessX: 3, roadAccessY: 4, gridOffset: 99, prevPartBuildingId: 0 };
  const state = { buildings, city: { monumentBuildingIds: [0, 0, 0], sphinxStage: 1 }, goalDefinitionIds: [22, 23, 21], walkers: [] };
  state.monumentAnimation = createMonumentRegistry(state);
  return state;
}

/** A carpenter or stonemason walker record. */
function walker(id, type) {
  return { id, type, actionState: HOME, isGhost: 0, destinationX: 0, destinationY: 0, destinationGridOffset: 0, roamLength: 5, routeProgress: 5 };
}

test("a placed obelisk takes its slot, progress 33 and fresh work spots", () => {
  const state = makeState();
  obeliskCreate(state, 1);
  assert.deepEqual(state.city.monumentBuildingIds, [1, 0, 0]);
  assert.equal(state.buildings[1].subtype, 0);
  assert.equal(state.buildings[1].pyramidWorkPhase, 33);
  assert.equal(obeliskFirstUnfinished(state), 1);
  assert.equal(state.monumentAnimation.obelisks.small[0].spot.workRemaining, 320);
  assert.equal(state.buildings[1].obeliskLibrary, "Obelisk3x3a");
});

test("a large obelisk registers in the slot of its own definition", () => {
  const state = makeState(BuildingType.LargeObelisk);
  obeliskCreate(state, 1);
  assert.deepEqual(state.city.monumentBuildingIds, [0, 1, 0]);
  assert.equal(state.buildings[1].subtype, 1);
  assert.equal(state.monumentAnimation.obelisks.large[8].spot.workRemaining, 740);
});

test("the obelisk part number follows the progress byte and the spot count", () => {
  assert.equal(obeliskPartNumber({ buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 33 }), 1);
  assert.equal(obeliskPartNumber({ buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 40 }), 2);
  assert.equal(obeliskPartNumber({ buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 99 }), 18);
  assert.equal(obeliskPartNumber({ buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 100 }), 10);
});

test("the obelisk finder needs a free spot of the stage for the walker type and sends the walker to the road access", () => {
  const state = makeState();
  obeliskCreate(state, 1);
  const mason = walker(20, STONEMASON);
  assert.equal(obeliskFindWork(state, mason), 0);
  const carpenter = walker(21, CARPENTER);
  assert.equal(obeliskFindWork(state, carpenter), 1);
  assert.deepEqual([carpenter.destinationX, carpenter.destinationY, carpenter.destinationGridOffset, carpenter.roamLength], [7, 8, 1234, 0]);
  state.monumentAnimation.obelisks.small[0].spot.walkerId = 99;
  state.monumentAnimation.obelisks.small[1].spot.walkerId = 98;
  assert.equal(obeliskFindWork(state, walker(22, CARPENTER)), 0);
});

test("an obelisk work step counts the spot down and the last step adds progress and releases the walker", () => {
  const state = makeState();
  obeliskCreate(state, 1);
  const carpenter = walker(21, CARPENTER);
  const spot = state.monumentAnimation.obelisks.small[0].spot;
  spot.workRemaining = 2;
  obeliskWalkerWorkTick(state, 1, carpenter, 3);
  assert.equal(spot.walkerId, 21);
  assert.equal(spot.walkerAction, HOME);
  assert.equal(spot.workRemaining, 1);
  assert.equal(carpenter.isGhost, 1);
  assert.equal(carpenter.actionState, HOME);
  obeliskWalkerWorkTick(state, 1, carpenter, 3);
  assert.equal(carpenter.actionState, 3);
  assert.equal(state.buildings[1].pyramidWorkPhase, 40);
});

test("a walker that holds a spot of an earlier stage is released without work", () => {
  const state = makeState();
  obeliskCreate(state, 1);
  state.buildings[1].pyramidWorkPhase = 44;
  const spot = state.monumentAnimation.obelisks.small[0].spot;
  spot.walkerId = 21;
  const carpenter = walker(21, CARPENTER);
  obeliskWalkerWorkTick(state, 1, carpenter, 3);
  assert.equal(carpenter.actionState, 3);
  assert.equal(spot.workRemaining, 320);
});

test("obelisk progress adds the rounded step, stops at 100 and picks the stage library", () => {
  const state = makeState();
  obeliskCreate(state, 1);
  assert.equal(obeliskAddProgress(state, 1), false);
  assert.equal(state.buildings[1].pyramidWorkPhase, 40);
  state.buildings[1].pyramidWorkPhase = 98;
  assert.equal(obeliskAddProgress(state, 1), true);
  assert.equal(state.buildings[1].pyramidWorkPhase, OBELISK_DONE);
  assert.equal(obeliskFirstUnfinished(state), 0);
  assert.equal(state.buildings[1].obeliskLibrary, "Obelisk3x3d");
  assert.equal(obeliskStageImage({ buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 70, subtype: 1 }).library, "Obelisk5x5a");
  assert.equal(obeliskStageImage({ buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 100, subtype: 1 }).library, "Obelisk5x5f");
  assert.equal(obeliskStageImage({ buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 70, subtype: 3 }).group, 0);
});

test("the sphinx finder checks the stage spots and targets the first sphinx", () => {
  const state = makeState();
  sphinxResetWorkSpots(state);
  const mason = walker(30, STONEMASON);
  assert.equal(sphinxFindWork(state, mason), 0);
  const carpenter = walker(31, CARPENTER);
  const found = sphinxFindWork(state, carpenter);
  assert.equal(found, 5);
  assert.deepEqual([carpenter.destinationX, carpenter.destinationY, carpenter.destinationGridOffset, carpenter.routeProgress], [3, 4, 99, 0]);
});

test("a sphinx work step finishes the stage and advances it; the stage stops at 16", () => {
  const state = makeState();
  sphinxResetWorkSpots(state);
  const bindings = state.monumentAnimation.sphinx;
  const stageOne = bindings.filter((b) => b.tag === 1);
  for (const b of stageOne) b.spot.workRemaining = 0;
  const carpenterEntry = bindings.find((b) => b.tag === 1 && b.aux === CARPENTER);
  carpenterEntry.spot.workRemaining = 1;
  const carpenter = walker(31, CARPENTER);
  sphinxWalkerWorkTick(state, carpenter, 3);
  assert.equal(carpenter.actionState, 3);
  assert.equal(state.city.sphinxStage, 2);
  state.city.sphinxStage = 16;
  sphinxAdvanceStage(state);
  assert.equal(state.city.sphinxStage, 16);
  state.city.sphinxStage = 0;
  sphinxAdvanceStage(state);
  assert.equal(state.city.sphinxStage, 0);
});

test("a sphinx stage with work left does not advance and a mismatched spot releases the walker", () => {
  const state = makeState();
  sphinxResetWorkSpots(state);
  sphinxCheckStageDone(state);
  assert.equal(state.city.sphinxStage, 1);
  const bindings = state.monumentAnimation.sphinx;
  const other = bindings.find((b) => b.tag !== 1);
  other.spot.walkerId = 31;
  const carpenter = walker(31, CARPENTER);
  sphinxWalkerWorkTick(state, carpenter, 3);
  assert.equal(carpenter.actionState, 3);
  assert.equal(state.city.sphinxStage, 1);
  assert.deepEqual(sphinxStageLibraries(3), ["SPHINX2A", "SPHINX2B", "SPHINX1C", "SPHINX1D"]);
});

test("the finder chains of the stonemason and the carpenter reach the sphinx and obelisk finders", () => {
  const state = makeState();
  state.pyramidStyle = 5;
  obeliskCreate(state, 1);
  sphinxResetWorkSpots(state);
  const carpenter = walker(40, CARPENTER);
  const found = findCarpenterJob(state, carpenter);
  assert.equal(found, 5);
  const mason = walker(41, STONEMASON);
  state.city.sphinxStage = 0;
  assert.equal(findStonemasonJob(state, mason), 0);
});

test("saved work spots of the sphinx and the obelisks are restored", () => {
  const state = makeState();
  const data = new Uint8Array(22 * 24);
  new DataView(data.buffer).setInt32(12, 77, true);
  new DataView(data.buffer).setInt16(18, 5, true);
  loadSavedWorkSpots(state.monumentAnimation, { sphinxSpots: { data } });
  assert.equal(state.monumentAnimation.sphinx[0].spot.workRemaining, 77);
  assert.equal(state.monumentAnimation.sphinx[0].spot.walkerId, 5);
});
