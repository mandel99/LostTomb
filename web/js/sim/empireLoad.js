/**
 * The empire steps of a native load and of a native save. The saved-game read samples every trade route again and finds
 * the cities at its two ends (ScenarioRoutesRebuild with SavedRouteRebuild and SavedRouteBindCities,
 * game/scenario/ScenarioStateRead.c and SavedRoutes.c); the load then gives the map objects their pictures
 * (EmpireRefreshObjectImages and EmpireRefreshCityImageDimensions, two steps of SavedGameInitialize); and a saved-game
 * write ends with the same route work (RebuildRoutes of game/scenario/ScenarioSaveLive.c).
 *
 * A city holds a route end when the end lies on the city's picture, and the picture is the one the city record names at
 * that moment. The read looks before the pictures are refreshed, so the picture ids stored in the file decide: an end that
 * such a picture does not cover stays without a city until the next save binds it again.
 */
import { locateRuntimeImage } from "../core/startup.js";
import { groupRuntimeId } from "./buildingImages.js";
import { EmpireObjectKind, POINT_CAPACITY, appendSegmentSamples } from "./empire.js";
import { empireCityImage, refreshEmpireCityDimensions, refreshEmpireObjectImages } from "./empireCityImage.js";

/** Image groups of the empire ornaments: the first image and the image limit (native ImageGroupEmpireOrnamentFirst and Last). */
const ORNAMENT_GROUP = Object.freeze({ first: 459, last: 460 });
/** Largest route kind and largest sample step of a route the read keeps. */
const ROUTE_KIND_LIMIT = 2;
const ROUTE_STEP_LIMIT = 50;
/** Sample step and kind of a route the read resets. */
const RESET_STEP = 5;
const RESET_KIND = 1;
/** Value of a route end without a city. */
const NO_OBJECT = -1;
/** Picture whose size stands in for a picture id past the image table. */
const FIRST_IMAGE = 0;

/** Empires whose routes and object pictures were refreshed after their load. */
const refreshedEmpires = new WeakSet();

/**
 * Number of runtime images of the loaded libraries: the first id past the last library (native image count).
 * @param {{runtimeImages: Array<{count: number, last: number}>}} context game context
 * @returns {number} the image count
 */
function runtimeImageCount(context) {
  return Math.max(0, ...context.runtimeImages.filter((entry) => entry.count > 0).map((entry) => entry.last + 1));
}

/**
 * Reads the sizes of runtime images from their libraries.
 * @param {{runtimeImages: Object[], sprites: {library: Function}}} context game context
 * @param {Iterable<number>} ids runtime image ids
 * @returns {Promise<Map<number, {width: number, height: number}>>} size by image id; an id no library holds has no size
 */
async function runtimeImageSizes(context, ids) {
  const sizes = new Map();
  for (const id of new Set(ids)) {
    const location = locateRuntimeImage(context.runtimeImages, id);
    const image = location ? (await context.sprites.library(location.library)).images[location.imageIndex] : null;
    sizes.set(id, { width: image?.width ?? 0, height: image?.height ?? 0 });
  }
  return sizes;
}

/**
 * Finds the cities at the two ends of a route (native SavedRouteBindCities): a city in use holds an end that lies on its
 * picture, edges included, and the last such city of the table wins.
 * @param {{points: Array<{x: number, y: number}>, firstObject: number, lastObject: number}} route route, updated in place
 * @param {Array<{index: number, kind: number, inUse: number, x: number, y: number, imageId: number}>} objects empire objects
 * @param {(imageId: number) => {width: number, height: number}} sizeOf size of the picture a city record names
 * @returns {void}
 */
export function bindRouteCities(route, objects, sizeOf) {
  route.firstObject = NO_OBJECT;
  route.lastObject = NO_OBJECT;
  if (route.points.length === 0) return;
  const first = route.points[0];
  const last = route.points[route.points.length - 1];
  for (const object of objects) {
    if (object.kind !== EmpireObjectKind.City || !object.inUse) continue;
    const { width, height } = sizeOf(object.imageId);
    const holds = (point) => point.x >= object.x && point.x <= object.x + width && point.y >= object.y && point.y <= object.y + height;
    if (holds(first)) route.firstObject = object.index;
    if (holds(last)) route.lastObject = object.index;
  }
}

/**
 * Samples a route again (native SavedRouteRebuild). The path length first takes the estimate of one sample per pixel of
 * the longer side of every segment; a segment that would start past that estimate ends the work, and the route then keeps
 * the estimate and its end cities.
 * @param {Object} route route with step and points, gets path and pathLength
 * @returns {boolean} true when every segment was sampled
 */
function sampleRoute(route) {
  let estimate = 0;
  for (let i = 1; i < route.points.length; i += 1) {
    const dx = Math.abs(route.points[i].x - route.points[i - 1].x);
    const dy = Math.abs(route.points[i].y - route.points[i - 1].y);
    estimate += 1 + Math.max(dx, dy);
  }
  route.pathLength = estimate;
  const samples = [];
  route.path = samples;
  for (let i = 1; i < route.points.length; i += 1) {
    if (samples.length > route.pathLength) return false;
    appendSegmentSamples(samples, route, i);
  }
  route.pathLength = samples.length;
  return true;
}

/**
 * Empties a route the read does not keep (the reset branch of ScenarioRoutesRebuild).
 * @param {Object} route route, updated in place
 * @returns {void}
 */
function resetRoute(route) {
  Object.assign(route, {
    pathLength: 0, points: [], pointCount: 0, storedPointCount: 0, path: [], step: RESET_STEP, inUse: false,
    firstObject: NO_OBJECT, lastObject: NO_OBJECT, kind: RESET_KIND,
  });
}

/**
 * Samples every route again and finds its end cities (native ScenarioRoutesRebuild of a read, RebuildRoutes of a write).
 * Route 0 loses its points first. A route with a sample buffer in its record, too many points, an unknown kind or a step
 * outside 1 to 50 is emptied instead.
 * @param {Object[]} routes empire routes, updated in place
 * @param {Object[]} objects empire objects
 * @param {(imageId: number) => {width: number, height: number}} sizeOf size of the picture a city record names
 * @returns {void}
 */
export function rebuildRoutes(routes, objects, sizeOf) {
  if (routes[0]) Object.assign(routes[0], { points: [], pointCount: 0, storedPointCount: 0, pathLength: 0 });
  for (const route of routes) {
    const kept = !route.pathBuffer && !route.pathCapacity && (route.storedPointCount ?? route.points.length) <= POINT_CAPACITY
      && route.kind <= ROUTE_KIND_LIMIT && route.step >= 1 && route.step <= ROUTE_STEP_LIMIT;
    // The samples of the port are route.path; the buffer cells of the record are empty from here on, as a write leaves them.
    route.pathBuffer = 0;
    route.pathCapacity = 0;
    if (!kept) resetRoute(route);
    else if (sampleRoute(route)) bindRouteCities(route, objects, sizeOf);
  }
}

/**
 * Every record in use of the object table, in table order: the objects of the map and the records in use behind the first
 * unused one. The load and save steps walk the whole table, as the native loops over all its records do.
 * @param {{objects: Object[], strayObjects?: Object[]}} empire empire of readEmpire
 * @returns {Object[]} the records
 */
function tableObjects(empire) {
  return empire.strayObjects?.length ? [...empire.objects, ...empire.strayObjects] : empire.objects;
}

/**
 * Samples the routes of an empire and binds their ends with the pictures the city records name now.
 * @param {{runtimeImages: Object[], sprites: {library: Function}}} context game context
 * @param {{routes: Object[], objects: Object[], strayObjects?: Object[]}} empire empire of readEmpire, updated in place
 * @returns {Promise<void>}
 */
async function rebuildEmpireRoutes(context, empire) {
  const imageCount = runtimeImageCount(context);
  const pictureOf = (imageId) => (imageId < imageCount ? imageId : FIRST_IMAGE);
  const objects = tableObjects(empire);
  const cities = objects.filter((object) => object.kind === EmpireObjectKind.City && object.inUse);
  const sizes = await runtimeImageSizes(context, cities.map((city) => pictureOf(city.imageId)));
  rebuildRoutes(empire.routes, objects, (imageId) => sizes.get(pictureOf(imageId)));
}

/**
 * Runs the empire steps of a load once for an empire: the routes are sampled and bound with the picture ids of the file,
 * then the cities take their city picture and its size and the ornaments their offset from the first ornament picture, up
 * to the limit. Without the image tags (no game folder read) the empire stays as read.
 * @param {Object|null} context game context with imageTags, runtimeImages and sprites
 * @param {{routes: Object[], objects: Object[]}} empire empire of readEmpire, updated in place
 * @param {number} scenarioRank the scenario's initial rank
 * @returns {Promise<Object>} the empire
 */
export async function refreshLoadedEmpire(context, empire, scenarioRank) {
  if (!context?.imageTags || refreshedEmpires.has(empire)) return empire;
  refreshedEmpires.add(empire);
  await rebuildEmpireRoutes(context, empire);
  const objects = tableObjects(empire);
  refreshEmpireObjectImages(objects, {
    context, scenarioRank,
    defaultImageBase: groupRuntimeId(context, ORNAMENT_GROUP.first) ?? 0,
    defaultImageLimit: groupRuntimeId(context, ORNAMENT_GROUP.last) ?? 0,
  });
  const cities = objects.filter((object) => object.kind === EmpireObjectKind.City);
  const sizes = await runtimeImageSizes(context, [FIRST_IMAGE, ...cities.map((city) => empireCityImage(context, city, scenarioRank))]);
  refreshEmpireCityDimensions(objects, {
    context, scenarioRank, images: Object.fromEntries(sizes), imageCount: runtimeImageCount(context),
  });
  return empire;
}

/**
 * Runs the route work that ends a saved-game write: the routes are sampled again and bound with the pictures the cities
 * hold now, so an end the load left without a city finds it.
 * @param {Object|null} context game context with imageTags, runtimeImages and sprites
 * @param {{routes: Object[], objects: Object[]}|null|undefined} empire live empire, updated in place
 * @returns {Promise<void>}
 */
export async function rebuildRoutesAfterSave(context, empire) {
  if (!context?.imageTags || !empire) return;
  await rebuildEmpireRoutes(context, empire);
}
