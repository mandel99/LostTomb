/**
 * Helpers shared by the per-type walker modules of web/js/sim/walkerTypes: death and frame steps, the image
 * group a walker draws with, road search around a footprint and the route step.
 * Original owners: game/walker/ServiceRoamersLive.c (image formula), game/walker/WalkerStateIds.h (dead state),
 * game/map/BuildingAccessQueries.c (MapRoadExistsWithinDistance, ported in migration.js roadNear).
 */
import { WalkerState } from "../cityState.js";
import { removeHeldRoute, walkerFacing, moveAtTypeSpeed, RouteKind } from "../walkers.js";
import { gridOffsetOf, roadNear } from "../migration.js";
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
 * Image facing taken from the direction alone, as the native actions without the previousDirection fallback compute it:
 * the signed direction minus the orientation, plus 8 when negative. After a stop (directions 8 to 10) it exceeds 7, which
 * selects the first facings of the next frame like the native images do.
 * @param {Object} walker walker record (direction)
 * @param {Object} state city state with the optional orientation (defaults to 0)
 * @returns {number} facing
 */
export function rawImageFacing(walker, state) {
  const facing = ((walker.direction << 24) >> 24) - (state.orientation ?? 0);
  return facing < 0 ? facing + 8 : facing;
}

/**
 * Moves a walker one tick toward its destination tile at its type speed (native WalkerSpeedScheduleLive into the route
 * step, which reads the destination from destinationX and destinationY).
 * @param {Object} state city state with grids, figureSpeeds and the optional gridStart
 * @param {Object} walker walker record with a destination
 * @returns {number} the walker direction after the move
 */
export function routeStep(state, walker) {
  walker.destinationGridOffset = gridOffsetOf(walker.destinationX, walker.destinationY, state.gridStart ?? state.mapOrigin ?? 0);
  return moveAtTypeSpeed(state, walker);
}

/**
 * Moves a walker toward its destination tile for one tick at its type speed times a factor (native WalkerSpeedScheduleLive
 * into the route step): the destination tile is read from destinationX and destinationY, the figure speed gives the speed
 * mode, and the schedule gives the number of route steps. A route that ends (lost, arrived or reroute) stops the steps.
 * @param {Object} state city state with grids, figureSpeeds and the optional mapOrigin
 * @param {Object} walker walker record, updated in place
 * @param {number} [factor] speed factor (2 for a flight)
 * @returns {number} the walker direction after the move
 */
export function moveWalker(state, walker, factor = 1) {
  if (!state.grids?.terrain) return walker.direction;
  // A cleared destination is how the walker actions give up their route (native RemoveRoute after a reroute): the route
  // found before is dropped, so the next step searches a new one around the obstacle.
  if (walker.destinationGridOffset === 0) removeHeldRoute(walker);
  walker.destinationGridOffset = gridOffsetOf(walker.destinationX, walker.destinationY, state.mapOrigin ?? state.gridStart ?? 0);
  const mode = Math.trunc(((state.figureSpeeds && state.figureSpeeds[walker.type]) || 0) * factor);
  return moveAtTypeSpeed(state, walker, RouteKind.citizen, mode);
}

/**
 * Finds the road tile a footprint takes within a radius (native MapRoadExistsWithinDistance): the radii from 1 up are read
 * in row order, bridges are left out and the road of the best ranked road network wins.
 * @param {Object} state city state with grids.terrain and the optional mapOrigin
 * @param {number} x footprint column
 * @param {number} y footprint row
 * @param {number} size footprint size in tiles
 * @param {number} radius outermost ring to search
 * @returns {{x: number, y: number} | null} the road tile, or null when none lies within the radius
 */
export function findRoadWithin(state, x, y, size, radius) {
  const tile = roadNear(state, x, y, size, radius);
  if (tile < 0) return null;
  const cell = tile - (state.gridStart ?? state.mapOrigin ?? 0);
  return { x: cell % GRID_SIZE, y: Math.trunc(cell / GRID_SIZE) };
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

