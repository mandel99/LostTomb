/**
 * Diamond map geometry of the city grid (native MapGridInitialize bounds, read by MapGridIsInside,
 * MapGridSizeReachesOutside and MapVisitDiamondRings in game/map/GridGeometry.c and game/map/TerrainQueries.c).
 * The playable map is a rotated square inside the 228 x 228 grid. All coordinates are absolute grid columns and rows
 * (the native relative frame adds the diamond minimum, so both frames agree on absolute tiles).
 */
import { MAP_SIDE } from "../render/cityGeometry.js";

/**
 * Derives the diamond bounds from the scenario map size, with the truncating divisions of the native code.
 * @param {number} [width] map width in tiles (defaults to the full grid)
 * @param {number} [height] map height in tiles (defaults to the full grid)
 * @returns {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} the bounds
 */
export function mapGridGeometry(width = MAP_SIDE, height = MAP_SIDE) {
  const xMin = Math.trunc((MAP_SIDE - width) / 2);
  const yMin = Math.trunc((MAP_SIDE - height) / 2);
  const xMax = xMin + width - 1;
  const yMax = yMin + height - 1;
  return {
    xMin, yMin, xMax, yMax,
    xCenter: Math.trunc((xMin + xMax) / 2),
    yCenter: Math.trunc((yMin + yMax) / 2),
  };
}

/**
 * Tells whether a grid tile lies inside the diamond (native MapGridIsInside).
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} g diamond bounds
 * @param {number} x column, may be negative
 * @param {number} y row, may be negative
 * @returns {boolean} true when the tile is inside the diamond
 */
export function gridIsInside(g, x, y) {
  if (x > g.xCenter) {
    if (y <= g.yCenter) return x - y <= g.xMax - g.yCenter;
    return x + y <= g.xMax + 1 + g.yCenter;
  }
  if (y <= g.yCenter) return g.xMin + g.yCenter <= x + y;
  return g.xCenter - g.yMax <= x - y;
}

/**
 * Tells whether a square of the given size at a tile reaches past the diamond edge (native
 * MapGridSizeReachesOutside). A tile outside the diamond itself reports false, as in the native code.
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} g diamond bounds
 * @param {number} x column, may be negative
 * @param {number} y row, may be negative
 * @param {number} size extra reach in tiles (the native callers pass 3)
 * @returns {boolean} true when the square reaches the diamond edge
 */
export function gridSizeReachesOutside(g, x, y, size) {
  if (!gridIsInside(g, x, y)) return false;
  if (x <= g.xCenter) {
    if (y <= g.yCenter) return x - size + y < g.xMin + g.yCenter;
    return x - y - size < g.xCenter - g.yMax;
  }
  if (y <= g.yCenter) return g.xMax - g.yCenter < x - y + size;
  return g.xMax + 1 + g.yCenter < x + y + size;
}
