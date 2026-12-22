/**
 * Walkers off the water at the end of a flood (native FloodMoveWalkerToDryTile, game/simulation/FloodEnd.c). A ship or a
 * military walker whose tile has no water routing value (the flood depth grid is negative there) moves to the nearest
 * free water tile of the grid (native MapWaterFindFreeTile over the routing water grid), and its sub-tile position
 * follows the move. The transport ship calls it on every tick (NavalWalkersLive.c, ShipFloodMove), and FloodsEnd (flood.js
 * endFlood) calls it through state.flood.hooks.moveWalkerToDryTile.
 *
 * The flood depth grid is state.grids.floodDepth (floodDepth.js). Without it no walker moves.
 * Coordinates are map coordinates; the grid offset of a tile is gridStart + y * MAP_SIDE + x (mapTileGridIndex).
 */
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";
import { findFreeTile } from "./freeTileSearch.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";

/** Sub-tile units per tile for the cross-country position of a moved walker (native CrossCountryScale). */
const CROSS_COUNTRY_SCALE = 16;

/**
 * Moves a walker that stands on a tile without water to the nearest free water tile (native FloodMoveWalkerToDryTile).
 * The cross-country position moves by the tile offset times the scale, and the grid offset moves with the tile; the walker
 * leaves the tile chain of its old tile and joins the new one.
 * @param {Object} state city state with walkers and grids.floodDepth
 * @param {number} walkerId walker id
 * @returns {boolean} true when the walker was moved
 */
export function floodMoveWalkerToDryTile(state, walkerId) {
  const walker = state.walkers?.[walkerId];
  const depth = state.grids?.floodDepth;
  if (!walker || !depth) return false;
  const origin = state.gridStart ?? 0;
  const offset = walker.gridOffset ?? mapTileGridIndex(walker.x, walker.y, origin);
  if (depth[offset] >= 0) return false;
  const water = (tx, ty) => depth[mapTileGridIndex(tx, ty, origin)] >= 0;
  const point = findFreeTile(state, walker.x, walker.y, water);
  const dx = point.x - walker.x;
  const dy = point.y - walker.y;
  if (dx === 0 && dy === 0) return false;
  const chain = ensureTileChain(state);
  if (chain) detachFromTile(chain, walker);
  walker.crossCountryX = (walker.crossCountryX ?? 0) + dx * CROSS_COUNTRY_SCALE;
  walker.x = point.x;
  walker.crossCountryY = (walker.crossCountryY ?? 0) + dy * CROSS_COUNTRY_SCALE;
  walker.y = point.y;
  walker.gridOffset = offset + dx + dy * MAP_SIDE;
  if (chain) attachToTile(chain, walker);
  return true;
}
