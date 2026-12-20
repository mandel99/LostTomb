/**
 * Water line of the ships: the farthest reachable water tile on the line from a start tile to a target tile (native
 * LegionWaterFarthestOnLine, game/military/NativeOrders.c, bound to the naval waterFarthestOnLine hook), and the nearest
 * free water tile of a point (native InvasionFreeWater over MapWaterFindFreeTile).
 *
 * A line tile is reachable when the water distance field of the start tile reaches it (shipRouting.js waterFieldFrom)
 * and the tile and its four neighbours are water (native WaterReachable). The line is walked one row and one column at
 * a time; the candidate with the largest squared distance from the start wins, and a tie keeps the later candidate.
 *
 * The free-water search runs on the flood depth grid (floodDepth.js: non-negative values mark usable water tiles), as the
 * native search does. Without that grid the sea test of the terrain is used.
 * Land-line slopes are computed in double precision (see shipLanding.js).
 */
import { isWaterTile, waterFieldFrom } from "./shipRouting.js";
import { findFreeTile } from "./freeTileSearch.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";

/** Float maximum: the native sentinel for a vertical or horizontal line slope (see shipLanding.js). */
const LINE_MAX = 3.4028234663852886e38;

/**
 * Tells whether a tile is clear water for a ship on the line: the tile and its four neighbours are water (native
 * WaterReachable, terrain test).
 * @param {{terrain: ArrayLike<number>}|undefined} grids city grids
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile and its four neighbours are water
 */
function clearWater(grids, x, y) {
  return isWaterTile(grids, x, y) && isWaterTile(grids, x, y - 1) && isWaterTile(grids, x, y + 1)
    && isWaterTile(grids, x + 1, y) && isWaterTile(grids, x - 1, y);
}

/**
 * Slope and inverse slope of a line in the native form (see shipLanding.js): a vertical line has the maximum slope, a
 * horizontal line the maximum inverse.
 * @param {number} deltaX horizontal extent of the line
 * @param {number} deltaY vertical extent of the line
 * @returns {{slope: number, inverse: number}} the slope and its inverse
 */
function lineSlopes(deltaX, deltaY) {
  if (deltaX === 0) return { slope: LINE_MAX, inverse: 0 };
  if (deltaY === 0) return { slope: 0, inverse: LINE_MAX };
  const slope = deltaY / deltaX;
  return { slope, inverse: 1 / slope };
}

/**
 * The farthest reachable water tile on the line from a start tile to a target tile (native LegionWaterFarthestOnLine).
 * When the line holds no reachable tile the result is the start tile with distance 0.
 * @param {Object} state city state with grids.terrain
 * @param {number} x start column
 * @param {number} y start row
 * @param {number} targetX column of the line end
 * @param {number} targetY row of the line end
 * @returns {{x: number, y: number, distance: number}} the water tile and its squared distance from the start
 */
export function waterFarthestOnLine(state, x, y, targetX, targetY) {
  if (x === targetX && y === targetY) return { x, y, distance: 0 };
  const grids = state.grids;
  const reach = waterFieldFrom(grids, x, y);
  const reachable = (tx, ty) => clearWater(grids, tx, ty) && reach(tx, ty);
  const deltaX = targetX - x;
  const deltaY = targetY - y;
  const stepX = Math.sign(deltaX);
  const stepY = Math.sign(deltaY);
  const { slope, inverse } = lineSlopes(deltaX, deltaY);
  let best = 0;
  let bestX = x;
  let bestY = y;
  let working = y;
  for (let remaining = 0; remaining < Math.abs(deltaY); remaining += 1) {
    if (inverse !== LINE_MAX) {
      working += stepY;
      const candidate = Math.trunc(x + (working - y) * inverse);
      if (reachable(candidate, working)) {
        const metric = (candidate - x) ** 2 + (working - y) ** 2;
        if (metric >= best) {
          best = metric;
          bestX = candidate;
          bestY = working;
        }
      }
    }
  }
  working = x;
  for (let remaining = 0; remaining < Math.abs(deltaX); remaining += 1) {
    if (slope !== LINE_MAX) {
      working += stepX;
      const candidate = Math.trunc(y + (working - x) * slope);
      if (reachable(working, candidate)) {
        const metric = (working - x) ** 2 + (candidate - y) ** 2;
        if (metric >= best) {
          best = metric;
          bestX = working;
          bestY = candidate;
        }
      }
    }
  }
  return { x: bestX, y: bestY, distance: best };
}

/**
 * The nearest free water tile to a point (native InvasionFreeWater over MapWaterFindFreeTile): a tile whose flood depth
 * value is not negative and that has no walker on it. Without a flood depth grid, a sea tile without a walker.
 * @param {Object} state city state with grids (floodDepth or terrain), gridStart and walkers
 * @param {number} x column of the point
 * @param {number} y row of the point
 * @returns {{x: number, y: number}} the free water tile, or the point when none is free
 */
export function waterFindFreeTile(state, x, y) {
  const depth = state.grids?.floodDepth;
  if (!depth) return findFreeTile(state, x, y, (tx, ty) => isWaterTile(state.grids, tx, ty));
  const origin = state.gridStart ?? 0;
  return findFreeTile(state, x, y, (tx, ty) => depth[mapTileGridIndex(tx, ty, origin)] >= 0);
}
