/**
 * Flood depth grid: the water routing grid of the city, read as signed bytes (native routing->water, the grid that
 * MapRoutingInitializeWater and MapRoutingUpdateWaterRect, game/scenario/SceneRouting.c, fill). A value of zero or more
 * marks a tile a ship can sail or a walker can stand on in water; a negative value marks a tile that is not water
 * (-4), a coastal water tile with a land neighbour or a tile off the map (-1), or an outer-ring water tile (-2). The
 * neighbours of a tile are read by their grid cell: the cells around the map hold terrain of their own, mostly water, so
 * a water tile on the outer ring of the map is not coastal for standing at the edge.
 *
 * The grid is not saved: like the native routing grids it is rebuilt from the terrain when the city grids are attached
 * (routingGrids.js ensureRoutingGrids), and updateFloodTile (flood.js) refreshes the 3 by 3 tiles around a flooded or
 * drained tile. The grid index of a tile is the grid offset gridStart + y * MAP_SIDE + x (mapTileGridIndex).
 *
 * The pieces of a bridge (grids.tileDirection) block a tile or close it.
 */
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";

/** Terrain flag bit of a water tile (native TerrainFlagWater). */
export const TERRAIN_WATER = 4;
/** Routing value of a tile that is not water. */
export const ROUTE_NOT_WATER = -4;
/** Routing value of a blocked tile: a coastal water tile or a tile off the map. */
export const ROUTE_BLOCKED = -1;
/** Routing value of a water tile on the outer ring of the map. */
export const ROUTE_OUTER_RING = -2;
/** Routing value of a water tile closed by a bridge piece. */
export const ROUTE_UNDER_BRIDGE = -3;
/** Bridge piece that blocks its water tile, and the two pieces that close it (native tileDirection 13, 5 and 2). */
const BRIDGE_PIECE_BLOCKED = 13;
const BRIDGE_PIECES_CLOSED = Object.freeze([5, 2]);
/** Terrain flag bit of a cell outside the map (native TerrainFlagOutsideMap). */
const TERRAIN_OUTSIDE_MAP = 524288;
/** Grid cell steps to the eight tiles around a tile, in the native order (MapRoutingUpdateWaterRect). */
const NEIGHBOUR_CELLS = Object.freeze([-MAP_SIDE, -MAP_SIDE + 1, 1, MAP_SIDE + 1, MAP_SIDE, MAP_SIDE - 1, -1, -MAP_SIDE - 1]);

/**
 * Tells whether a map tile lies inside the map.
 * @param {Object} state city state with mapWidth and mapHeight (MAP_SIDE when unknown)
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when the tile is inside the map
 */
function insideMap(state, x, y) {
  return x >= 0 && y >= 0 && x < (state.mapWidth ?? MAP_SIDE) && y < (state.mapHeight ?? MAP_SIDE);
}

/**
 * Computes the routing value of a map tile from the terrain flags and the bridge pieces (native
 * MapRoutingUpdateWaterRect).
 * @param {Object} state city state with grids.terrain, grids.tileDirection, mapWidth, mapHeight and gridStart
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} the routing value: 0 for an open water tile, a negative blocking value otherwise
 */
export function waterRoutingValue(state, x, y) {
  const terrain = state.grids.terrain;
  const origin = state.gridStart ?? 0;
  if (!insideMap(state, x, y)) return ROUTE_BLOCKED;
  const cell = mapTileGridIndex(x, y, origin);
  const flags = terrain[cell];
  if ((flags & TERRAIN_WATER) === 0) return ROUTE_NOT_WATER;
  if ((flags & TERRAIN_OUTSIDE_MAP) !== 0) return ROUTE_BLOCKED;
  // The native reads the eight cells around the tile whether they lie on the map or not; a cell past the grid has no water.
  for (const step of NEIGHBOUR_CELLS) {
    if ((terrain[cell + step] & TERRAIN_WATER) === 0) return ROUTE_BLOCKED;
  }
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  if (y < 1 || x < 1 || y > height - 2 || x > width - 2) return ROUTE_OUTER_RING;
  const piece = state.grids.tileDirection?.[cell] ?? 0;
  if (piece === BRIDGE_PIECE_BLOCKED) return ROUTE_BLOCKED;
  if (BRIDGE_PIECES_CLOSED.includes(piece)) return ROUTE_UNDER_BRIDGE;
  return 0;
}

/**
 * Refreshes the water routing values of a rectangle of the map (native MapRoutingUpdateWaterRect); the corners are
 * clamped to the map. Does nothing until the grid is built.
 * @param {Object} state city state with grids.floodDepth, grids.terrain, mapWidth, mapHeight and gridStart
 * @param {number} x1 left map column
 * @param {number} y1 top map row
 * @param {number} x2 right map column
 * @param {number} y2 bottom map row
 * @returns {void}
 */
export function updateWaterRect(state, x1, y1, x2, y2) {
  const depth = state.grids?.floodDepth;
  if (!depth || !state.grids.terrain) return;
  const origin = state.gridStart ?? 0;
  const left = Math.max(0, x1);
  const top = Math.max(0, y1);
  const right = Math.min((state.mapWidth ?? MAP_SIDE) - 1, x2);
  const bottom = Math.min((state.mapHeight ?? MAP_SIDE) - 1, y2);
  for (let y = top; y <= bottom; y += 1) {
    for (let x = left; x <= right; x += 1) depth[mapTileGridIndex(x, y, origin)] = waterRoutingValue(state, x, y);
  }
}

/**
 * Builds the flood depth grid of the city from its terrain (native MapRoutingInitializeWater) and keeps it on
 * state.grids.floodDepth. Tiles off the map keep the blocked value.
 * @param {Object} state city state with grids.terrain
 * @returns {Int8Array} the new grid
 */
export function buildFloodDepth(state) {
  const depth = new Int8Array(state.grids.terrain.length).fill(ROUTE_BLOCKED);
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const origin = state.gridStart ?? 0;
  for (let y = 0; y < height; y += 1) {
    for (let x = 0; x < width; x += 1) {
      depth[mapTileGridIndex(x, y, origin)] = waterRoutingValue(state, x, y);
    }
  }
  state.grids.floodDepth = depth;
  return depth;
}

/**
 * Refreshes the flood depth values of a tile and its eight neighbours after its terrain changed (native routing
 * refresh of a flood tile). Does nothing until the grid is built.
 * @param {Object} state city state with grids.floodDepth and grids.terrain
 * @param {number} x map column of the changed tile
 * @param {number} y map row of the changed tile
 * @returns {void}
 */
export function refreshFloodDepthAround(state, x, y) {
  const depth = state.grids?.floodDepth;
  if (!depth || !state.grids.terrain) return;
  const origin = state.gridStart ?? 0;
  for (let dy = -1; dy <= 1; dy += 1) {
    for (let dx = -1; dx <= 1; dx += 1) {
      const tx = x + dx;
      const ty = y + dy;
      if (insideMap(state, tx, ty)) depth[mapTileGridIndex(tx, ty, origin)] = waterRoutingValue(state, tx, ty);
    }
  }
}
