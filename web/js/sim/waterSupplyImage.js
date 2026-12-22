// Water supply image and groundwater access (native WaterSupplyUpdateImage, game/map/WaterBuildingImages.c), run by
// the walker generation pass before the water carrier spawn.

import { gridTileOfMap } from "../render/cityGeometry.js";
import { BuildingState } from "./cityState.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare } from "./surfaceImages.js";

/** Image group of the water supply (native ImageGroupWaterSupply). */
const WATER_SUPPLY_IMAGE_GROUP = 338;
/** Terrain flag of groundwater (native TerrainFlagGroundwater). */
const TERRAIN_GROUNDWATER = 128;
/** Terrain flag of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Side of the groundwater square and of the placed image (native size argument 2). */
const SUPPLY_SIDE = 2;
/** Desirability from which the fancy image (base + 2) is placed. */
const FANCY_DESIRABILITY = 30;
/** Image offset of the fancy water supply. */
const FANCY_OFFSET = 2;
/** Stride of the city grids. */
const GRID_STRIDE = 228;

/**
 * Tests whether a tile of the square from x + 1 - size to x + size - 1 has a terrain flag (native
 * MapTerrainAnyTileInSquareWith); tiles outside the map are skipped.
 * @param {Object} state city state with grids.terrain, mapOrigin, mapWidth and mapHeight
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} size square size
 * @param {number} flag terrain flag mask
 * @returns {boolean} true when a tile has the flag
 */
function squareHasFlag(state, x, y, size, flag) {
  const terrain = state.grids.terrain;
  const origin = state.mapOrigin ?? 0;
  for (let row = y + 1 - size; row <= y + size - 1; row += 1) {
    if (row < 0 || row >= state.mapHeight) continue;
    for (let column = x + 1 - size; column <= x + size - 1; column += 1) {
      if (column < 0 || column >= state.mapWidth) continue;
      if ((terrain[origin + row * GRID_STRIDE + column] & flag) !== 0) return true;
    }
  }
  return false;
}

/**
 * Sets the groundwater access of a water supply and, when it is staffed and has access, places its plain or fancy
 * image by the desirability of its tile (native WaterSupplyUpdateImage). Without a loaded image context only the
 * access is set.
 * @param {Object} state city state with grids, desirabilityGrid and evolveContext.imageContext
 * @param {Object} building water supply record
 * @returns {void}
 */
export function updateWaterSupplyImage(state, building) {
  if (building.state !== BuildingState.InUse || !state.grids?.terrain) return;
  building.waterAccessState = squareHasFlag(state, building.x, building.y, SUPPLY_SIDE, TERRAIN_GROUNDWATER) ? 1 : 0;
  if (!building.numWorkers || !building.waterAccessState) return;
  const context = state.evolveContext?.imageContext;
  const base = context ? groupRuntimeId(context, WATER_SUPPLY_IMAGE_GROUP) : null;
  if (base === null) return;
  const offset = state.mapOrigin ?? 0;
  const fancy = (state.desirabilityGrid?.[offset + building.y * GRID_STRIDE + building.x] ?? 0) >= FANCY_DESIRABILITY;
  const tile = gridTileOfMap(building.x, building.y, offset);
  placeSurfaceSquare(state.grids, tile.x, tile.y, SUPPLY_SIDE, SUPPLY_SIDE, base + (fancy ? FANCY_OFFSET : 0),
    TERRAIN_BUILDING, state.grids.orientation ?? 0, building.id, { context, lists: state.flood?.lists });
}
