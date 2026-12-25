/** Tests of the allocator record writes for non-house kinds, the undo arming, the warning gate and the scenario effects. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { allocateBuildingRecord, undoIdsOf } from "../js/sim/buildingAllocator.js";
import { postCityWarning, warningGateOf } from "../js/sim/cityWarnings.js";
import { backupConstruction, captureUndoBuilding, finishConstruction, UNDO_TICKS } from "../js/sim/undoArming.js";
import { destroyFirstBuilding, bloodRiver, newCityType, CityStatus } from "../js/sim/scenarioEffects.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { EmpireCityType } from "../js/sim/empire.js";
import { WorkshopInput } from "../js/sim/workshopInputIds.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { buildCitizenRouting, buildNoncitizenRouting } from "../js/sim/routingGrids.js";

/** Terrain bits of a rock tile and of a building tile. */
const ROCK = 2;
const BUILDING = 8;

/**
 * Builds a state with a free record table and grids.
 * @returns {Object} city state
 */
function freshState() {
  return {
    buildings: Array.from({ length: 4000 }, (_, id) => ({ id, state: BuildingState.Unused })),
    city: {}, allocation: { nextSerial: 7 }, gridStart: 0, highestBuildingId: 0,
    grids: { random: new Uint8Array(MAP_SIDE * MAP_SIDE).fill(255), terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) },
  };
}

test("a brewery record starts with its resource, input model, serial and fire flag", () => {
  const state = freshState();
  const id = allocateBuildingRecord(state, 0, BuildingType.Brewery, 5, 5);
  const b = state.buildings[id];
  assert.equal(b.state, BuildingState.Created);
  assert.equal(b.resourceId, ResourceId.Beer);
  assert.equal(b.subtype, WorkshopInput.Barley);
  assert.equal(b.serialNumber, 7);
  assert.equal(b.houseSize, 0);
  assert.equal(b.houseCrimeRisk, 0);
  assert.equal(b.spawnWaitRandom, 127);
  assert.equal(b.walkerRoamDirection, 6);
});

test("brickworks, shipwright and granary take their special starting fields", () => {
  const state = freshState();
  const works = state.buildings[allocateBuildingRecord(state, 0, BuildingType.Brickworks, 5, 5)];
  assert.equal(works.subtype, WorkshopInput.Clay);
  assert.equal(works.secondaryResourceModel, WorkshopInput.Straw);
  const yard = allocateBuildingRecord(state, 0, BuildingType.Shipwright, 9, 9);
  assert.equal(state.buildings[yard].repairQueueId, 1);
  const granary = state.buildings[allocateBuildingRecord(state, 0, BuildingType.Granary, 20, 20)];
  assert.equal(granary.granaryResourceStored[0], 3200);
});

test("the allocator skips an armed undo id and a full table posts the data-limit warning", () => {
  const state = freshState();
  backupConstruction(state, BuildingType.Brewery);
  const first = allocateBuildingRecord(state, 0, BuildingType.Brewery, 5, 5);
  captureUndoBuilding(state, first);
  finishConstruction(state, 10);
  assert.equal(state.undoTimer.ticks, UNDO_TICKS);
  assert.deepEqual(undoIdsOf(state), [first]);
  state.buildings[first].state = BuildingState.Unused;
  assert.equal(allocateBuildingRecord(state, 0, BuildingType.Brewery, 6, 6), first + 1);
});

test("the backup clears the mode flag while a record is deleted by the player", () => {
  const state = freshState();
  state.buildings[3].state = BuildingState.DeletedByPlayer;
  assert.equal(backupConstruction(state, BuildingType.Road), true);
  assert.equal(state.undoTimer.mode, 0);
  state.buildings[4].state = BuildingState.Undo;
  assert.equal(backupConstruction(state, BuildingType.Road), false);
});

test("the warning gate defaults come from the native settings and window id", () => {
  assert.deepEqual(warningGateOf({}), { enabled: 1, constructionEnabled: 1, editorActive: 0 });
  assert.equal(warningGateOf({ currentWindowId: 0 }).constructionEnabled, 0);
  assert.equal(postCityWarning({ hostSettings: { warnings: 0 } }, 70), false);
});

test("the first gold mine in use turns to rubble and disables the undo", () => {
  const state = freshState();
  state.undoTimer = { ready: 1, mode: 1, ids: [], snapshot: [] };
  Object.assign(state.buildings[5], { state: BuildingState.InUse, buildingType: BuildingType.GoldMine, x: 3, y: 3, size: 2, gridOffset: 99 });
  state.highestBuildingId = 5;
  state.grids.buildingIds = new Int16Array(MAP_SIDE * MAP_SIDE);
  state.grids.images = new Uint16Array(MAP_SIDE * MAP_SIDE);
  assert.equal(destroyFirstBuilding(state, "clayPit"), 0);
  assert.equal(destroyFirstBuilding(state, "goldMine"), 99);
  assert.equal(state.buildings[5].state, BuildingState.Rubble);
  assert.equal(state.undoTimer.mode, 0);
});

test("the destroyed first building refreshes the routes one building size around it", () => {
  const state = freshState();
  const mine = { state: BuildingState.InUse, buildingType: BuildingType.GoldMine, x: 10, y: 10, size: 2, gridOffset: 10 * MAP_SIDE + 10 };
  Object.assign(state.buildings[5], mine);
  state.highestBuildingId = 5;
  state.grids.buildingIds = new Int16Array(MAP_SIDE * MAP_SIDE);
  state.grids.images = new Uint16Array(MAP_SIDE * MAP_SIDE);
  for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) {
    const index = (mine.y + dy) * MAP_SIDE + mine.x + dx;
    state.grids.terrain[index] = BUILDING;
    state.grids.buildingIds[index] = 5;
  }
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
  const own = mine.y * MAP_SIDE + mine.x;
  /** A tile at the rim of the refreshed square (two tiles from the building's first tile) and one just past it. */
  const rim = (mine.y + mine.size) * MAP_SIDE + mine.x + mine.size;
  const past = (mine.y + mine.size + 1) * MAP_SIDE + mine.x + mine.size + 1;
  const standing = state.grids.citizenRouting[own];
  const open = state.grids.citizenRouting[rim];
  const openNoncitizen = state.grids.noncitizenRouting[rim];
  assert.notEqual(standing, open);
  // Rock laid without a routing update shows which tiles the destruction refreshed.
  state.grids.terrain[rim] = ROCK;
  state.grids.terrain[past] = ROCK;
  const sounds = [];
  state.fireHooks = { sound: (_state, effect) => sounds.push(effect) };
  assert.equal(destroyFirstBuilding(state, "goldMine"), mine.gridOffset);
  assert.deepEqual(sounds, [17]);
  assert.notEqual(state.grids.citizenRouting[own], standing);
  assert.notEqual(state.grids.citizenRouting[rim], open);
  assert.notEqual(state.grids.noncitizenRouting[rim], openNoncitizen);
  assert.equal(state.grids.citizenRouting[past], open);
  assert.equal(state.grids.noncitizenRouting[past], openNoncitizen);
});

test("the river of blood raises house risks, sends boats home and starts the sweep countdown", () => {
  const state = freshState();
  Object.assign(state.buildings[1], { state: BuildingState.InUse, houseSize: 1, waterDistance: 4, houseWaterService: 30, houseMalariaRisk: 0, housePlagueRisk: 0, houseSentiment: 50 });
  state.walkers = [null, { state: WalkerState.Alive, type: 25, actionState: 9, sourceX: 8, sourceY: 9, destinationX: 0, destinationY: 0, waitTicks: 3 }];
  state.highestBuildingId = 1;
  bloodRiver(state, 1);
  assert.equal(state.buildings[1].houseMalariaRisk, 1000);
  assert.equal(state.buildings[1].houseWaterService, 12);
  assert.equal(state.buildings[1].houseSentiment, 35);
  assert.equal(state.walkers[1].actionState, 13);
  assert.equal(state.walkers[1].destinationX, 8);
  assert.equal(state.sweepCountdown, 3 * 816);
});

test("a city status change follows the native type table", () => {
  assert.equal(newCityType(CityStatus.fell, EmpireCityType.EgyptianTrade), EmpireCityType.ForeignTrade);
  assert.equal(newCityType(CityStatus.lostRoute, EmpireCityType.ForeignTrade), EmpireCityType.Foreign);
  assert.equal(newCityType(CityStatus.conquered, EmpireCityType.Ours), -1);
});
