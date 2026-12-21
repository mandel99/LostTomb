/**
 * Route search statistics: the two saved counters the routing searches advance (game/map: the search counter of the animal
 * routing context, saved as ChunkRouteSearchCount, and the weighted counter, saved as ChunkWeightedRouteCount). Every
 * distance fill of the routing (Search, StartSearch, MapRouteFindRoad, MapRouteFindLandFallback, MapRoutingEntertainerDistances,
 * MapRoutingCitizenAccess, LegionCitizenRouteNoFerry, MapRoutingWeightedDistances) adds one to the search counter; the weighted
 * fills (MapRoutingWeightedDistances, MapFindWeightedTargetLive) also add one to the weighted counter. The counters wrap as
 * 32-bit integers.
 */

/** The city state that holds the counters (state.routeSearchCount and state.weightedRouteCount), or null. */
let holder = null;

/**
 * Binds the city state whose counters the searches advance.
 * @param {Object|null} state city state
 * @returns {void}
 */
export function bindRouteStatistics(state) {
  holder = state;
}

/**
 * Counts one route search.
 * @returns {void}
 */
export function countRouteSearch() {
  if (holder) holder.routeSearchCount = ((holder.routeSearchCount ?? 0) + 1) | 0;
}

/**
 * Counts one weighted route search (a search that is also a weighted one).
 * @returns {void}
 */
export function countWeightedSearch() {
  countRouteSearch();
  if (holder) holder.weightedRouteCount = ((holder.weightedRouteCount ?? 0) + 1) | 0;
}
