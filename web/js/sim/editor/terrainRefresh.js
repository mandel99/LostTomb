/**
 * Image refreshes after an editor stroke (native editor/TerrainRefresh.c, MapRefreshPaintedRegion and
 * simulation/FloodEditorRefresh.c). Rectangles are in map tiles; the shared image passes take grid tiles.
 */
import { EditorTool } from "../buildMenu.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { refreshRoadRegion } from "../construction.js";
import { updateDeepWater } from "../deepWater.js";
import { buildFloodLists, floodListsOf } from "../floodBuild.js";
import { refreshFloodplainImages } from "../floodplainImages.js";
import { refreshChannelRegion } from "../imageRefresh.js";
import { groupRuntimeId } from "../buildingImages.js";
import { resetMatchRecords } from "../imageContextMatch.js";
import { sweepOfState } from "../mapSweep.js";
import { refreshRoadImages, refreshSurfaceImages } from "../rotationImages.js";
import { attachSurfaceBounds } from "../surfaceBounds.js";
import { FAULT_MATCH } from "../surfaceMatchTables.js";
import {
  MEADOW_GROUP, refreshDuneImages, refreshDuneRegion, refreshEmptyGround, refreshFaultImages, refreshMarshImages, refreshMeadowImages,
  refreshRockImages, refreshTreeImages, refreshWaterShoreImages, surroundOf,
} from "../surfaceImages.js";
import {
  geometryOf, normalizeFloodplainAll, rebuildFertility, refreshFertilityAll, refreshFertilityRegion,
} from "../waterRevalidation.js";
import { CANAL_BRUSH } from "./editorIds.js";

/** Tiles around a rectangle whose deep water is worked out again before its shore images (native MapRefreshWater). */
const DEEP_WATER_MARGIN = 5;
/** Extra tiles of the meadow pass around a stroke. */
const MEADOW_MARGIN = 4;

/**
 * Passes of each brush in the native order. A name with "All" draws the whole map; "Around" widens the rectangle by a tile.
 */
const PASSES = Object.freeze({
  clear: ["water", "marsh", "faults", "rocks", "dunes", "empty", "floodplain", "roadsAround", "channelsAround", "meadow"],
  trees: ["water", "marsh", "floodplain", "faults", "dunes", "rocks", "trees"],
  water: ["water", "marsh", "floodplain", "faults", "dunes", "rocks", "roadsAround", "channelsAround"],
  rock: ["water", "marsh", "floodplain", "faults", "rocks", "dunes"],
  dune: ["water", "marsh", "floodplain", "faults", "rocks", "dunesAll"],
  meadow: ["water", "marsh", "floodplain", "faults", "rocks", "dunes", "meadow"],
  marsh: ["water", "floodplain", "faults", "rocks", "dunes", "marsh"],
  floodplain: ["empty", "water", "marsh", "floodplain", "faults", "rocks", "dunes", "roadsAround", "channelsAround"],
  road: ["water", "marsh", "floodplain", "faults", "rocks", "dunes", "roadsAll"],
  canal: ["floodplain", "waterAround", "marsh", "faults", "rocks", "dunes", "channelsAll"],
  elevation: ["water", "marsh", "floodplain", "trees", "meadow", "faults", "rocks", "empty"],
  painted: ["water", "marsh", "faults", "rocks", "dunes", "emptyExact", "floodplain", "roadsAround", "channelsAround", "meadow"],
});

/** Pass list of each construction tool. */
const TOOL_PASSES = Object.freeze({
  [EditorTool.Clear]: PASSES.clear, [EditorTool.Trees]: PASSES.trees, [EditorTool.Water]: PASSES.water,
  [EditorTool.Shrub]: PASSES.rock, [EditorTool.Rock]: PASSES.rock, [EditorTool.OreRock]: PASSES.rock,
  [EditorTool.SecondOreRock]: PASSES.rock, [EditorTool.ThirdOreRock]: PASSES.rock, [EditorTool.MonumentRock]: PASSES.rock,
  [EditorTool.Dune]: PASSES.dune, [EditorTool.Marsh]: PASSES.marsh, [EditorTool.Meadow]: PASSES.meadow,
  [EditorTool.Floodplain]: PASSES.floodplain, [CANAL_BRUSH]: PASSES.canal, [EditorTool.Road]: PASSES.road,
  [EditorTool.RaiseLand]: PASSES.elevation, [EditorTool.LowerLand]: PASSES.elevation, [EditorTool.AccessRamp]: PASSES.elevation,
});

/**
 * Widens a rectangle on every side.
 * @param {{left: number, top: number, right: number, bottom: number}} rect the rectangle
 * @param {number} by tiles added on each side
 * @returns {{left: number, top: number, right: number, bottom: number}} the wider rectangle
 */
export function widened(rect, by) {
  return { left: rect.left - by, top: rect.top - by, right: rect.right + by, bottom: rect.bottom + by };
}

/**
 * Moves a rectangle from map tiles to grid tiles.
 * @param {Object} state city state with gridStart
 * @param {{left: number, top: number, right: number, bottom: number}} rect the rectangle in map tiles
 * @returns {{left: number, top: number, right: number, bottom: number}} the rectangle in grid tiles
 */
function gridRect(state, rect) {
  const start = state.gridStart ?? 0;
  const x = start % MAP_SIDE;
  const y = Math.trunc(start / MAP_SIDE);
  return { left: rect.left + x, top: rect.top + y, right: rect.right + x, bottom: rect.bottom + y };
}

/**
 * Runs image passes over a rectangle.
 * @param {Object} state city state of the editor (state.grids holds the grids, state.evolveContext the image context)
 * @param {{left: number, top: number, right: number, bottom: number}} area rectangle in map tiles
 * @param {string[]} passes pass names in order
 * @returns {void}
 */
function runPasses(state, area, passes) {
  const grids = state.grids;
  const context = state.evolveContext?.imageContext ?? null;
  const orientation = grids.orientation ?? 0;
  const lists = floodListsOf(state);
  const sweep = sweepOfState(state);
  const map = geometryOf(state);
  attachSurfaceBounds(grids, state);
  // The native refreshes start with fresh image tables (MapImageContextReset); of those only the fault table holds a
  // frame other than 0.
  resetMatchRecords(FAULT_MATCH);
  const rect = gridRect(state, area);
  /**
   * Shore images of a rectangle after its deep water.
   * @param {{left: number, top: number, right: number, bottom: number}} region rectangle in map tiles
   * @returns {void}
   */
  const water = (region) => {
    const wide = widened(region, DEEP_WATER_MARGIN);
    updateDeepWater(grids.terrain, map, wide.left, wide.top, wide.right, wide.bottom);
    refreshWaterShoreImages(grids, context, orientation, lists, gridRect(state, region), sweep);
  };
  const run = {
    water: () => water(area),
    waterAround: () => water(widened(area, 1)),
    marsh: () => refreshMarshImages(grids, context, orientation, rect, sweep),
    faults: () => refreshFaultImages(grids, context, orientation, rect),
    rocks: () => refreshRockImages(grids, context, orientation, state.buildings ?? null, surroundOf(state, context)),
    dunes: () => refreshDuneRegion(grids, context, rect),
    dunesAll: () => refreshDuneImages(grids, context, orientation, surroundOf(state, context)),
    empty: () => refreshEmptyGround(grids, context, orientation, lists, state, widened(rect, 1)),
    emptyExact: () => refreshEmptyGround(grids, context, orientation, lists, state, rect),
    floodplain: () => refreshFloodplainImages(grids, context, lists, sweep, rect),
    roadsAround: () => refreshRoadRegion(grids, context, rect.left - 1, rect.top - 1, rect.right + 1, rect.bottom + 1, state),
    roads: () => refreshRoadRegion(grids, context, rect.left, rect.top, rect.right, rect.bottom, state),
    roadsAll: () => refreshRoadImages(context, grids, orientation, state),
    channelsAround: () => refreshChannelRegion(state, area.left - 1, area.top - 1, area.right + 1, area.bottom + 1, grids),
    channelsAll: () => refreshChannelRegion(state, 0, 0, map.width - 1, map.height - 1, grids),
    meadow: () => refreshMeadowImages(grids, context, rect),
    trees: () => refreshTreeImages(grids, context, rect),
  };
  for (const pass of passes) run[pass]();
}

/**
 * Redraws the tiles around a stroke of a tool (native RefreshTiles of the paint). The meadow brush works out the
 * fertility of its region first.
 * @param {Object} state city state of the editor
 * @param {number} tool construction tool
 * @param {{left: number, top: number, right: number, bottom: number}} area rectangle in map tiles
 * @returns {void}
 */
export function refreshBrushRegion(state, tool, area) {
  const passes = TOOL_PASSES[tool];
  if (!passes) return;
  if (tool === EditorTool.Meadow) {
    const wide = widened(area, 1);
    refreshFertilityRegion(state, wide.left, wide.top, wide.right, wide.bottom, true, fertilityOptions(state));
    runPasses(state, widened(area, MEADOW_MARGIN), passes);
    return;
  }
  runPasses(state, area, passes);
}

/**
 * Redraws a region whose water or floodplain changed (native MapRefreshPaintedRegion), clamped to the map.
 * @param {Object} state city state of the editor
 * @param {{left: number, top: number, right: number, bottom: number}} area rectangle in map tiles
 * @returns {void}
 */
export function refreshPaintedRegion(state, area) {
  const { width, height } = geometryOf(state);
  runPasses(state, {
    left: Math.max(area.left, 0), top: Math.max(area.top, 0), right: Math.min(area.right, width - 1), bottom: Math.min(area.bottom, height - 1),
  }, PASSES.painted);
}

/**
 * Redraws the land after its elevation is smoothed (the refreshes of native EditorElevationSmoothAll).
 * @param {Object} state city state of the editor
 * @returns {void}
 */
export function refreshSmoothedLand(state) {
  const { width, height } = geometryOf(state);
  runPasses(state, { left: 0, top: 0, right: width - 1, bottom: height - 1 }, ["rocks", "empty", "meadow", "floodplain"]);
}

/**
 * Surface passes that follow the fertility of a region (native MapRefreshMeadow, MapRefreshFloodplain,
 * MapRefreshRoadRegion and MapRefreshWater).
 * @param {Object} state city state of the editor
 * @returns {{imageBase: number, refreshSurface: Function}} options of refreshFertilityRegion
 */
function fertilityOptions(state) {
  return {
    imageBase: groupRuntimeId(state.evolveContext?.imageContext ?? null, MEADOW_GROUP) ?? 0,
    refreshSurface: (_, area, meadow) => runPasses(state, area, [...(meadow ? ["meadow"] : []), "floodplain", "roads", "water"]),
  };
}

/**
 * Settles the water that brushes painted without Ctrl (native MapRevalidateWaterImages): nothing without a pending change.
 * @param {Object} state city state of the editor
 * @param {{revalidationPending: boolean}} cells editor tool cells
 * @returns {void}
 */
export function settlePaintedWater(state, cells) {
  if (!cells.revalidationPending) return;
  const map = geometryOf(state);
  normalizeFloodplain(state);
  state.grids.fertility ??= new Uint8Array(state.grids.terrain.length);
  rebuildFertility(state, 0, 0, map.width - 1, map.height - 1);
  updateDeepWater(state.grids.terrain, map, 0, 0, map.width - 1, map.height - 1);
  cells.revalidationPending = false;
}

/**
 * Normalizes the floodplain of the whole map (native MapNormalizeFloodplainAll). The native function redraws a small region
 * around each tile it changes; one pass over the map draws the same tiles.
 * @param {Object} state city state of the editor
 * @returns {void}
 */
function normalizeFloodplain(state) {
  const map = geometryOf(state);
  if (normalizeFloodplainAll(state.grids.terrain, map)) refreshPaintedRegion(state, { left: 0, top: 0, right: map.width, bottom: map.height });
}

/**
 * Settles the map before it is written (native ScenarioSaveShortLive): the floodplain, the waiting water and the fertility.
 * @param {Object} state city state of the editor
 * @param {{revalidationPending: boolean}} cells editor tool cells
 * @returns {void}
 */
export function settleMap(state, cells) {
  normalizeFloodplain(state);
  settlePaintedWater(state, cells);
  refreshFertilityAll(state, fertilityOptions(state));
}

/**
 * Refreshes the whole map (native FloodEditorRefresh, the Refresh map row and Alt+Z).
 * @param {Object} state city state of the editor
 * @param {{revalidationPending: boolean}} cells editor tool cells
 * @returns {void}
 */
export function refreshEditorMap(state, cells) {
  const grids = state.grids;
  normalizeFloodplainAll(grids.terrain, geometryOf(state));
  settlePaintedWater(state, cells);
  // Every image is drawn again here, so the tiles that the normalization changed need no pass of their own.
  refreshSurfaceImages(state.evolveContext?.imageContext ?? null, state, grids, grids.orientation ?? 0);
  buildFloodLists(state);
  refreshFertilityAll(state, fertilityOptions(state));
}

/**
 * Redraws the map after the climate button (native EditorCyclePalette): the water settles for the new climate.
 * @param {Object} state city state of the editor
 * @param {{revalidationPending: boolean}} cells editor tool cells
 * @returns {void}
 */
export function refreshClimate(state, cells) {
  cells.revalidationPending = true;
  settlePaintedWater(state, cells);
  refreshSurfaceImages(state.evolveContext?.imageContext ?? null, state, state.grids, state.grids.orientation ?? 0);
}
