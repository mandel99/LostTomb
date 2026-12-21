/**
 * Canal irrigation fill of the web port, ported from CanalFloodFill (game/simulation/FloodCanals.c). A breadth-first walk
 * over the canal tiles connected to a start tile: every visited canal tile marks the 5x5 area around it as irrigated
 * (TerrainFlagIrrigated, the bit that farms read through cityPhasesB), and a dry canal image becomes its wet variant.
 * Each visited tile also takes the wet canal water byte (grids.canalWater). A water lift beside the walk is reported
 * through a callback; the lift image is redrawn by the caller (waterLifts.js). The flood lists that call the fill
 * (FloodsFillCanals) are in waterLifts.js.
 */
import { BuildingType } from "./buildMenu.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Terrain bit of a water tile (native TerrainFlagWater); the walk stops there, as the native loop does. */
const TERRAIN_WATER = 4;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Terrain bit of irrigated land (native TerrainFlagIrrigated). */
const TERRAIN_IRRIGATED = 2 ** 24;
/** Footprint bit of a plaza road tile, which keeps its image (native propertyFlags 128). */
const FOOTPRINT_PLAZA = 128;
/** Image offset between the dry and the wet canal variant (native 48). */
const CANAL_DRY_SHIFT = 48;
/** Building type that the native fill accepts on a canal tile (native CanalBuilding, 138). */
const CANAL_BUILDING_TYPE = 138;
/** Half width of the irrigated square around a canal tile: the square is 2 * radius + 1 tiles wide. */
const IRRIGATION_RADIUS = 2;
/** Grid offsets of the four cardinal neighbours: north, east, south, west. */
const SIDE_DELTA = Object.freeze([-MAP_SIDE, 1, MAP_SIDE, -1]);

/**
 * Reads the terrain flags of a grid index, 0 outside the grid.
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {number} index grid index
 * @returns {number} the flags of the tile
 */
function flagsAt(terrain, index) {
  return index >= 0 && index < terrain.length ? terrain[index] : 0;
}

/**
 * Marks the 5x5 area around a tile as irrigated, clipped to the city grid (native MarkArea).
 * @param {Uint32Array} terrain terrain flags of the grid, changed in place
 * @param {number} index grid index of the centre tile
 * @returns {void}
 */
function markIrrigatedArea(terrain, index) {
  const x0 = index % MAP_SIDE;
  const y0 = Math.floor(index / MAP_SIDE);
  for (let dy = -IRRIGATION_RADIUS; dy <= IRRIGATION_RADIUS; dy++) {
    const y = y0 + dy;
    if (y < 0 || y >= MAP_SIDE) continue;
    for (let dx = -IRRIGATION_RADIUS; dx <= IRRIGATION_RADIUS; dx++) {
      const x = x0 + dx;
      if (x < 0 || x >= MAP_SIDE) continue;
      terrain[y * MAP_SIDE + x] |= TERRAIN_IRRIGATED;
    }
  }
}

/**
 * Walks the canal tiles connected to a start tile and irrigates them (native CanalFloodFill). The walk visits each canal
 * tile once: the visited array is shared between calls of one rebuild, as the native visited flags are. A canal tile on
 * a water tile stops the walk, as the native loop does. Canal tiles that hold a building other than the canal building,
 * or a plaza road, keep their image.
 * @param {Object} grids grid object with terrain, images, buildingIds, footprints and imageBases
 * @param {Object | null} state city state with the building records
 * @param {number} start grid index of the tile the flood or lift reaches
 * @param {Uint8Array} visited visited flag per grid index, changed in place
 * @param {((buildingId: number) => void) | null} [onWaterLift] called for each water lift beside the walk
 * @returns {number} the number of canal tiles visited
 */
export function irrigateCanalsFrom(grids, state, start, visited, onWaterLift = null) {
  const { terrain, images, buildingIds, footprints } = grids;
  if ((flagsAt(terrain, start) & TERRAIN_CANAL) === 0) return 0;
  const threshold = grids.imageBases?.canal + CANAL_DRY_SHIFT;
  const queue = [];
  let head = 0;
  let visitedCount = 0;
  let tile = start;
  for (;;) {
    if ((terrain[tile] & TERRAIN_WATER) !== 0) return visitedCount;
    const id = buildingIds[tile];
    const type = id === 0 ? 0 : state?.buildings?.[id]?.buildingType;
    if ((id === 0 || type === CANAL_BUILDING_TYPE) && threshold <= images[tile] && (footprints[tile] & FOOTPRINT_PLAZA) === 0) {
      images[tile] -= CANAL_DRY_SHIFT;
    }
    visited[tile] = 1;
    if (grids.canalWater) grids.canalWater[tile] = 1;
    visitedCount++;
    let next = -1;
    for (const delta of SIDE_DELTA) {
      const neighbour = tile + delta;
      if (neighbour < 0 || neighbour >= terrain.length) continue;
      const nid = buildingIds[neighbour];
      if (nid !== 0 && state?.buildings?.[nid]?.buildingType === BuildingType.WaterLift) {
        onWaterLift?.(nid);
      } else if ((terrain[neighbour] & TERRAIN_CANAL) !== 0 && visited[neighbour] === 0) {
        markIrrigatedArea(terrain, neighbour);
        if (next === -1) next = neighbour;
        else queue.push(neighbour);
      }
    }
    if (next === -1) {
      if (head === queue.length) return visitedCount;
      next = queue[head++];
    }
    tile = next;
  }
}
