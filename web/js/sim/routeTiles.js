/**
 * The tile writer of the roads and canals (native MapSetRoadTile and MapSetCanalTile, game/map/RouteTilePlacement.c):
 * the route walk lays its tiles with it (constructionDrag.js), and the removal of a venue lays the roads under the venue
 * again with it (venues.js).
 */
import { gridIndex } from "../render/cityGeometry.js";
import { CanalRefresh, refreshCanalImage } from "./canalRouting.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { setRoadImage } from "./roadImages.js";
import { inSurfaceDiamond, surfaceBoundsOf } from "./surfaceBounds.js";
import { refreshSurroundingEmpty } from "./surfaceImages.js";

/** Terrain bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
export const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
export const TERRAIN_CANAL = 256;
/** Footprint bit of a plaza tile, and the footprint bits a laid route tile keeps (native property masks 128 and 239). */
const FOOTPRINT_PLAZA = 128;
const FOOTPRINT_WITHOUT_MARK = 239;

/**
 * Lays the road or canal bit on a tile of a route (native MapSetRoadTile and MapSetCanalTile). A tile outside the map
 * diamond is left alone and does not count. The tile loses the footprint bit 16; then every tile of its 3 by 3 block,
 * clipped to the map, that holds the bit and neither water nor a building takes its picture again: a road by its
 * neighbours, a canal as a dry channel unless the tile is a plaza. The ground around the block is drawn again last. The
 * tile is drawn during the walk, so the next tile of the route reads the pictures of the tiles laid before it.
 * @param {Object} grids grid object with terrain, footprints, images, edges and buildingIds
 * @param {Object | null} state city state with the building records and the flood lists
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {number} flag terrain bit to set (road or canal)
 * @param {object | null} context game context for the pictures
 * @returns {boolean} true when the tile did not hold the bit yet (the native placed count)
 */
export function setRouteTile(grids, state, x, y, flag, context) {
  if (!inSurfaceDiamond(grids, x, y)) return false;
  const index = gridIndex(x, y);
  const added = (grids.terrain[index] & flag) === 0;
  grids.terrain[index] = (grids.terrain[index] | flag) >>> 0;
  if (grids.footprints) grids.footprints[index] &= FOOTPRINT_WITHOUT_MARK;
  const bounds = surfaceBoundsOf(grids);
  const left = Math.max(bounds.left, x - 1);
  const top = Math.max(bounds.top, y - 1);
  const right = Math.min(bounds.right, x + 1);
  const bottom = Math.min(bounds.bottom, y + 1);
  const orientation = grids.orientation ?? 0;
  const floodObjects = state ? inactiveFloodTiles(state) : undefined;
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      const at = gridIndex(column, row);
      const flags = grids.terrain[at];
      if ((flags & flag) === 0 || (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) continue;
      if (flag === TERRAIN_ROAD) setRoadImage(context, grids, state, column, row, orientation, floodObjects);
      else if (((grids.footprints?.[at] ?? 0) & FOOTPRINT_PLAZA) === 0) refreshCanalImage(grids, state, context, at, CanalRefresh.dry);
    }
  }
  // The native passes the clipped width of the block as the size of both axes.
  refreshSurroundingEmpty(grids, left, top, right - left + 1, context, orientation, state?.flood?.lists ?? state?.floodLists, state);
  return added;
}
