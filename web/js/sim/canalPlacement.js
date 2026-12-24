/**
 * Commit of an irrigation ditch drag (native ConstructionPlaceCanalRoute, game/map/ConstructionRouteActions.c, with the
 * IrrigationDitch case of ConstructionCommit): the route of constructionDrag.js sets the canal bit tile by tile with dry
 * canal images, then the ground, the water shore and the routing around it are refreshed. No building record is made.
 */
import { BuildingType } from "./buildMenu.js";
import { commitMayStart } from "./commitOpening.js";
import { layRoute } from "./constructionDrag.js";
import { processConstruction } from "./finance.js";
import { refreshCitizenRoutingOfGrid } from "./routingGrids.js";
import { refreshSurroundingEmpty, refreshWaterShoreImages } from "./surfaceImages.js";
import { finishConstruction } from "./undoArming.js";

/** Tiles of the block redrawn around each laid tile (native MapSetCanalTile). */
const BLOCK_SIDE = 3;

/**
 * Commits an irrigation ditch from the pressed cell to the cell under the pointer. A walk that fails keeps and charges
 * the tiles laid so far, as the native commit multiplies the placed count in every case.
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
  const route = layRoute(grids, state, BuildingType.IrrigationDitch, from.x, from.y, to.x, to.y);
  const orientation = grids.orientation ?? 0;
  const lists = state.flood?.lists;
  for (const { x, y } of route.tiles) refreshSurroundingEmpty(grids, x - 1, y - 1, BLOCK_SIDE, context, orientation, lists, state);
  const left = Math.min(from.x, to.x);
  const top = Math.min(from.y, to.y);
  const right = Math.max(from.x, to.x);
  const bottom = Math.max(from.y, to.y);
  if (route.ok) {
    refreshWaterShoreImages(grids, context, orientation, lists, { left: left - 1, top: top - 1, right: right + 1, bottom: bottom + 1 });
  }
  if (route.tiles.length > 0) refreshCitizenRoutingOfGrid(state, left - 1, top - 1, right + 1, bottom + 1, 1);
  const cost = route.count * (models?.[BuildingType.IrrigationDitch]?.cost ?? 0);
  processConstruction(state, cost);
  finishConstruction(state, cost);
  return { count: route.count, cost };
}
