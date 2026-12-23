// Tests for the native RequestTravelMonths port (js/sim/requests.js requestTravelMonths): the invasion route and the
// trade-city route with its route search, and the empire decoders that feed them (mapObject, pathLength).
import { test } from "node:test";
import assert from "node:assert/strict";
import { EventType } from "../js/sim/events.js";
import { requestTravelMonths } from "../js/sim/requests.js";
import { decodeEmpireCities, decodeEmpireRoutes, CITY_RECORD_BYTES, ROUTE_BYTES, EmpireObjectKind, EmpireCityType } from "../js/sim/empire.js";

/**
 * Builds a city state with the given routes, objects and cities.
 * @param {Object} empire empire tables (routes, objects, cities)
 * @returns {Object} city state
 */
function makeState(empire) {
  return { city: {}, empire: { routes: [], objects: [], cities: [], ...empire } };
}

/**
 * Builds a route record with the fields the travel months read.
 * @param {Object} overrides fields replaced on the route
 * @returns {Object} route record
 */
function makeRoute(overrides = {}) {
  return { step: 1, pathLength: 800, pointCount: 3, inUse: true, firstObject: 0, lastObject: 1, ...overrides };
}

/**
 * Builds a trade request event on a route.
 * @param {Object} overrides fields replaced on the event
 * @returns {Object} request event record
 */
function makeTradeEvent(overrides = {}) {
  return { type: EventType.request, routeRuntimeValue: 0, invasionValue: 0, ...overrides };
}

const OUR_CITY = { index: 0, kind: EmpireObjectKind.City, cityType: EmpireCityType.Ours };
const FOREIGN_CITY = { index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.Foreign };

test("a trade request uses its city route: path length times step over 400, at least one month", () => {
  const state = makeState({
    routes: [makeRoute({ pathLength: 800, step: 1 }), makeRoute({ pathLength: 100, step: 1 })],
    objects: [],
    cities: [{ inUse: 1, routeId: 0, mapObject: 1 }, { inUse: 1, routeId: 1, mapObject: 1 }],
  });
  assert.equal(requestTravelMonths(state, makeTradeEvent({ routeRuntimeValue: 0 })), 2);
  assert.equal(requestTravelMonths(state, makeTradeEvent({ routeRuntimeValue: 1 })), 1);
});

test("an event type without a trade city has no travel months", () => {
  const state = makeState({ routes: [makeRoute()], objects: [OUR_CITY], cities: [{ inUse: 1, routeId: 0, mapObject: 1 }] });
  assert.equal(requestTravelMonths(state, { type: EventType.earthquake, routeRuntimeValue: 0 }), 0);
});

test("the trade route search clears routes with fewer than two points until it finds the joining route", () => {
  const routes = [
    makeRoute({ pointCount: 1, firstObject: 2, lastObject: 2 }),
    makeRoute({ pointCount: 3, firstObject: 1, lastObject: 0 }),
    makeRoute({ pointCount: 1, firstObject: 2, lastObject: 2 }),
  ];
  const state = makeState({
    routes,
    objects: [OUR_CITY, FOREIGN_CITY],
    cities: [{ inUse: 1, routeId: 0, mapObject: 1 }],
  });
  assert.equal(requestTravelMonths(state, makeTradeEvent({ routeRuntimeValue: 0 })), 2);
  assert.equal(routes[0].inUse, false);
  assert.equal(routes[1].inUse, true);
  assert.equal(routes[2].inUse, true, "the scan stops at the joining route, so later routes keep their use");
});

test("without one of our cities the route search changes no route", () => {
  const routes = [makeRoute({ pointCount: 1 })];
  const state = makeState({ routes, objects: [FOREIGN_CITY], cities: [{ inUse: 1, routeId: 0, mapObject: 1 }] });
  assert.equal(requestTravelMonths(state, makeTradeEvent()), 2);
  assert.equal(routes[0].inUse, true);
});

test("an invasion uses its invasion route when that route is in use", () => {
  const state = makeState({ routes: [makeRoute(), makeRoute({ pathLength: 1200, pointCount: 4 })], objects: [], cities: [] });
  assert.equal(requestTravelMonths(state, { type: EventType.invasion, invasionValue: 1, routeRuntimeValue: 0 }), 3);
});

test("an invasion route with at most one point is cleared and gives no travel months", () => {
  const routes = [makeRoute({ pointCount: 1 })];
  const state = makeState({ routes, objects: [], cities: [] });
  assert.equal(requestTravelMonths(state, { type: EventType.invasion, invasionValue: 0 }), 0);
  assert.equal(routes[0].inUse, false);
});

test("an invasion route out of range or not in use gives no travel months", () => {
  const state = makeState({ routes: [makeRoute({ inUse: false })], objects: [], cities: [] });
  assert.equal(requestTravelMonths(state, { type: EventType.invasion, invasionValue: 0 }), 0);
  assert.equal(requestTravelMonths(state, { type: EventType.invasion, invasionValue: 50 }), 0);
  assert.equal(requestTravelMonths(state, { type: EventType.invasion, invasionValue: -1 }), 0);
});

test("the empire decoders read the city map object and the stored route path length", () => {
  const city = new Uint8Array(CITY_RECORD_BYTES);
  new DataView(city.buffer).setInt16(86, 7, true);
  city[4] = 3;
  const [decodedCity] = decodeEmpireCities(city);
  assert.equal(decodedCity.mapObject, 7);
  assert.equal(decodedCity.routeId, 3);

  const route = new Uint8Array(ROUTE_BYTES);
  route[0] = 2;
  route[321] = 2;
  route[322] = 1;
  new DataView(route.buffer).setInt32(308, 800, true);
  const [decodedRoute] = decodeEmpireRoutes(route);
  assert.equal(decodedRoute.pathLength, 800);
  assert.equal(decodedRoute.step, 2);
  assert.equal(decodedRoute.inUse, true);
});
