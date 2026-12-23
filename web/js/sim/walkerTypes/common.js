/**
 * Helpers shared by the per-type walker modules of web/js/sim/walkerTypes: death and frame steps, the image
 * group a walker draws with, road search around a footprint and the route step.
 * Original owners: game/walker/ServiceRoamersLive.c (image formula), game/walker/WalkerStateIds.h (dead state),
 * game/map/RoadAccess.c (road within radius, reduced to a ring search here).
 */
import { WalkerState } from "../cityState.js";
import { routeTick, removeHeldRoute, walkerFacing, isRoadTile, speedScheduleStep, WalkerDirection } from "../walkers.js";
import { gridOffsetOf } from "../migration.js";
import { walkerImageFacing } from "../walkerImages.js";

/** Width of the city grid in cells (game/map: 228 cells per row). */
const GRID_SIZE = 228;

/**
 * Marks a walker dead; the tick removes it (native WalkerStateDead).
 * @param {Object} walker walker record
 * @returns {void}
 */
export function setDead(walker) {
  walker.state = WalkerState.Dead;
}

/**
 * Advances the animation frame of a walker and wraps it at the frame count (native `if (++frame >= n) frame = 0`).
 * @param {Object} walker walker record (animationFrame is updated)
 * @param {number} frames number of frames before the wrap
 * @returns {void}
 */
export function advanceAnimation(walker, frames) {
  walker.animationFrame += 1;
  if (walker.animationFrame >= frames) walker.animationFrame = 0;
}

/**
 * Sets the image a walker draws with: an image group and an offset inside it (walkerImage reads both).
 * @param {Object} walker walker record (imageGroup and imageOffset are updated)
 * @param {number} group image group number (game/assets/ImageGroups.h)
 * @param {number} offset image offset inside the group
 * @returns {void}
 */
export function setImage(walker, group, offset) {
  walker.imageGroup = group;
  walker.imageOffset = offset;
}

/**
 * Image facing of a walker relative to the city orientation (native imageDirection after the orientation subtraction).
 * @param {Object} walker walker record (direction, previousDirection)
 * @param {Object} state city state with the optional orientation (defaults to 0)
 * @returns {number} facing 0 to 7
 */
export function imageFacing(walker, state) {
  return walkerImageFacing(walkerFacing(walker), state.orientation ?? 0);
}

/**
 * Runs one route step of a walker toward its destination (the native move at the walker's speed is one tile per
 * tick here until the speed schedules are wired per type).
 * @param {Object} state city state with grids.terrain
 * @param {Object} walker walker record with a destination
 * @returns {number} the walker direction after the step
 */
export function routeStep(state, walker) {
  if (!state.grids?.terrain) return walker.direction;
  routeTick(walker, state.grids);
  return walker.direction;
}

/**
 * Moves a walker toward its destination tile for one tick at its type speed times a factor (native WalkerSpeedScheduleLive
 * into the route step): the destination tile is read from destinationX and destinationY, the figure speed gives the speed
 * mode, and the schedule gives the number of route steps. A route that ends (lost, arrived or reroute) stops the steps.
 * @param {Object} state city state with grids, figureSpeeds and the optional mapOrigin
 * @param {Object} walker walker record, updated in place
 * @param {number} [factor] speed factor (2 for a flight)
 * @param {boolean} [keepAlive] true to keep a lost walker alive (the animals decide what a lost route means)
 * @returns {number} the walker direction after the move
 */
export function moveWalker(state, walker, factor = 1, keepAlive = false) {
  if (!state.grids?.terrain) return walker.direction;
  // A cleared destination is how the walker actions give up their route (native RemoveRoute after a reroute): the route
  // found before is dropped, so the next step searches a new one around the obstacle.
  if (walker.destinationGridOffset === 0) removeHeldRoute(walker);
  walker.destinationGridOffset = gridOffsetOf(walker.destinationX, walker.destinationY, state.mapOrigin ?? state.gridStart ?? 0);
  const mode = Math.trunc(((state.figureSpeeds && state.figureSpeeds[walker.type]) || 0) * factor);
  speedScheduleStep(walker, mode, (w, steps) => {
    for (let step = 0; step < steps; step += 1) {
      routeTick(w, state.grids, 0, state);
      if (keepAlive && w.state === WalkerState.Dead) w.state = WalkerState.Alive;
      if (w.direction === WalkerDirection.lost || w.direction === WalkerDirection.arrived
        || w.direction === WalkerDirection.reroute) break;
    }
    return w.direction;
  });
  return walker.direction;
}

/**
 * Finds a road tile within a radius around a building footprint (native RoadWithin): rings from 1 to radius around
 * the footprint, each ring read in row order, clipped to the map.
 * @param {Object} state city state with grids.terrain and the optional mapOrigin
 * @param {number} x footprint column
 * @param {number} y footprint row
 * @param {number} size footprint size in tiles
 * @param {number} radius outermost ring to search
 * @returns {{x: number, y: number} | null} the road tile, or null when none lies within the radius
 */
export function findRoadWithin(state, x, y, size, radius) {
  const grids = state.grids;
  if (!grids?.terrain) return null;
  const origin = state.mapOrigin ?? 0;
  const span = Math.max(1, size | 0);
  for (let ring = 1; ring <= radius; ring += 1) {
    for (let ty = y - ring; ty < y + span + ring; ty += 1) {
      for (let tx = x - ring; tx < x + span + ring; tx += 1) {
        const onRing = tx === x - ring || tx === x + span - 1 + ring || ty === y - ring || ty === y + span - 1 + ring;
        if (!onRing || tx < 0 || ty < 0 || tx >= GRID_SIZE || ty >= GRID_SIZE) continue;
        if (isRoadTile(grids, origin + ty * GRID_SIZE + tx)) return { x: tx, y: ty };
      }
    }
  }
  return null;
}

/**
 * Whether a building (by its record) has a road within the radius of its footprint.
 * @param {Object} state city state
 * @param {{x: number, y: number, size: number}} building building record
 * @param {number} radius outermost ring to search
 * @returns {boolean} true when a road tile is found
 */
export function roadNearBuilding(state, building, radius) {
  return findRoadWithin(state, building.x, building.y, building.size, radius) !== null;
}

