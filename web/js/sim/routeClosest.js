/**
 * The route of a walker to the closest of several target tiles (native WalkerRouteToClosest, game/walker/RouteClosest.c).
 * The walker gives up its route, the search of its terrain usage picks the target tile that is reached first, that tile
 * becomes the walker's destination, and the route to it is stored in a free route slot at once, so the walker follows it
 * from its next step. The search runs, and is counted, also when no target is listed. A boat takes the water route to the
 * destination it already has.
 *
 * The searches and the path build are in routeSearch.js (closestTargetRoute), the route slots in routeSlotTable.js.
 */
import { closestTargetRoute } from "./routeSearch.js";
import { firstAvailableSlot, storeSlotRoute } from "./routeSlotTable.js";
import { removeHeldRoute } from "./walkers.js";

/** Row length of the city grid (native 228 tiles per row). */
const GRID_WIDTH = 228;

/** Water route search of the boats, installed by shipRouting.js (a registration keeps this module free of its imports). */
let boatRouteSearch = null;

/**
 * Installs the water route search of the boats (the boat branch of native WalkerRouteToClosest).
 * @param {((state: Object, walker: Object) => (ArrayLike<number> | null)) | null} search returns the facings of the water
 *   route to the walker's destination, or null without a route
 * @returns {void}
 */
export function setBoatRouteSearch(search) {
  boatRouteSearch = search;
}

/**
 * Whether a walker keeps its route in a route slot of its city: it is a record of the city's walker table.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {boolean} true for a record of state.walkers
 */
function usesRouteSlots(state, walker) {
  return Boolean(state.walkers) && walker.id > 0 && state.walkers[walker.id] === walker;
}

/**
 * Picks the closest of the target tiles for a walker and starts its route to it (native WalkerRouteToClosest).
 * A walker outside the city's walker table (a reduced state of a tool or test) has no route slot: it gets the destination and
 * searches its route with its first step.
 * @param {Object} state city state with grids, mapOrigin, walkers and the route slot table
 * @param {Object} walker the walker that searches (x, y, terrainUsage, isBoat), updated in place
 * @param {ArrayLike<number>} tiles grid indices of the target tiles
 * @returns {number} the 1 based index of the chosen target, or 0 when none is reached (a boat: the length of its route)
 */
export function routeToClosest(state, walker, tiles) {
  const slotted = usesRouteSlots(state, walker);
  if (!slotted) removeHeldRoute(walker);
  walker.slotLinkId = 0;
  walker.routeProgress = 0;
  walker.routeLength = 0;
  const slot = slotted ? firstAvailableSlot(state, walker) : 0;
  if (slotted && slot === 0) return 0;
  let choice;
  let path;
  if (walker.isBoat) {
    path = boatRouteSearch ? boatRouteSearch(state, walker) : null;
    choice = path ? path.length : 0;
  } else {
    const origin = state.mapOrigin ?? 0;
    const start = origin + walker.y * GRID_WIDTH + walker.x;
    ({ choice, path } = closestTargetRoute(state.grids, start, tiles, walker.terrainUsage ?? 0, state));
    if (!choice) return 0;
    const relative = tiles[choice - 1] - origin;
    walker.destinationX = relative % GRID_WIDTH;
    walker.destinationY = Math.trunc(relative / GRID_WIDTH);
  }
  // A target can be chosen even when no route to it could be built.
  if (slotted && path && path.length > 0) storeSlotRoute(state, walker, slot, path);
  return choice;
}
