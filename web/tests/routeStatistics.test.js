import test from "node:test";
import assert from "node:assert/strict";
import { bindRouteStatistics, countRouteSearch, countWeightedSearch } from "../js/sim/routeStatistics.js";
import { forEachClippedRectTile } from "../js/sim/surfaceBounds.js";

test("route statistics: a search counts once and a weighted search counts both counters", () => {
  const state = { routeSearchCount: 2147483647 };
  bindRouteStatistics(state);
  countRouteSearch();
  assert.equal(state.routeSearchCount, -2147483648);
  state.routeSearchCount = 0;
  countWeightedSearch();
  assert.equal(state.routeSearchCount, 1);
  assert.equal(state.weightedRouteCount, 1);
  bindRouteStatistics(null);
  countRouteSearch();
  assert.equal(state.routeSearchCount, 1);
});

test("clipped rectangle visits only the rectangle inside the map", () => {
  const seen = [];
  forEachClippedRectTile({}, { left: -3, top: 5, right: 1, bottom: 6 }, (index, x, y) => seen.push([x, y]));
  assert.deepEqual(seen, [[0, 5], [1, 5], [0, 6], [1, 6]]);
});
