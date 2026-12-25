/**
 * Plaza and garden painting (native ConstructionPaintPavedRoads and ConstructionPaintGardens, game/map/SurfacePaint.c)
 * with the Plaza and Gardens cases of ConstructionCommit. Both tools paint the dragged rectangle: a plaza marks the
 * buildable road tiles with the fixed-image footprint flag, a garden sets the garden terrain bit on clear tiles. No
 * building record is made. The drag preview (constructionDrag.js) uses the same tile tests.
 */
import { MAP_SIDE, gridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { isBuildableTile } from "./buildingImages.js";
import { nonFloodplainObjects } from "./canalRouting.js";
import { commitMayStart } from "./commitOpening.js";
import { areaHasEntryPoint } from "./entryPoints.js";
import { processConstruction } from "./finance.js";
import { refreshCitizenRoutingOfGrid } from "./routingGrids.js";
import { refreshGardenImages, surroundOf } from "./surfaceImages.js";
import { refreshPavedImages } from "./surfaceLoadPasses.js";
import { finishConstruction } from "./undoArming.js";

/** Terrain bits (native TerrainFlagWater, Building, Garden, Road, Floodplain). */
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_GARDEN = 32;
const TERRAIN_ROAD = 64;
const TERRAIN_FLOODPLAIN = 65536;
/** Terrain bits that keep a garden off a tile (native TerrainMaskNotClearOrFloodplain). */
const GARDEN_BLOCKED = 4009744255;
/** Footprint flag of a plaza tile and the footprint bits kept when it is painted (native 128 and 240). */
const FOOTPRINT_PLAZA = 128;
const FOOTPRINT_KEPT = 240;
/** Edge flag of a tile whose image is drawn. */
const DRAW_TILE_FLAG = 64;

/**
 * Tells whether a tool paints tiles over a rectangle.
 * @param {number} type BuildingType value
 * @returns {boolean} true for the plaza and the gardens
 */
export function isPaintType(type) {
  return type === BuildingType.Plaza || type === BuildingType.Gardens;
}

/**
 * Tells whether a tile takes the plaza: a road with no water, building or record on buildable ground off the floodplain
 * (native MapTileIsBuildableForEditorAt).
 * @param {Object} grids grid object with terrain, buildingIds and the height grid
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the tile is painted
 */
export function pavedTileAllowed(grids, index) {
  const flags = grids.terrain[index];
  return (flags & TERRAIN_ROAD) !== 0 && (flags & (TERRAIN_WATER | TERRAIN_BUILDING | TERRAIN_FLOODPLAIN)) === 0
    && grids.buildingIds[index] === 0 && isBuildableTile(null, grids, index);
}

/**
 * Tells whether a painted plaza tile counts for the cost: a tile that is a plaza already is free.
 * @param {Object} grids grid object with footprints
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the tile is no plaza yet
 */
export function pavedTileIsNew(grids, index) {
  return (grids.footprints[index] & FOOTPRINT_PLAZA) === 0;
}

/**
 * Tells whether a tile takes a garden: clear dry ground, no flood object other than a floodplain one and no scenario
 * entry point.
 * @param {Object} grids grid object with terrain
 * @param {Object | null} state city state with the flood lists, scenarioEntries and gridStart
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {Set<number>} [objects] grid indexes of the non-floodplain flood objects
 * @returns {boolean} true when the tile is painted
 */
export function gardenTileAllowed(grids, state, x, y, objects = nonFloodplainObjects(state)) {
  const index = gridIndex(x, y);
  if ((grids.terrain[index] & GARDEN_BLOCKED) !== 0 || objects.has(index)) return false;
  const tile = mapTileOfGrid(x, y, state?.gridStart ?? 0);
  return !areaHasEntryPoint(state?.scenarioEntries, tile.x, tile.y, tile.x, tile.y);
}

/**
 * Paints the rectangle between two corners and redraws the plazas or the gardens of the map.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, random }
 * @param {Object} state city state
 * @param {object | null} context game context for the images
 * @param {number} type BuildingType.Plaza or BuildingType.Gardens
 * @param {{x: number, y: number}} from first corner
 * @param {{x: number, y: number}} to second corner
 * @returns {number} the native placed count
 */
export function paintRectangle(grids, state, context, type, from, to) {
  const plaza = type === BuildingType.Plaza;
  const objects = nonFloodplainObjects(state);
  let count = 0;
  for (let y = Math.max(0, Math.min(from.y, to.y)); y <= Math.min(MAP_SIDE - 1, Math.max(from.y, to.y)); y++) {
    for (let x = Math.max(0, Math.min(from.x, to.x)); x <= Math.min(MAP_SIDE - 1, Math.max(from.x, to.x)); x++) {
      const index = gridIndex(x, y);
      if (plaza) {
        if (!pavedTileAllowed(grids, index)) continue;
        if (pavedTileIsNew(grids, index)) count++;
        grids.images[index] = 0;
        grids.footprints[index] = (grids.footprints[index] & FOOTPRINT_KEPT) | FOOTPRINT_PLAZA;
        grids.edges[index] |= DRAW_TILE_FLAG;
      } else if (gardenTileAllowed(grids, state, x, y, objects)) {
        count++;
        grids.terrain[index] = (grids.terrain[index] | TERRAIN_GARDEN) >>> 0;
      }
    }
  }
  const orientation = grids.orientation ?? 0;
  if (plaza) refreshPavedImages(grids, context, orientation, state.buildings, BuildingType.Roadblock, surroundOf(state, context));
  else refreshGardenImages(grids, context, orientation, surroundOf(state, context));
  return count;
}

/**
 * Commits a plaza or garden drag: the opening checks (only the gardens guard the scenario entry points), the painting,
 * the charge of the painted tiles and the undo.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, random }
 * @param {Object} state city state from createCityState
 * @param {object | null} context game context for the images
 * @param {number} type BuildingType.Plaza or BuildingType.Gardens
 * @param {{x: number, y: number}} from pressed cell in grid tiles
 * @param {{x: number, y: number}} to cell under the pointer in grid tiles
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{count: number, cost: number} | null} the painted tiles and the charge, or null when the commit was refused
 */
export function commitSurfacePaint(grids, state, context, type, from, to, models) {
  if (!commitMayStart(state, from, to, type === BuildingType.Gardens)) return null;
  const count = paintRectangle(grids, state, context, type, from, to);
  const cost = count * (models?.[type]?.cost ?? 0);
  refreshCitizenRoutingOfGrid(state, Math.min(from.x, to.x), Math.min(from.y, to.y), Math.max(from.x, to.x), Math.max(from.y, to.y), 1);
  processConstruction(state, cost);
  finishConstruction(state, cost);
  return { count, cost };
}
