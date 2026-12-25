// Tests for the empire steps of a load and of a save (js/sim/empireLoad.js): the routes are sampled again, routes the read
// does not keep are emptied, and the end cities are found from the picture size of the city records.
import { test } from "node:test";
import assert from "node:assert/strict";
import { bindRouteCities, rebuildRoutes, refreshLoadedEmpire } from "../js/sim/empireLoad.js";
import { EmpireCityType, EmpireObjectKind } from "../js/sim/empire.js";

/** Picture size every city of the fixture has. */
const CITY_SIZE = Object.freeze({ width: 10, height: 8 });
/** Size lookup of the fixture: every picture id has the same size. */
const sizeOf = () => CITY_SIZE;

/**
 * Builds a city object of the empire table.
 * @param {number} index record index
 * @param {number} x left edge of its picture
 * @param {number} y top edge of its picture
 * @param {Object} [fields] fields to override
 * @returns {Object} empire object
 */
function city(index, x, y, fields = {}) {
  return { index, kind: EmpireObjectKind.City, inUse: 1, x, y, imageId: 100, ...fields };
}

/**
 * Builds a route as the empire reader gives it.
 * @param {Array<[number, number]>} points route points
 * @param {Object} [fields] fields to override
 * @returns {Object} empire route
 */
function route(points, fields = {}) {
  return {
    step: 5, kind: 1, inUse: true, points: points.map(([x, y]) => ({ x, y })), storedPointCount: points.length,
    pathBuffer: 0, pathCapacity: 0, pathLength: 0, path: [], firstObject: -1, lastObject: -1, ...fields,
  };
}

test("the ends of a route bind to the cities whose picture holds them, edges included", () => {
  const objects = [city(0, 0, 0), city(1, 100, 50)];
  const line = route([[10, 8], [60, 30], [100, 50]]);
  bindRouteCities(line, objects, sizeOf);
  assert.equal(line.firstObject, 0);
  assert.equal(line.lastObject, 1);
});

test("an end outside every city picture stays unbound and the last matching city wins", () => {
  const objects = [city(0, 0, 0), city(1, 5, 5), city(2, 200, 200, { inUse: 0 }), { index: 3, kind: EmpireObjectKind.Ornament, inUse: 1, x: 200, y: 200, imageId: 1 }];
  const line = route([[6, 6], [205, 205]]);
  bindRouteCities(line, objects, sizeOf);
  assert.equal(line.firstObject, 1);
  assert.equal(line.lastObject, -1);
});

test("a route without points is bound to no city", () => {
  const line = route([], { firstObject: 4, lastObject: 5 });
  bindRouteCities(line, [city(0, 0, 0)], sizeOf);
  assert.deepEqual([line.firstObject, line.lastObject], [-1, -1]);
});

test("the rebuild samples a kept route, sets its path length and binds its ends", () => {
  const objects = [city(0, 0, 0), city(1, 40, 0)];
  const routes = [route([[1, 1], [2, 2]]), route([[5, 4], [45, 4]])];
  rebuildRoutes(routes, objects, sizeOf);
  /* Route 0 loses its points. */
  assert.equal(routes[0].points.length, 0);
  assert.equal(routes[0].pathLength, 0);
  /* A straight segment of 40 pixels in steps of 5 has nine samples, both ends included. */
  assert.equal(routes[1].pathLength, 9);
  assert.equal(routes[1].path.length, 9);
  assert.deepEqual(routes[1].path[0], { x: 5, y: 4, segment: 0 });
  assert.deepEqual(routes[1].path[8], { x: 45, y: 4, segment: 0 });
  assert.deepEqual([routes[1].firstObject, routes[1].lastObject], [0, 1]);
});

test("a route with a buffer in its record, an unknown kind or a step outside 1 to 50 is emptied", () => {
  const objects = [city(0, 0, 0)];
  const variants = [{ pathBuffer: 1234 }, { pathCapacity: 8 }, { kind: 3 }, { step: 0 }, { step: 51 }, { storedPointCount: 51 }];
  for (const fields of variants) {
    const routes = [route([]), route([[1, 1], [9, 1]], { firstObject: 0, lastObject: 0, ...fields })];
    rebuildRoutes(routes, objects, sizeOf);
    const emptied = routes[1];
    assert.equal(emptied.points.length, 0, JSON.stringify(fields));
    assert.equal(emptied.pathLength, 0);
    assert.equal(emptied.step, 5);
    assert.equal(emptied.kind, 1);
    assert.equal(emptied.inUse, false);
    assert.deepEqual([emptied.firstObject, emptied.lastObject], [-1, -1]);
    assert.deepEqual([emptied.pathBuffer, emptied.pathCapacity], [0, 0]);
  }
});

/** Fixture library: one library whose image n has the runtime id FIRST_RUNTIME_ID + n, and tag n names image n - 1. */
const FIRST_RUNTIME_ID = 1000;
const LIBRARY_IMAGES = 600;
/** Image groups the load step reads: the first ornament picture, the ornament limit and the default city picture. */
const ORNAMENT_FIRST_GROUP = 459;
const ORNAMENT_LIMIT_GROUP = 460;
const CITY_DEFAULT_GROUP = 274;

/**
 * Builds a game context with one image library for the load step.
 * @returns {Object} context with imageTags, runtimeImages and sprites
 */
function imageContext() {
  return {
    imageTags: Array.from({ length: ORNAMENT_LIMIT_GROUP }, (_, i) => ({ library: "fixture", imageIndex: i })),
    runtimeImages: [{ name: "fixture", first: FIRST_RUNTIME_ID, last: FIRST_RUNTIME_ID + LIBRARY_IMAGES - 1, skip: 0, count: LIBRARY_IMAGES }],
    sprites: { library: async () => ({ images: Array.from({ length: LIBRARY_IMAGES }, (_, i) => ({ width: 20 + (i % 5), height: 30 + (i % 3) })) }) },
  };
}

test("the load step walks the whole object table: records in use behind the first unused one get their pictures and hold route ends", async () => {
  const ornamentBase = FIRST_RUNTIME_ID + ORNAMENT_FIRST_GROUP - 1;
  const ornamentLimit = FIRST_RUNTIME_ID + ORNAMENT_LIMIT_GROUP - 1;
  const cityImage = FIRST_RUNTIME_ID + CITY_DEFAULT_GROUP - 1;
  const strayOrnament = { index: 5, kind: EmpireObjectKind.Ornament, inUse: 176, imageOffset: 31941, imageId: 14408 };
  const smallOrnament = { index: 6, kind: EmpireObjectKind.Ornament, inUse: 1, imageOffset: 1, imageId: 0 };
  const strayCity = city(7, 300, 300, { cityType: EmpireCityType.Ours, nameId: 0, imageId: FIRST_RUNTIME_ID + 3, imageWidth: 0, imageHeight: 0 });
  const empire = {
    objects: [city(0, 0, 0, { cityType: EmpireCityType.Ours, nameId: 0, imageId: FIRST_RUNTIME_ID + 10 })],
    strayObjects: [strayOrnament, smallOrnament, strayCity],
    routes: [route([]), route([[2, 2], [305, 305]])],
  };
  await refreshLoadedEmpire(imageContext(), empire, 0);
  // An ornament takes its offset from the first ornament picture, up to the limit.
  assert.equal(strayOrnament.imageId, ornamentLimit);
  assert.equal(smallOrnament.imageId, ornamentBase + 1);
  // A city behind the first unused record takes its city picture and the size of that picture.
  const local = CITY_DEFAULT_GROUP - 1;
  assert.deepEqual([strayCity.imageId, strayCity.imageWidth, strayCity.imageHeight], [cityImage, 20 + (local % 5), 30 + (local % 3)]);
  // The route ends were bound before the pictures changed: the end at 305, 305 lies on the picture the stray city stored.
  assert.deepEqual([empire.routes[1].firstObject, empire.routes[1].lastObject], [0, 7]);
});
