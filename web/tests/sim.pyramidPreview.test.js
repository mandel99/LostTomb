// Tests for the pyramid preview port (js/sim/pyramidPlacement.js): the complex-temple segment walk, the diamond ring
// search, the quarter turn of the city orientation, and the pyramid wiring into canPlace and placeBuilding.
import { groupRuntimeId } from "../js/sim/buildingImages.js";
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  PyramidStyle, PyramidFailure, pyramidPreviewIsAllowed, pyramidHasComplexTemple, pyramidQuarterOf,
  segmentTerminalTile, diamondRingTiles, pyramidFindPlace, pyramidSpecOf, pyramidFootprintTiles,
} from "../js/sim/pyramidPlacement.js";
import { canPlace, placeBuilding } from "../js/sim/construction.js";
import {
  pyramidStyleOfGoals, pyramidPartPlan, pyramidEntryTile, PYRAMID_PREVIEW_SAMPLES,
} from "../js/sim/pyramidPlacement.js";
import { mapGridGeometry, gridIsInside, gridSizeReachesOutside } from "../js/sim/mapGeometry.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/** Terrain bit of a rock tile: a segment reject bit (native reject mask includes it). */
const ROCK = 2;
/** Terrain bit of water (native TerrainFlagWater). */
const WATER = 4;

/** Builds empty grids of the full map size. */
function emptyGrids() {
  const cells = MAP_SIDE * MAP_SIDE;
  return {
    images: new Array(cells).fill(0),
    buildingIds: new Array(cells).fill(0),
    footprints: new Array(cells).fill(0),
    edges: new Array(cells).fill(0),
    terrain: new Array(cells).fill(0),
  };
}

/** Builds a city state with empty building records and the current city set. */
function emptyState(extra = {}) {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let id = 1; id < 20; id++) buildings.push({ id, state: BuildingState.Unused });
  return { buildings, city: { treasury: 1000, resourcesStored: [] }, currentCity: 1, monumentSites: [], ...extra };
}

test("the city orientation maps to the quarter turn used by the sample tables", () => {
  assert.equal(pyramidQuarterOf(0), 0);
  assert.equal(pyramidQuarterOf(2), 1);
  assert.equal(pyramidQuarterOf(4), 2);
  assert.equal(pyramidQuarterOf(6), 3);
});

test("only the non-mastaba styles with a complex temple offset run the complex-temple check", () => {
  assert.equal(pyramidHasComplexTemple(PyramidStyle.pyramid, 3), true);
  assert.equal(pyramidHasComplexTemple(PyramidStyle.pyramid, 0), false);
  assert.equal(pyramidHasComplexTemple(PyramidStyle.mastaba, 3), false);
});

test("a segment walk ends at the first blocked block on two water tiles", () => {
  const grids = emptyGrids();
  const y = 50;
  grids.terrain[gridIndex(60, y)] = ROCK;
  grids.terrain[gridIndex(61, y)] = WATER;
  grids.terrain[gridIndex(61, y + 1)] = WATER;
  assert.equal(segmentTerminalTile(grids, 50, y), gridIndex(60, y));
  grids.terrain[gridIndex(61, y + 1)] = 0;
  assert.equal(segmentTerminalTile(grids, 50, y), 0);
});

test("a segment walk without any reject bit runs out of span and fails", () => {
  assert.equal(segmentTerminalTile(emptyGrids(), 50, 50), 0);
});

test("a complex temple pyramid fails the preview without its segment and reports the complex-temple bit", () => {
  const grids = emptyGrids();
  const spec = { style: PyramidStyle.pyramid, size: 3, orientation: 0, sampleCount: 36 };
  const result = pyramidPreviewIsAllowed(grids, 30, 30, spec);
  assert.equal(result.ok, false);
  assert.equal((result.failureFlags & PyramidFailure.complexTemple) !== 0, true);
});

test("a mastaba on empty ground passes the preview", () => {
  const spec = { style: PyramidStyle.mastaba, size: 0, orientation: 0, sampleCount: 36 };
  assert.equal(pyramidPreviewIsAllowed(emptyGrids(), 30, 30, spec).ok, true);
});

test("the diamond ring search visits the center first and then each ring once", () => {
  const center = gridIndex(100, 100);
  assert.equal(diamondRingTiles(center, 1).length, 1);
  const tiles = diamondRingTiles(center, 2);
  assert.equal(tiles.length, 9);
  assert.deepEqual(tiles[0], { tile: center, x: 100, y: 100 });
  assert.equal(new Set(tiles.map((t) => t.tile)).size, 9);
});

test("the ring search returns the first anchor whose preview passes", () => {
  const grids = emptyGrids();
  const spec = { style: PyramidStyle.mastaba, size: 0, orientation: 0, sampleCount: 36 };
  const found = pyramidFindPlace(grids, gridIndex(100, 100), spec);
  assert.deepEqual(found, { x: 100, y: 100, tile: gridIndex(100, 100) });
  grids.terrain.fill(ROCK);
  assert.equal(pyramidFindPlace(grids, gridIndex(100, 100), spec), null);
});

test("the pyramid spec comes from the scenario style, the size selector and the city orientation", () => {
  assert.equal(pyramidSpecOf(emptyState()), null);
  const spec = pyramidSpecOf(emptyState({ pyramidStyle: PyramidStyle.pyramid, cityOrientation: 6 }));
  assert.deepEqual(spec, { style: 4, size: 4, orientation: 3, sampleCount: 4, geometry: mapGridGeometry() });
});

test("canPlace accepts a pyramid on empty ground and refuses one without a style", () => {
  const grids = emptyGrids();
  assert.equal(canPlace(grids, BuildingType.Pyramid, 30, 30, emptyState()).reason, "unsupported");
  const state = emptyState({ pyramidStyle: PyramidStyle.pyramid, pyramidSize: 0 });
  assert.equal(canPlace(grids, BuildingType.Pyramid, 30, 30, state).ok, true);
  grids.terrain[gridIndex(30, 30)] = ROCK;
  assert.equal(canPlace(grids, BuildingType.Pyramid, 30, 30, state).ok, false);
});

test("placeBuilding registers the pyramid site with its block total", () => {
  const grids = emptyGrids();
  const state = emptyState({ pyramidStyle: PyramidStyle.pyramid, pyramidSize: 0 });
  const result = placeBuilding(grids, state, BuildingType.Pyramid, 30, 30, { [BuildingType.Pyramid]: { cost: 0 } });
  assert.equal(result.ok, true);
  assert.equal(state.buildings[result.id].buildingType, BuildingType.Pyramid);
  assert.equal(state.monumentSites.length, 1);
});

test("the pyramid footprint lists each part's 2x2 block once and stays on the map", () => {
  const tiles = pyramidFootprintTiles(30, 30, { style: PyramidStyle.pyramid, size: 0 });
  assert.equal(tiles.some((t) => t.x === 30 && t.y === 30), true);
  assert.equal(new Set(tiles.map((t) => t.y * MAP_SIDE + t.x)).size, tiles.length);
  assert.deepEqual(pyramidFootprintTiles(0, 0, { style: PyramidStyle.pyramid, size: 4 }).filter((t) => t.x < 0 || t.y < 0), []);
});

test("the pyramid style comes from the scenario goal ids, the pyramid by default", () => {
  assert.equal(pyramidStyleOfGoals([0, 0, 0]), PyramidStyle.pyramid);
  assert.equal(pyramidStyleOfGoals([21, 0, 0]), PyramidStyle.pyramid);
  assert.equal(pyramidStyleOfGoals([2, 0, 0]), PyramidStyle.bent);
  assert.equal(pyramidStyleOfGoals([0, 7, 0]), PyramidStyle.mudbrick);
  assert.equal(pyramidStyleOfGoals([0, 0, 9]), PyramidStyle.stepped);
  assert.equal(pyramidStyleOfGoals([18, 0, 0]), PyramidStyle.mastaba);
  assert.equal(pyramidStyleOfGoals(undefined), PyramidStyle.pyramid);
});

test("the diamond bounds follow the native MapGridInitialize for the full grid and a smaller map", () => {
  assert.deepEqual(mapGridGeometry(), { xMin: 0, yMin: 0, xMax: 227, yMax: 227, xCenter: 113, yCenter: 113 });
  assert.deepEqual(mapGridGeometry(100, 80), { xMin: 64, yMin: 74, xMax: 163, yMax: 153, xCenter: 113, yCenter: 113 });
});

test("the diamond membership and the size-3 edge test match the native grid geometry", () => {
  const g = mapGridGeometry();
  assert.equal(gridIsInside(g, 113, 113), true);
  assert.equal(gridIsInside(g, 2, 100), false);
  // Native edge line: x + y reaches xMin + yCenter (113) in the upper-left quadrant.
  assert.equal(gridSizeReachesOutside(g, 57, 56, 3), true);
  assert.equal(gridSizeReachesOutside(g, 100, 100, 3), false);
  // A tile outside the diamond itself reports false (native MapGridSizeReachesOutside).
  assert.equal(gridSizeReachesOutside(g, 2, 100, 3), false);
});

test("pyramid sample count is the native previewCount of four samples", () => {
  assert.equal(PYRAMID_PREVIEW_SAMPLES, 4);
});

test("the part plan lists every part anchor and its 2 x 2 tiles, with the entry tile of the size variant", () => {
  const plan = pyramidPartPlan(30, 30, { style: PyramidStyle.pyramid, size: 0 });
  assert.equal(plan.parts.length, 16);
  assert.deepEqual(plan.parts[0], { part: 0, x: 30, y: 30, tiles: [
    { x: 30, y: 30 }, { x: 31, y: 30 }, { x: 30, y: 31 }, { x: 31, y: 31 },
  ], layers: plan.parts[0].layers });
  const root = gridIndex(30, 30);
  assert.equal(pyramidEntryTile(root, { style: PyramidStyle.pyramid, size: 0 }), root + 1368);
  assert.deepEqual(plan.entry, { x: (root + 1368) % MAP_SIDE, y: Math.trunc((root + 1368) / MAP_SIDE) });
  assert.equal(pyramidEntryTile(root, { style: PyramidStyle.mastaba, size: 4 }), null);
});

test("placeBuilding writes a record and footprint for every pyramid part and the entry tile", () => {
  const grids = emptyGrids();
  const state = emptyState({ pyramidStyle: PyramidStyle.pyramid, pyramidSize: 0 });
  const result = placeBuilding(grids, state, BuildingType.Pyramid, 30, 30, { [BuildingType.Pyramid]: { cost: 0 } });
  assert.equal(result.ok, true);
  const plan = pyramidPartPlan(30, 30, { style: PyramidStyle.pyramid, size: 0 });
  plan.parts.forEach((part, k) => {
    const record = state.buildings[result.id + k];
    assert.equal(record.buildingType, BuildingType.Pyramid);
    assert.equal(record.subtype, k);
    assert.equal(record.x, part.x);
    assert.equal(record.y, part.y);
    assert.equal(record.nextPartBuildingId, k + 1 < plan.parts.length ? result.id + k + 1 : 0);
    for (const tile of part.tiles) assert.equal(grids.buildingIds[gridIndex(tile.x, tile.y)], result.id + k);
  });
  const entryId = result.id + plan.parts.length;
  assert.equal(state.buildings[entryId].buildingType, BuildingType.PyramidEntryTile);
  assert.equal(state.buildings[entryId].subtype, result.id);
  assert.equal(grids.buildingIds[gridIndex(plan.entry.x, plan.entry.y)], entryId);
});

test("the pyramid entry tile takes its own image group, not a model image", () => {
  const grids = emptyGrids();
  const imageTags = Array.from({ length: 1000 }, (_, i) => ({ library: "L", imageIndex: i }));
  const spriteSlotContext = { imageTags, runtimeImages: [{ name: "L", first: 0, skip: 0, count: 1000, last: 999 }] };
  const state = emptyState({ pyramidStyle: PyramidStyle.pyramid, pyramidSize: 0, spriteSlotContext });
  const result = placeBuilding(grids, state, BuildingType.Pyramid, 30, 30, { [BuildingType.Pyramid]: { cost: 0 } });
  assert.equal(result.ok, true);
  const { entry } = pyramidPartPlan(30, 30, { style: PyramidStyle.pyramid, size: 0 });
  assert.equal(grids.images[gridIndex(entry.x, entry.y)], groupRuntimeId(spriteSlotContext, 497));
});

test("the part plan covers the preview tiles in every map column", () => {
  // Columns past the middle of the grid once moved to the next row, so a small mastaba left the map.
  for (const x of [40, 113, 114, 124, 180]) {
    const spec = { style: PyramidStyle.mastaba, size: 0, orientation: 0, sampleCount: PYRAMID_PREVIEW_SAMPLES };
    const tiles = pyramidPartPlan(x, 114, spec).parts.flatMap((part) => part.tiles);
    assert.deepEqual(tiles, pyramidFootprintTiles(x, 114, spec));
  }
});
