// The road tile a walker with a home state leaves its building by and comes back to. The original searches any road within
// two tiles here, in ring order, while the walker is created at the road access of the building. That search often finds
// another road, so the hidden walk from the building ended there and the walker seemed to teleport. The web uses the road
// access for both ways, as for the walkers of the other buildings.
import { findRoadAccess } from "../walkerSpawn.js";
import { findRoadWithin } from "./common.js";

/** Road search distance around a home without a road access (the search of the original). */
const HOME_ROAD_DISTANCE = 2;

/**
 * Finds the road tile of a home: its road access now, else the first road within two tiles.
 * @param {Object} state city state with grids
 * @param {{x: number, y: number, size: number} | null | undefined} home building record of the walker
 * @returns {{x: number, y: number} | null} the road tile, or null without a home or a road
 */
export function findHomeRoad(state, home) {
  if (!home) return null;
  return findRoadAccess(state.grids, home, state.mapOrigin ?? 0, state)
    ?? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_DISTANCE);
}
