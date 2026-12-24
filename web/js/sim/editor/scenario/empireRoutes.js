/**
 * Trade routes in the empire editor: points, samples, end cities and the mouse edits of the two route tools (native
 * RouteGeometry.c, EditorRouteRemovePointLive, CityRouteButtons.c and state 15 of the input dispatcher).
 */
import { EmpireRouteKind, POINT_CAPACITY, rebuildRoutePath } from "../../empire.js";
import { isCity } from "./resources.js";
import { int16 } from "./numericInput.js";

/** Routes that can be edited: 1 to 19. */
export const FIRST_ROUTE = 1;
export const ROUTE_LIMIT = 20;
/** Distance from a point at which the mouse still picks it. */
const PICK_DISTANCE = 8;

/**
 * Finds the cities at both ends of a route (EditorRouteBindCities); the last overlapping city wins.
 * @param {Object} route route, updated in place
 * @param {Object[]} objects empire objects with their picture sizes
 * @returns {void}
 */
export function bindRouteCities(route, objects) {
  route.firstObject = -1;
  route.lastObject = -1;
  if (route.points.length === 0) return;
  const holds = (city, point) => point.x >= city.x && point.x <= city.x + city.imageWidth && point.y >= city.y && point.y <= city.y + city.imageHeight;
  for (const city of objects) {
    if (!isCity(city)) continue;
    if (holds(city, route.points[0])) route.firstObject = city.index;
    if (holds(city, route.points.at(-1))) route.lastObject = city.index;
  }
}

/**
 * Samples a route again after a change and finds its end cities.
 * @param {Object} route route, updated in place
 * @param {Object[]} objects empire objects
 * @returns {void}
 */
export function resampleRoute(route, objects) {
  route.path = rebuildRoutePath(route);
  bindRouteCities(route, objects);
}

/**
 * Removes all points of a route (EditorRouteClear).
 * @param {Object} route route, updated in place
 * @returns {void}
 */
export function clearRoute(route) {
  route.points = [];
  route.path = [];
}

/**
 * Point or segment of a route under a position (EditorRoutePointAt).
 * @param {Object} route route
 * @param {{x: number, y: number}} at position on the map
 * @returns {{index: number, onPoint: boolean}} point index, or the segment index of a sample, or -1
 */
export function routePointAt(route, at) {
  const near = (point) => Math.abs(point.x - at.x) <= PICK_DISTANCE && Math.abs(point.y - at.y) <= PICK_DISTANCE;
  const index = route.points.findIndex(near);
  if (index >= 0) return { index, onPoint: true };
  return { index: route.path.find(near)?.segment ?? -1, onPoint: false };
}

/**
 * Moves a point of a route.
 * @param {Object} route route, updated in place
 * @param {number} index point index; one past the points is ignored
 * @param {{x: number, y: number}} at position on the map
 * @param {Object[]} objects empire objects
 * @returns {void}
 */
export function moveRoutePoint(route, index, at, objects) {
  if (index < 0 || index >= route.points.length) return;
  route.points[index] = { x: int16(at.x), y: int16(at.y) };
  resampleRoute(route, objects);
}

/**
 * Inserts a point, when the route still has room.
 * @param {Object} route route, updated in place
 * @param {number} index place of the point
 * @param {{x: number, y: number}} at position on the map
 * @param {Object[]} objects empire objects
 * @returns {boolean} false when the route is full
 */
export function insertRoutePoint(route, index, at, objects) {
  if (route.points.length >= POINT_CAPACITY) return false;
  route.points.splice(index, 0, { x: int16(at.x), y: int16(at.y) });
  resampleRoute(route, objects);
  return true;
}

/**
 * Press of the left button with the route tool: on a segment it adds a point that follows the mouse, on a point it
 * moves it there, elsewhere it selects the route under the mouse.
 * @param {Object[]} routes routes, updated in place
 * @param {number} selected selected route
 * @param {{x: number, y: number}} at position on the map
 * @param {Object[]} objects empire objects
 * @returns {{selected: number, drag: number}} the selected route and the point that follows the mouse, -1 for none
 */
export function pressRoute(routes, selected, at, objects) {
  const route = routeAt(routes, selected);
  const { index, onPoint } = routePointAt(route, at);
  if (index >= 0 && onPoint) {
    moveRoutePoint(route, index, at, objects);
    return { selected, drag: index };
  }
  if (index >= 0) return { selected, drag: insertRoutePoint(route, index + 1, at, objects) ? index + 1 : -1 };
  const other = routes.findIndex((candidate) => routePointAt(candidate, at).index >= 0);
  return { selected: other >= 0 ? other : selected, drag: -1 };
}

/**
 * Removes the point under the mouse (right button with the route tool); a route with one point left is deleted.
 * @param {Object} route route, updated in place
 * @param {{x: number, y: number}} at position on the map
 * @param {Object[]} objects empire objects
 * @returns {boolean} true when a point was removed
 */
export function removeRoutePoint(route, at, objects) {
  const { index, onPoint } = routePointAt(route, at);
  if (index < 0 || !onPoint) return false;
  route.points.splice(index, 1);
  resampleRoute(route, objects);
  if (route.points.length <= 1) {
    route.inUse = 0;
    clearRoute(route);
  }
  return true;
}

/**
 * Click with the new route tool: the first one starts the route, each one fixes the moving end and adds a new one.
 * @param {Object} route route, updated in place
 * @param {{x: number, y: number}} at position on the map
 * @param {Object[]} objects empire objects
 * @returns {void}
 */
export function extendRoute(route, at, objects) {
  if (route.points.length === 0) {
    route.inUse = 1;
    insertRoutePoint(route, 0, at, objects);
  } else moveRoutePoint(route, route.points.length - 1, at, objects);
  insertRoutePoint(route, route.points.length, at, objects);
}

/**
 * Switches a route between land and sea (EditorRouteToggleKind).
 * @param {Object} route route, updated in place
 * @returns {void}
 */
export function toggleRouteKind(route) {
  route.kind = route.kind === EmpireRouteKind.Land ? EmpireRouteKind.Sea : EmpireRouteKind.Land;
}

/**
 * The selected route. With every route taken the selection is -1 (EmpireRouteFreeSlot): the native then reads and writes
 * the memory before the table. Here that is an empty record made anew on each call, so what is written to it is dropped.
 * @param {Object[]} routes routes
 * @param {number} selected selected route, or -1
 * @returns {Object} the route
 */
export function routeAt(routes, selected) {
  return routes[selected] ?? { index: selected, step: 0, kind: 0, inUse: 0, firstObject: -1, lastObject: -1, points: [], path: [] };
}

/**
 * First free route for the new route tool (EmpireRouteFreeSlot); a route with fewer than two points counts as free.
 * @param {Object[]} routes routes, updated in place
 * @returns {number} route index, or -1 when every route is taken
 */
export function freeRoute(routes) {
  for (let index = FIRST_ROUTE; index < ROUTE_LIMIT; index += 1) {
    if (routes[index].points.length < 2) routes[index].inUse = 0;
    if (routes[index].inUse === 0) return index;
  }
  return -1;
}
