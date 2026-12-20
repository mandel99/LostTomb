/**
 * Citizen route search of a legion and the legion march it starts (native LegionCitizenRouteNoFerry and
 * FormationLegionMoveToNative, game/military/NativeOrders.c; bound to the transport hook legionMoveTo).
 *
 * The search is a first-in first-out distance field over the citizen routing grid (state.grids.citizenRouting, the
 * native landCitizen classes). A tile is entered when no friendly soldier is fighting on it (native MapNoFightingFriendly)
 * and its routing class is passable (native RouteTileAllowed): a class of -3, of -1 on rubble, or of 0, 2, 4 or 6 (the
 * classes 1 and 3 are blocked). The search has no ferry: it stops at the first tile that reaches the target.
 *
 * Not ported: the member order assignment of legionMoveTo (the morale warnings, the charioteer charge and the per-soldier
 * orders), which the native runs when quiet is 0; the warnings of an unreachable target.
 * Coordinates are map coordinates; the grid index of a tile is y * MAP_SIDE + x.
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { WalkerAction } from "./military/combat.js";

/** Terrain flag of rubble (native TerrainFlagRubble). */
const TERRAIN_RUBBLE = 4096;
/** Signed routing classes of the citizen grid that the route search reads (native landCitizen values). */
const CLASS_RUBBLE = -1;
const CLASS_SPECIAL = -3;
const CLASS_BLOCKED_ONE = 1;
const CLASS_BLOCKED_THREE = 3;
const CLASS_PASSABLE_LIMIT = 4;
const CLASS_PASSABLE_SIX = 6;
/** Neighbour order of the native search: north, east, south, west. */
const NEIGHBOURS = Object.freeze([[0, -1], [1, 0], [0, 1], [-1, 0]]);

/**
 * Tells whether a citizen routing class lets a legion step onto the tile (native RouteTileAllowed).
 * @param {{citizenRouting: ArrayLike<number>, terrain: ArrayLike<number>}} grids city grids
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the tile is passable for the legion
 */
function routeTileAllowed(grids, index) {
  const kind = grids.citizenRouting[index];
  if (kind < 0 && kind !== CLASS_SPECIAL) {
    if (kind !== CLASS_RUBBLE || (grids.terrain[index] & TERRAIN_RUBBLE) === 0) return false;
  }
  if (kind === CLASS_BLOCKED_THREE || kind === CLASS_BLOCKED_ONE) return false;
  return kind <= CLASS_PASSABLE_LIMIT || kind === CLASS_PASSABLE_SIX;
}

/**
 * Lists the grid indices where a friendly soldier is fighting (the tiles that native MapNoFightingFriendly refuses).
 * @param {Object} state city state with walkers
 * @returns {Set<number>} the blocked grid indices
 */
function friendlyFightTiles(state) {
  const blocked = new Set();
  const walkers = state.walkers ?? [];
  for (let id = 1; id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (walker && walker.isFriendly === 1 && walker.actionState === WalkerAction.fighting) {
      blocked.add(gridIndex(walker.x, walker.y));
    }
  }
  return blocked;
}

/**
 * Tells whether a legion can walk from one tile to another over the citizen routing grid (native
 * LegionCitizenRouteNoFerry). The start tile is always part of the field; the target is reached when the field gives it
 * a distance.
 * @param {Object} state city state with grids.citizenRouting, grids.terrain and walkers
 * @param {number} fromX start column
 * @param {number} fromY start row
 * @param {number} toX target column
 * @param {number} toY target row
 * @returns {boolean} true when the target can be reached on foot
 */
export function legionCitizenRouteNoFerry(state, fromX, fromY, toX, toY) {
  const grids = state.grids;
  if (!grids?.citizenRouting || !grids.terrain) return false;
  const inside = (x, y) => x >= 0 && y >= 0 && x < MAP_SIDE && y < MAP_SIDE;
  if (!inside(fromX, fromY) || !inside(toX, toY)) return false;
  const blocked = friendlyFightTiles(state);
  const cells = MAP_SIDE * MAP_SIDE;
  const distance = new Int32Array(cells);
  const queue = new Int32Array(cells);
  const start = gridIndex(fromX, fromY);
  const target = gridIndex(toX, toY);
  let head = 0;
  let tail = 0;
  distance[start] = 1;
  queue[tail] = start;
  tail += 1;
  while (head < tail) {
    const tile = queue[head];
    head += 1;
    if (tile === target) break;
    const tx = tile % MAP_SIDE;
    const ty = (tile - tx) / MAP_SIDE;
    for (const [dx, dy] of NEIGHBOURS) {
      const nx = tx + dx;
      const ny = ty + dy;
      if (!inside(nx, ny)) continue;
      const next = gridIndex(nx, ny);
      if (distance[next] !== 0 || blocked.has(next) || !routeTileAllowed(grids, next)) continue;
      distance[next] = distance[tile] + 1;
      queue[tail] = next;
      tail += 1;
    }
  }
  return distance[target] !== 0;
}

/**
 * Starts the march of a formation to a tile (native FormationLegionMoveToNative, the part that sets the order). The march
 * starts from the formation tile when it rides a ship, otherwise from its standard soldier. The order is refused when the
 * target is not reachable on foot, is the formation's own tile, or the formation is cursed by Seth.
 * @param {Object} state city state with formations, walkers and grids
 * @param {number} x target column
 * @param {number} y target row
 * @param {number} formationId formation index in state.formations
 * @param {number} quiet the native quiet flag; the warnings it guards are not ported, so it does not change the result
 * @returns {number} 1 when the order was set, 0 otherwise
 */
export function legionMoveTo(state, x, y, formationId, quiet) {
  const formation = state.formations?.[formationId];
  if (!formation) return 0;
  let fromX = formation.x;
  let fromY = formation.y;
  if (formation.shipWalkerId === 0) {
    const leader = state.walkers?.[formation.standardWalkerId];
    if (!leader) return 0;
    fromX = leader.x;
    fromY = leader.y;
  }
  if (!legionCitizenRouteNoFerry(state, fromX, fromY, x, y)) return 0;
  if (x === formation.x && y === formation.y) return 0;
  if (formation.cursedBySeth !== 0) return 0;
  formation.orderX = x;
  formation.orderY = y;
  formation.isAtFort = 0;
  return 1;
}
