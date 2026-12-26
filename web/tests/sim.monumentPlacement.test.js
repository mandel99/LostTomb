// Tests for the monument placement (js/sim/monumentPlacement.js): terrain masks, the lighthouse and sun temple part
// tables, site validity through canPlace and placeBuilding, and the site registration with monuments.js.
import { monumentDefinitionForBuilding } from "../js/sim/monumentSlots.js";
import { existingMonumentWarning, refusedSiteWarnings } from "../js/sim/monumentCommit.js";
import { mausoleumPartDescribe } from "../js/sim/mausoleumParts.js";
import { mausoleumRepositionPart } from "../js/sim/monumentImages.js";
import { refreshRotatedBuildingImages } from "../js/sim/rotatedBuildings.js";
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MonumentTerrain, PLACEMENT_BLOCKED_MASK, MONUMENT_BLOCKED_MASK, LIGHTHOUSE_PARTS, SUN_TEMPLE_PARTS, SUN_TEMPLE_STONE,
  monumentFootprint, checkMonumentSite, registerMonumentSite, isMonumentPlacementType,
  SMALL_OBELISK_PARTS, LARGE_OBELISK_PARTS, OBELISK_BLOCKED_MASK, SMALL_OBELISK_STONE, LARGE_OBELISK_STONE,
  monumentStockCovers, withdrawMonumentStone, oneObeliskAtATimeBlocks,
} from "../js/sim/monumentPlacement.js";
import {
  PyramidStyle, PyramidFailure, pyramidPartCount, pyramidPieceOffset, pyramidStrip, pyramidSampleOffset,
  pyramidPartLayout, pyramidBlockTotal, pyramidPreviewIsAllowed, registerPyramidSite,
} from "../js/sim/pyramidPlacement.js";
import { PYRAMID_PART_COUNTS, MASTABA_PART_COUNTS, PYRAMID_PIECE_OFFSETS, PYRAMID_PART_LAYOUTS } from "../js/sim/pyramidPlacementData.js";
import { TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";
import { canPlace, placeBuilding } from "../js/sim/construction.js";
import { undoRecordOf } from "../js/sim/undoArming.js";
import { checkPlacement } from "../js/sim/constructionRequirements.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { yardStockOf } from "../js/sim/storage.js";
import { addNativeYard } from "./storageFixture.js";
import { MonumentKind } from "../js/sim/monuments.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;

/** Builds an empty grid object with the arrays placeBuilding writes. */
function emptyGrids() {
  return {
    images: new Array(CELLS).fill(0),
    buildingIds: new Array(CELLS).fill(0),
    footprints: new Array(CELLS).fill(0),
    edges: new Array(CELLS).fill(0),
    terrain: new Array(CELLS).fill(0),
    random: new Array(CELLS).fill(0),
  };
}

/** Builds a grid object whose every tile is rock, the base a lighthouse needs. */
function rockGrids() {
  const grids = emptyGrids();
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) grids.terrain[gridIndex(x, y)] = MonumentTerrain.rock;
  }
  grids.terrain[gridIndex(12, 16)] = 0; // the lighthouse tower tile of an anchor at (10, 10) must be free
  return grids;
}

/** Builds a city state with a few unused building records and enough treasury. */
function emptyState() {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let id = 1; id < 200; id++) buildings.push({ id, state: BuildingState.Unused });
  return { buildings, city: { treasury: 1000, resourcesStored: [] }, currentCity: 1, monumentSites: [], onEvent: null };
}

test("terrain masks match the native placement masks", () => {
  assert.equal(PLACEMENT_BLOCKED_MASK, 4278179695);
  assert.equal(MONUMENT_BLOCKED_MASK, 4278179694);
  assert.equal(MONUMENT_BLOCKED_MASK & MonumentTerrain.tree, 0);
  assert.equal(PLACEMENT_BLOCKED_MASK & MonumentTerrain.shrub, 0);
});

test("lighthouse part table keeps the native offsets and sizes", () => {
  assert.deepEqual(LIGHTHOUSE_PARTS.map((p) => [p.dx, p.dy, p.size, p.kind]), [[0, 0, 6, 0], [2, 6, 1, 1]]);
  assert.equal(isMonumentPlacementType(BuildingType.Lighthouse), true);
  assert.equal(isMonumentPlacementType(BuildingType.Pyramid), false);
});

test("footprint lists the square part and the tower tile in order", () => {
  const parts = monumentFootprint(BuildingType.Lighthouse, 10, 20);
  assert.equal(parts.length, 2);
  assert.equal(parts[0].tiles.length, 36);
  assert.deepEqual(parts[0].tiles[0], { x: 10, y: 20 });
  assert.deepEqual(parts[0].tiles[35], { x: 15, y: 25 });
  assert.deepEqual(parts[1].tiles, [{ x: 12, y: 26 }]);
  assert.deepEqual(monumentFootprint(BuildingType.Pyramid, 10, 20), []);
});

test("site is valid on clear land and refused at the map margin", () => {
  const grids = rockGrids();
  assert.deepEqual(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10), { ok: true, reason: null });
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 2, 10).reason, "outside-map");
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 222, 10).reason, "outside-map");
  assert.equal(checkMonumentSite(grids, BuildingType.Pyramid, 10, 10).reason, "unsupported");
});

test("rock is required under the base and the tower tile must be free", () => {
  const grids = rockGrids();
  grids.terrain[gridIndex(11, 11)] = MonumentTerrain.tree;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
  grids.terrain[gridIndex(11, 11)] = MonumentTerrain.rock;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).ok, true);
  grids.terrain[gridIndex(12, 16)] = MonumentTerrain.rock;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
  grids.terrain[gridIndex(12, 16)] = MonumentTerrain.rock | MonumentTerrain.shrub;
  assert.equal(checkMonumentSite(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
});

test("canPlace and checkPlacement use the monument parts", () => {
  const grids = rockGrids();
  assert.equal(canPlace(grids, BuildingType.Lighthouse, 10, 10).ok, true);
  assert.equal(checkPlacement(grids, null, BuildingType.Lighthouse, 10, 10).ok, true);
  grids.terrain[gridIndex(14, 14)] = MonumentTerrain.building;
  assert.equal(canPlace(grids, BuildingType.Lighthouse, 10, 10).reason, "terrain");
  assert.equal(checkPlacement(grids, null, BuildingType.Lighthouse, 10, 10).ok, false);
});

test("placeBuilding writes every monument part and registers the site", () => {
  const grids = rockGrids();
  const state = emptyState();
  const models = { [BuildingType.Lighthouse]: { cost: 50, stoneNeeded: 30 } };
  const result = placeBuilding(grids, state, BuildingType.Lighthouse, 10, 10, models);
  assert.equal(result.ok, true);
  assert.equal(state.city.treasury, 950);
  assert.equal(state.buildings[result.id].size, 6);
  assert.equal(grids.buildingIds[gridIndex(15, 15)], result.id);
  assert.equal(grids.buildingIds[gridIndex(12, 16)], result.id + 1);
  assert.equal(grids.buildingIds[gridIndex(16, 16)], 0);
  assert.equal(grids.edges[gridIndex(10, 15)] !== 0, true);
  assert.equal(state.monumentSites.length, 1);
  assert.equal(state.monumentSites[0].kind, MonumentKind.lighthouse);
  assert.equal(state.monumentSites[0].stoneNeeded, 30);
  assert.equal(state.monumentSites[0].buildingId, result.id);
});

test("placeBuilding refuses a blocked monument without writing", () => {
  const grids = rockGrids();
  const state = emptyState();
  grids.terrain[gridIndex(10, 10)] = MonumentTerrain.tree;
  const result = placeBuilding(grids, state, BuildingType.Lighthouse, 10, 10, null);
  assert.equal(result.ok, false);
  assert.equal(result.reason, "terrain");
  assert.equal(state.city.treasury, 1000);
  assert.equal(grids.buildingIds[gridIndex(12, 12)], 0);
  assert.equal(state.monumentSites.length, 0);
});

test("registerMonumentSite needs a positive stone count", () => {
  const state = { monumentSites: [] };
  assert.equal(registerMonumentSite(state, BuildingType.Lighthouse, 3, null), null);
  assert.equal(registerMonumentSite(state, BuildingType.Lighthouse, 3, { [BuildingType.Lighthouse]: { stoneNeeded: 0 } }), null);
  assert.equal(registerMonumentSite(state, BuildingType.Pyramid, 3, { [BuildingType.Pyramid]: { stoneNeeded: 5 } }), null);
  assert.equal(registerMonumentSite(state, BuildingType.Lighthouse, 3, { [BuildingType.Lighthouse]: { stoneNeeded: 5 } }).stoneNeeded, 5);
  assert.equal(state.monumentSites.length, 1);
});

test("sun temple part table keeps the native 100 parts in order", () => {
  assert.equal(SUN_TEMPLE_PARTS.length, 100);
  assert.deepEqual([SUN_TEMPLE_PARTS[0].dx, SUN_TEMPLE_PARTS[0].dy, SUN_TEMPLE_PARTS[0].size], [-3, -8, 5]);
  assert.deepEqual([SUN_TEMPLE_PARTS[1].dx, SUN_TEMPLE_PARTS[1].dy, SUN_TEMPLE_PARTS[1].size], [0, 0, 2]);
  assert.deepEqual([SUN_TEMPLE_PARTS[99].dx, SUN_TEMPLE_PARTS[99].dy, SUN_TEMPLE_PARTS[99].size], [-1, 9, 3]);
  assert.equal(SUN_TEMPLE_PARTS.reduce((sum, p) => sum + p.size * p.size, 0), 135);
  assert.equal(SUN_TEMPLE_STONE, 220);
  assert.equal(isMonumentPlacementType(BuildingType.SunTemple), true);
});

test("sun temple footprint covers every part and its site rule ignores shrub but not buildings", () => {
  const parts = monumentFootprint(BuildingType.SunTemple, 60, 60);
  assert.equal(parts.length, 100);
  assert.deepEqual(parts[0].tiles[0], { x: 57, y: 52 });
  const grids = emptyGrids();
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).ok, true);
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 10).reason, "outside-map");
  grids.terrain[gridIndex(57, 52)] = MonumentTerrain.shrub;
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).ok, true);
  grids.terrain[gridIndex(57, 52)] = MonumentTerrain.tree;
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).ok, true);
  grids.terrain[gridIndex(57, 52)] = MonumentTerrain.building;
  assert.equal(checkMonumentSite(grids, BuildingType.SunTemple, 60, 60).reason, "terrain");
});

test("placeBuilding registers a sun temple site with the native stone", () => {
  const grids = emptyGrids();
  const state = emptyState();
  assert.equal(placeBuilding(grids, state, BuildingType.SunTemple, 60, 60, null).reason, "stone");
  addYard(state, 300, 22000, ResourceId.Sandstone);
  const result = placeBuilding(grids, state, BuildingType.SunTemple, 60, 60, null);
  assert.equal(result.ok, true);
  assert.equal(grids.buildingIds[gridIndex(57, 52)], result.id);
  assert.equal(state.buildings[result.id + 99].subtype, 99);
  assert.equal(state.buildings[result.id + 1].prevPartBuildingId, result.id);
  assert.equal(state.monumentSites.length, 1);
  assert.equal(state.monumentSites[0].kind, MonumentKind.sunTemple);
  assert.equal(state.monumentSites[0].stoneNeeded, 220);
});

test("obelisk part tables are one square part each, sized 3 and 5 tiles", () => {
  assert.deepEqual(SMALL_OBELISK_PARTS.map((p) => [p.dx, p.dy, p.size]), [[0, 0, 3]]);
  assert.deepEqual(LARGE_OBELISK_PARTS.map((p) => [p.dx, p.dy, p.size]), [[0, 0, 5]]);
  assert.equal(SMALL_OBELISK_STONE, 10000);
  assert.equal(LARGE_OBELISK_STONE, 20000);
  assert.equal(isMonumentPlacementType(BuildingType.SmallObelisk), true);
  assert.equal(isMonumentPlacementType(BuildingType.LargeObelisk), true);
  assert.equal(OBELISK_BLOCKED_MASK, (~(
    MonumentTerrain.groundwater | MonumentTerrain.meadow | MonumentTerrain.wellAccess | MonumentTerrain.irrigated
  )) >>> 0);
});

test("obelisk site refuses shrub and floodplain but allows meadow and groundwater", () => {
  const grids = emptyGrids();
  assert.equal(checkMonumentSite(grids, BuildingType.LargeObelisk, 10, 10).ok, true);
  assert.equal(checkMonumentSite(grids, BuildingType.LargeObelisk, 2, 10).reason, "outside-map");
  grids.terrain[gridIndex(12, 12)] = MonumentTerrain.shrub;
  assert.equal(checkMonumentSite(grids, BuildingType.LargeObelisk, 10, 10).reason, "terrain");
  grids.terrain[gridIndex(12, 12)] = MonumentTerrain.meadow | MonumentTerrain.groundwater;
  assert.equal(checkMonumentSite(grids, BuildingType.LargeObelisk, 10, 10).ok, true);
  grids.terrain[gridIndex(12, 12)] = 65536;
  assert.equal(checkMonumentSite(grids, BuildingType.LargeObelisk, 10, 10).reason, "terrain");
});

/**
 * Adds a native storage yard that holds granite in its first bay and counts it in the city's stored totals, as the
 * yards of the city hold the stone monuments take.
 * @param {Object} state city state
 * @param {number} id id of the root record (the eight bays follow it)
 * @param {number} amount goods in the first bay
 * @param {number} resource resource id
 * @returns {void}
 */
function addYard(state, id, amount, resource) {
  // A bay holds 400 at most, so the goods fill as many yards of eight bays as they need.
  for (let left = amount, root = id; left > 0; root += 9) {
    const bays = [];
    for (let bay = 0; bay < 8 && left > 0; bay++, left -= 400) bays.push({ resource, amount: Math.min(left, 400) });
    addNativeYard(state, root, { storageId: 0 }, bays);
  }
  state.city.resourcesStored = state.city.resourcesStored?.length ? state.city.resourcesStored : new Array(36).fill(0);
  state.city.storageSpace ??= new Array(36).fill(0);
  state.city.resourcesStored[resource] += amount;
}

/**
 * Adds a storage yard with granite.
 * @param {Object} state city state
 * @param {number} id id of the root record
 * @param {number} amount granite in the first bay
 * @returns {void}
 */
function addGraniteYard(state, id, amount) {
  addYard(state, id, amount, ResourceId.Granite);
}

test("placeBuilding writes the small obelisk footprint, charges the cost and makes no stone site", () => {
  const grids = emptyGrids();
  const state = emptyState();
  addGraniteYard(state, 100, 10000);
  const result = placeBuilding(grids, state, BuildingType.SmallObelisk, 20, 20, { [BuildingType.SmallObelisk]: { cost: 30 } });
  assert.equal(result.ok, true);
  assert.equal(state.buildings[result.id].size, 3);
  assert.equal(grids.buildingIds[gridIndex(22, 22)], result.id);
  assert.equal(grids.buildingIds[gridIndex(23, 23)], 0);
  assert.equal(state.city.treasury, 970);
  assert.equal(state.buildings[101].storedAmount, 0);
  assert.equal(state.monumentSites.length, 0);
});

test("obelisks need the granite held in the storage yards and withdraw it from them at placement", () => {
  const grids = emptyGrids();
  const state = emptyState();
  assert.equal(canPlace(grids, BuildingType.LargeObelisk, 20, 20, state).ok, true, "the preview does not look at the goods");
  assert.equal(placeBuilding(grids, state, BuildingType.LargeObelisk, 20, 20, null).reason, "stone");
  addGraniteYard(state, 100, 19900);
  assert.equal(monumentStockCovers(state, BuildingType.LargeObelisk), false);
  addGraniteYard(state, 200, 100);
  assert.equal(canPlace(grids, BuildingType.LargeObelisk, 20, 20, state).ok, true);
  assert.equal(withdrawMonumentStone(state, BuildingType.LargeObelisk), 20000);
  assert.equal(state.undoTimer.costs[ResourceId.Granite], 20000, "an undo gives the granite back");
  assert.equal(yardStockOf(state, ResourceId.Granite), 0);
  assert.equal(monumentStockCovers(null, BuildingType.LargeObelisk), true);
  assert.equal(withdrawMonumentStone(state, BuildingType.Lighthouse), 0);
});

test("one obelisk at a time: a second obelisk waits until the first is finished", () => {
  const grids = emptyGrids();
  const state = emptyState();
  addGraniteYard(state, 100, 30000);
  state.goalDefinitionIds = [22, 23, 0];
  const first = placeBuilding(grids, state, BuildingType.SmallObelisk, 20, 20, null);
  assert.equal(first.ok, true);
  assert.equal(oneObeliskAtATimeBlocks(state, BuildingType.LargeObelisk), false, "the rule reads records in use, not a created one");
  // The next lifecycle step turns the created record into one in use.
  state.buildings[first.id].state = BuildingState.InUse;
  assert.equal(oneObeliskAtATimeBlocks(state, BuildingType.LargeObelisk), true);
  const second = placeBuilding(grids, state, BuildingType.LargeObelisk, 60, 60, null);
  assert.equal(second.ok, false);
  assert.equal(second.reason, "one-obelisk");
  assert.equal(yardStockOf(state, ResourceId.Granite), 20000);
  assert.equal(oneObeliskAtATimeBlocks(state, BuildingType.Lighthouse), false);
  assert.deepEqual(state.city.monumentBuildingIds, [first.id, 0, 0]);
  assert.equal(state.buildings[first.id].pyramidWorkPhase, 33);
  state.buildings[first.id].pyramidWorkPhase = 100;
  assert.equal(oneObeliskAtATimeBlocks(state, BuildingType.LargeObelisk), false);
  assert.equal(placeBuilding(grids, state, BuildingType.LargeObelisk, 60, 60, null).ok, true);
  const other = emptyState();
  other.buildings[1] = { id: 1, state: BuildingState.InUse, player: 2, buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 33 };
  assert.equal(oneObeliskAtATimeBlocks(other, BuildingType.SmallObelisk), false);
});

test("pyramid and mastaba tables match the native counts, offsets, layouts and totals", () => {
  assert.deepEqual(PYRAMID_PART_COUNTS, [16, 36, 64, 100, 144]);
  assert.deepEqual(MASTABA_PART_COUNTS, [10, 21, 36]);
  assert.equal(pyramidPartCount(PyramidStyle.pyramid, 4), 144);
  assert.equal(pyramidPartCount(PyramidStyle.mastaba, 2), 36);
  assert.equal(PYRAMID_PIECE_OFFSETS.length, 144);
  assert.equal(pyramidPieceOffset(PyramidStyle.pyramid, 1), 2);
  assert.deepEqual(pyramidStrip(PyramidStyle.pyramid, 4), { count: 24, offset: 3182 });
  assert.deepEqual(pyramidStrip(PyramidStyle.mastaba, 0), { count: 4, offset: 1366 });
  assert.equal(pyramidSampleOffset(1, 1), -1);
  assert.equal(pyramidBlockTotal(PyramidStyle.pyramid, 4), 3048);
  assert.equal(pyramidBlockTotal(PyramidStyle.stepped, 0), 120);
  assert.equal(pyramidBlockTotal(PyramidStyle.mastaba, 2), 373);
  assert.equal(pyramidBlockTotal(0, 0), 0);
  assert.deepEqual(pyramidPartLayout(PyramidStyle.pyramid, 0, 0), { kind: 0, layers: 1 });
  assert.deepEqual(pyramidPartLayout(PyramidStyle.pyramid, 0, 1), { kind: 3, layers: 1 });
  assert.equal(PYRAMID_PART_LAYOUTS[4].length, 144);
  assert.equal(pyramidPartLayout(PyramidStyle.pyramid, 0, 144), null);
});

test("pyramid preview passes on clear land and reports sample, strip and outside failures", () => {
  const grids = emptyGrids();
  const spec = { style: PyramidStyle.pyramid, size: 0, orientation: 0, sampleCount: 4 };
  assert.deepEqual(pyramidPreviewIsAllowed(grids, 100, 100, spec), { ok: true, failureFlags: 0, outside: false });
  const center = gridIndex(100, 100);
  grids.terrain[center] = MonumentTerrain.building;
  assert.equal(pyramidPreviewIsAllowed(grids, 100, 100, spec).failureFlags, PyramidFailure.sample);
  grids.terrain[center] = 0;
  const stripTile = center + pyramidStrip(PyramidStyle.pyramid, 0).offset;
  grids.terrain[stripTile] = MonumentTerrain.rock;
  assert.deepEqual(pyramidPreviewIsAllowed(grids, 100, 100, spec), { ok: false, failureFlags: PyramidFailure.strip, outside: false });
  grids.terrain[stripTile] = TERRAIN_ROAD;
  assert.equal(pyramidPreviewIsAllowed(grids, 100, 100, spec).ok, true);
  // Native diamond edge of the full grid: (57, 56) lies on the edge line, so its size-3 square reaches outside.
  assert.deepEqual(pyramidPreviewIsAllowed(grids, 57, 56, spec), { ok: false, failureFlags: 0, outside: true });
  // (2, 100) lies off the diamond, which the native MapGridSizeReachesOutside reports as not reaching outside.
  assert.deepEqual(pyramidPreviewIsAllowed(grids, 2, 100, spec), { ok: true, failureFlags: 0, outside: false });
});

test("pyramids and mastabas register a site with their block total", () => {
  const state = { monumentSites: [] };
  const pyramid = registerPyramidSite(state, 5, { style: PyramidStyle.pyramid, size: 0 });
  assert.equal(pyramid.kind, MonumentKind.pyramid);
  assert.equal(pyramid.stoneNeeded, 216);
  const mastaba = registerPyramidSite(state, 6, { style: PyramidStyle.mastaba, size: 0 });
  assert.equal(mastaba.kind, MonumentKind.mastaba);
  assert.equal(mastaba.stoneNeeded, 55);
  assert.equal(registerPyramidSite(state, 7, { style: 0, size: 0 }), null);
  assert.equal(state.monumentSites.length, 2);
});

test("the sun temple keeps the monument slot in every part", () => {
  const grids = emptyGrids();
  const state = emptyState();
  addYard(state, 300, 22000, ResourceId.Sandstone);
  const definition = monumentDefinitionForBuilding({ ...state, buildings: [null, { buildingType: BuildingType.SunTemple }] }, 1);
  state.goalDefinitionIds = [0, definition, 0];
  const { id } = placeBuilding(grids, state, BuildingType.SunTemple, 60, 60, null);
  assert.equal(state.city.monumentBuildingIds[1], id);
  assert.equal(state.buildings[id].sunTempleVariant, 1);
  assert.equal(state.buildings[id + 99].sunTempleVariant, 1);
  assert.equal(yardStockOf(state, ResourceId.Sandstone), 0);
});

test("every part of a sun temple is allocated on its own and joins the undo list", () => {
  const grids = emptyGrids();
  const state = emptyState();
  const firstSerial = 40;
  state.allocation = { nextSerial: firstSerial };
  addYard(state, 300, 22000, ResourceId.Sandstone);
  const definition = monumentDefinitionForBuilding({ ...state, buildings: [null, { buildingType: BuildingType.SunTemple }] }, 1);
  state.goalDefinitionIds = [0, definition, 0];
  const { id } = placeBuilding(grids, state, BuildingType.SunTemple, 60, 60, null);
  const parts = state.buildings.slice(id, id + SUN_TEMPLE_PARTS.length);
  // Native BuildingAllocate runs for every part: the next serial number and the starting sentiment.
  assert.deepEqual(parts.map((part) => part.serialNumber), parts.map((_, k) => firstSerial + k));
  assert.equal(parts.every((part) => part.houseSentiment === 50), true);
  assert.deepEqual([parts[0].prevPartBuildingId, parts[0].nextPartBuildingId], [0, id + 1]);
  assert.deepEqual([parts.at(-1).prevPartBuildingId, parts.at(-1).nextPartBuildingId], [id + parts.length - 2, 0]);
  // Native MapBuildingUndoCapture: the root and every further part, each copied before the next part is linked to it.
  const undo = undoRecordOf(state);
  assert.deepEqual(Array.from(undo.ids.slice(0, parts.length)), parts.map((_, k) => id + k));
  assert.deepEqual([undo.snapshot[1].subtype, undo.snapshot[1].prevPartBuildingId, undo.snapshot[1].nextPartBuildingId], [1, id, 0]);
  assert.equal(undo.snapshot[1].sunTempleVariant, 1);
});

test("a refused monument site names its own warning and an unfinished library refuses the next one in the scanned ids", () => {
  assert.deepEqual(refusedSiteWarnings(BuildingType.Lighthouse), [249, 273]);
  assert.deepEqual(refusedSiteWarnings(BuildingType.SmallRoyalTomb), [272, 273]);
  assert.deepEqual(refusedSiteWarnings(BuildingType.Pyramid, 2), [214]);
  assert.deepEqual(refusedSiteWarnings(BuildingType.Caesareum), [2]);
  const library = { state: BuildingState.InUse, buildingType: BuildingType.AlexandriaLibrary, subtype: 0, monumentStage: 1 };
  assert.equal(existingMonumentWarning({ buildings: [null, library] }, BuildingType.AlexandriaLibrary), 243);
  assert.equal(existingMonumentWarning({ buildings: [null, { ...library, monumentStage: 21 }] }, BuildingType.AlexandriaLibrary), 0);
  const late = new Array(30).fill(null);
  late[26] = library;
  assert.equal(existingMonumentWarning({ buildings: late }, BuildingType.AlexandriaLibrary), 0);
});

test("a view turn places the mausoleum parts again and takes the walkers along", () => {
  const grids = emptyGrids();
  const state = emptyState();
  Object.assign(state, { grids, walkers: [null] });
  addYard(state, 300, 24000, ResourceId.Sandstone);
  const { id } = placeBuilding(grids, state, BuildingType.Mausoleum, 80, 80, null);
  assert.equal(state.buildings[id].originX, 80);
  const moved = state.buildings.slice(id, id + 116).find((part) => {
    const turned = mausoleumPartDescribe(part.subtype, 4, 2);
    const placed = mausoleumPartDescribe(part.subtype, 0, 2);
    return turned.dx !== placed.dx || turned.dy !== placed.dy;
  });
  moved.mausoleumOrientation = 2;
  moved.monumentWorkerId = 1;
  state.walkers.push({ id: 1, state: 1, type: 85, actionState: 27, roamLength: 5, x: 70, y: 70, gridOffset: gridIndex(70, 70) });
  mausoleumRepositionPart(state, grids, null, state.buildings.indexOf(moved), 4);
  const expected = mausoleumPartDescribe(moved.subtype, 4, 2);
  assert.deepEqual([moved.x, moved.y], [80 + expected.dx, 80 + expected.dy]);
  assert.deepEqual([state.walkers[1].destinationX, state.walkers[1].destinationY, state.walkers[1].roamLength], [moved.x, moved.y, 0]);
});

test("the last image step of a load sends the walkers of a mausoleum part to it again", () => {
  const grids = emptyGrids();
  const state = emptyState();
  Object.assign(state, { grids, walkers: [null] });
  addYard(state, 300, 24000, ResourceId.Sandstone);
  const { id } = placeBuilding(grids, state, BuildingType.Mausoleum, 80, 80, null);
  const part = state.buildings[id];
  const place = [part.x, part.y];
  part.monumentWorkerId = 1;
  state.walkers.push({ id: 1, state: 1, type: 85, actionState: 27, roamLength: 5, x: 70, y: 70, gridOffset: gridIndex(70, 70) });
  refreshRotatedBuildingImages(null, state, grids, 0);
  assert.deepEqual([part.x, part.y], place, "the part stands where it stood");
  assert.deepEqual([state.walkers[1].destinationX, state.walkers[1].destinationY, state.walkers[1].roamLength], [...place, 0]);
});
