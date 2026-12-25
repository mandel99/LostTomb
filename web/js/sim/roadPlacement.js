/**
 * Commit of a road drag (native ConstructionPlaceRoadRoute, game/map/ConstructionRouteActions.c, with the Road case of
 * ConstructionCommit, game/building/ConstructionCommit.c): the route is walked again from the cell under the pointer to
 * the pressed cell and lays the road tile by tile, each with the road pictures of its block and the ground around it
 * (constructionDrag.js). No building record is made.
 */
import { mapTileOfGrid } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { commitMayStart } from "./commitOpening.js";
import { layRoute } from "./constructionDrag.js";
import { processConstruction } from "./finance.js";
import { updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { refreshSurroundingEmpty } from "./surfaceImages.js";
import { finishConstruction } from "./undoArming.js";

/**
 * Commits a road from the pressed cell to the cell under the pointer. Out of credit, an enemy near either cell and a
 * scenario entry point inside the rectangle refuse the commit with their warnings. A walk that fails keeps and charges
 * the tiles laid so far, as the native commit multiplies the placed count in every case; only a walk that reaches the
 * pressed cell runs the tail: the citizen and noncitizen routing between the two cells as given (an empty rectangle
 * when the pointer lies left of or above the pressed cell) and the ground around the pressed cell, whose reach is the
 * column distance of the drag on both axes.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, citizenRouting, imageBases }
 * @param {Object} state city state with city, walkers, scenarioEntries and gridStart
 * @param {object | null} context game context for the road pictures
 * @param {{x: number, y: number}} pressed pressed cell in grid tiles
 * @param {{x: number, y: number}} pointer cell under the pointer in grid tiles
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{laid: number, cost: number} | null} the newly laid tiles and the charge, or null when the commit was refused
 */
export function commitRoad(grids, state, context, pressed, pointer, models) {
  if (!commitMayStart(state, pressed, pointer, true)) return null;
  const route = layRoute(grids, state, BuildingType.Road, pressed.x, pressed.y, pointer.x, pointer.y, context);
  if (route.ok) {
    const first = mapTileOfGrid(pressed.x, pressed.y, state.gridStart ?? 0);
    const last = mapTileOfGrid(pointer.x, pointer.y, state.gridStart ?? 0);
    if (grids.citizenRouting) updateCitizenRect(state, first.x, first.y, last.x, last.y, 1);
    if (grids.noncitizenRouting) updateNoncitizenRect(state, first.x, first.y, last.x, last.y);
    refreshSurroundingEmpty(grids, pressed.x, pressed.y, pointer.x - pressed.x, context, grids.orientation ?? 0,
      state.flood?.lists ?? state.floodLists, state);
  }
  const cost = route.count * (models?.[BuildingType.Road]?.cost ?? 0);
  processConstruction(state, cost);
  // Native GameUndoFinishBuild after the commit: the road can be undone for 500 ticks, even when nothing was laid.
  finishConstruction(state, cost);
  return { laid: route.count, cost };
}
