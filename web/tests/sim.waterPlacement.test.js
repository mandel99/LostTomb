// Waterside placement: the 3x3 and 2x2 water searches, the commit checks and the shore-facing record.
import { test } from "node:test";
import assert from "node:assert/strict";
import { canPlace, placeBuilding, waterPlacementSearch } from "../js/sim/construction.js";
import { BuildingType, BuildMenuRow } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { SiteWarning } from "../js/sim/constructionRequirements.js";
import { WATER_ORIENTATION_REFUSED, waterOrientationSize3 } from "../js/sim/waterLifts.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const WATER = 4;
const ROAD = 64;
/** First dry row below the river. */
const SHORE = 30;

/** @returns {Object} grids with a river over the rows above SHORE */
function riverGrids() {
  const terrain = new Uint32Array(CELLS);
  for (let y = 0; y < SHORE; y++) for (let x = 0; x < MAP_SIDE; x++) terrain[gridIndex(x, y)] = WATER;
  return {
    images: new Uint32Array(CELLS), buildingIds: new Int16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), terrain, orientation: 0,
  };
}

/** @returns {Object} a city state with free building records */
function cityState() {
  const buildings = Array.from({ length: 12 }, (_, id) => ({ id, state: BuildingState.Unused, player: 0, size: 0 }));
  return { buildings, city: { treasury: 5000 }, currentCity: 0, gridStart: 0, mapWidth: MAP_SIDE, mapHeight: MAP_SIDE, onEvent: null };
}

test("the 3x3 search takes the candidate whose shore edge and the two tiles beyond it are water", () => {
  const grids = riverGrids();
  const bounds = { x: 50, y: SHORE - 1, width: MAP_SIDE, height: MAP_SIDE };
  const found = waterOrientationSize3(grids.terrain, gridIndex(50, SHORE - 1), bounds, () => null, 0);
  assert.deepEqual(found, { cost: 0, raw: 0, adjusted: 0 });
  const turned = waterOrientationSize3(grids.terrain, gridIndex(50, SHORE - 1), bounds, () => null, 2);
  assert.equal(turned.adjusted, 3, "a quarter turn of the view shifts the picture offset");
  grids.terrain[gridIndex(51, SHORE)] |= ROAD;
  assert.equal(waterOrientationSize3(grids.terrain, gridIndex(50, SHORE - 1), bounds, () => null, 0).cost, 1);
  const inland = { ...bounds, y: SHORE };
  assert.equal(waterOrientationSize3(grids.terrain, gridIndex(50, SHORE), inland, () => null, 0).cost, WATER_ORIENTATION_REFUSED);
});

test("waterside buildings stand on the shore only, and the warship wharves stop at six", () => {
  const grids = riverGrids();
  const state = cityState();
  for (const type of [BuildingType.Dock, BuildingType.Shipwright, BuildingType.FishingWharf, BuildingType.WaterLift, BuildMenuRow.WaterLiftTool]) {
    assert.equal(canPlace(grids, type, 50, SHORE - 1, state).ok, true);
    assert.equal(canPlace(grids, type, 50, SHORE).warning, SiteWarning.scoutAlongRiver);
  }
  for (let id = 1; id <= 6; id++) Object.assign(state.buildings[id], { state: BuildingState.InUse, buildingType: BuildingType.WarshipWharf });
  assert.equal(canPlace(grids, BuildingType.WarshipWharf, 50, SHORE - 1, state).warning, SiteWarning.fullWarshipWharves);
  // The native counter goes down when the lifecycle releases the demolished wharf, not at the demolition.
  state.buildings[6].state = BuildingState.DeletedByPlayer;
  assert.equal(canPlace(grids, BuildingType.WarshipWharf, 50, SHORE - 1, state).warning, SiteWarning.fullWarshipWharves);
  Object.assign(state.buildings[6], { state: BuildingState.Unused, buildingType: 0 });
  assert.equal(canPlace(grids, BuildingType.WarshipWharf, 50, SHORE - 1, state).ok, true);
});

test("a placed dock keeps the map orientation of its shore and covers its 3x3 footprint", () => {
  const grids = riverGrids();
  const state = cityState();
  const result = placeBuilding(grids, state, BuildingType.Dock, 50, SHORE - 1, { [BuildingType.Dock]: { cost: 100, image: 0 } });
  assert.equal(result.ok, true);
  const record = state.buildings[result.id];
  assert.equal(record.orientation, waterPlacementSearch(grids, state, BuildingType.Dock, 50, SHORE - 1).raw);
  for (let dy = 0; dy < 3; dy++) {
    for (let dx = 0; dx < 3; dx++) assert.equal(grids.buildingIds[gridIndex(50 + dx, SHORE - 1 + dy)], result.id);
  }
  assert.equal(state.city.treasury, 4900);
});

test("a ferry landing stands on its 2x2 water search", () => {
  const grids = riverGrids();
  const state = cityState();
  assert.equal(canPlace(grids, BuildingType.FerryLanding, 50, SHORE - 1, state).ok, true);
  assert.equal(canPlace(grids, BuildingType.FerryLanding, 50, SHORE, state).warning, SiteWarning.scoutAlongRiver);
});

test("the commit posts the warning of a refused site and needs the preview route of a landing", async () => {
  const { cityWarningSlots } = await import("../js/sim/cityWarnings.js");
  const grids = riverGrids();
  const state = cityState();
  state.warningGate = { enabled: 1, constructionEnabled: 1, editorActive: 0 };
  state.ferryLink = { ferryState: 0, firstFerry: 0 };
  state.ferryQueues = Array.from({ length: 4 }, () => ({ state: 0, buildingId: 0, passengers: [] }));
  const models = { [BuildingType.FerryLanding]: { cost: 50, image: 0 }, [BuildingType.Dock]: { cost: 100, image: 0 } };
  assert.equal(placeBuilding(grids, state, BuildingType.Dock, 50, SHORE + 5, models).ok, false);
  assert.equal(cityWarningSlots(state)[0].warningId, 25, "native WarningScoutAlongRiverFindSuitableSite");
  state.ferryLandingOk = false;
  state.ferryLinkAccepted = false;
  assert.equal(placeBuilding(grids, state, BuildingType.FerryLanding, 50, SHORE - 1, models).ok, false);
  assert.equal(cityWarningSlots(state)[1].warningId, 68, "native WarningNoValidSpotFerryLanding");
  state.ferryLandingOk = true;
  assert.equal(placeBuilding(grids, state, BuildingType.FerryLanding, 50, SHORE - 1, models).ok, true);
});
