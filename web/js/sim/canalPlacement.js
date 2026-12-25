/**
 * Commit of an irrigation ditch drag (native ConstructionPlaceCanalRoute, game/map/ConstructionRouteActions.c, with the
 * IrrigationDitch case of ConstructionCommit): the route of constructionDrag.js sets the canal bit tile by tile, each
 * with the dry canal pictures of its block and the ground around it; a walk that reaches the pressed cell then refreshes
 * the deep water, the water shore and the routing of the drag. No building record is made.
 */
import { MAP_SIDE, mapTileOfGrid } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { commitMayStart } from "./commitOpening.js";
import { layRoute } from "./constructionDrag.js";
import { updateDeepWater } from "./deepWater.js";
import { processConstruction } from "./finance.js";
import { floodListsOf } from "./floodBuild.js";
import { updateWaterRect } from "./floodDepth.js";
import { sweepOfState } from "./mapSweep.js";
import { buildCitizenRouting, buildWallRouting, updateNoncitizenRect } from "./routingGrids.js";
import { refreshWaterShoreImages } from "./surfaceImages.js";
import { finishConstruction } from "./undoArming.js";

/** Tiles the deep water update reaches beyond the water rectangle (native MapRefreshWater with its flag). */
const DEEP_WATER_MARGIN = 5;

/**
 * Tail of a ditch whose walk reached the pressed cell (native ConstructionPlaceCanalRoute, not a preview): the corners
 * are put in order, the deep water and the water shore of the rectangle grown by one tile are drawn again, the water
 * routing of the rectangle is refreshed, the citizen routing is built again, the noncitizen routing of the rectangle is
 * refreshed and the wall routing is built again.
 * @param {Object} grids grid object { images, terrain, footprints, edges, random }
 * @param {Object} state city state with gridStart, the map size and the routing grids
 * @param {object | null} context game context for the images
 * @param {{x: number, y: number}} pressed pressed cell in grid tiles
 * @param {{x: number, y: number}} pointer cell under the pointer in grid tiles
 * @returns {void}
 */
function refreshAfterDitch(grids, state, context, pressed, pointer) {
  const gridStart = state.gridStart ?? 0;
  const first = mapTileOfGrid(Math.min(pressed.x, pointer.x), Math.min(pressed.y, pointer.y), gridStart);
  const last = mapTileOfGrid(Math.max(pressed.x, pointer.x), Math.max(pressed.y, pointer.y), gridStart);
  const bounds = { origin: gridStart, width: state.mapWidth ?? MAP_SIDE, height: state.mapHeight ?? MAP_SIDE };
  updateDeepWater(grids.terrain, bounds, first.x - 1 - DEEP_WATER_MARGIN, first.y - 1 - DEEP_WATER_MARGIN,
    last.x + 1 + DEEP_WATER_MARGIN, last.y + 1 + DEEP_WATER_MARGIN);
  const shore = {
    left: Math.min(pressed.x, pointer.x) - 1, top: Math.min(pressed.y, pointer.y) - 1,
    right: Math.max(pressed.x, pointer.x) + 1, bottom: Math.max(pressed.y, pointer.y) + 1,
  };
  refreshWaterShoreImages(grids, context, grids.orientation ?? 0, floodListsOf(state), shore, sweepOfState(state));
  updateWaterRect(state, first.x, first.y, last.x, last.y);
  if (state.grids?.citizenRouting) buildCitizenRouting(state);
  if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, first.x, first.y, last.x, last.y);
  if (state.grids?.wallRouting) buildWallRouting(state);
  state.mapChanged = 1;
}

/**
 * Commits an irrigation ditch from the pressed cell to the cell under the pointer. A walk that fails keeps and charges
 * the tiles laid so far, as the native commit multiplies the placed count in every case; only a walk that reaches the
 * pressed cell runs the tail.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, citizenRouting, imageBases }
 * @param {Object} state city state from createCityState
 * @param {object | null} context game context for the images
 * @param {{x: number, y: number}} from pressed cell in grid tiles
 * @param {{x: number, y: number}} to cell under the pointer in grid tiles
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{count: number, cost: number} | null} the laid tiles and the charge, or null when the commit was refused
 */
export function commitCanal(grids, state, context, from, to, models) {
  if (!commitMayStart(state, from, to, false)) return null;
  const route = layRoute(grids, state, BuildingType.IrrigationDitch, from.x, from.y, to.x, to.y, context);
  if (route.ok) refreshAfterDitch(grids, state, context, from, to);
  const cost = route.count * (models?.[BuildingType.IrrigationDitch]?.cost ?? 0);
  processConstruction(state, cost);
  finishConstruction(state, cost);
  return { count: route.count, cost };
}
