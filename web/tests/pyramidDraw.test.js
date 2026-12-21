import test from "node:test";
import assert from "node:assert/strict";
import { monumentPartCoordinates, pyramidWalkerPixelOffset } from "../js/sim/monumentPartCoordinates.js";
import { drawPyramidPart } from "../js/render/pyramidDraw.js";
import { REGULAR_OFFSETS } from "../js/sim/pyramidCoordinateData.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** A pyramid part record with the given work state. */
function part(extra = {}) {
  return {
    buildingType: BuildingType.Pyramid, subtype: 0, pyramidSizeVariant: 0, pyramidWorkRow: 0, pyramidTargetLayers: 0, originX: 0,
    x: 10, y: 10, gridOffset: 10 * MAP_SIDE + 10, roadAccessX: 8, roadAccessY: 8, ...extra,
  };
}

test("a work step below one stands at the foot of the part", () => {
  assert.deepEqual(monumentPartCoordinates([{}, part()], 1, 0, 0, 29, 15, 0), { x: 0, y: 15 });
});

test("a work step takes the tier height and the shape offset of the regular styles", () => {
  const buildings = [{}, part({ pyramidWorkRow: 1, pyramidTargetLayers: 2 })];
  // A part still being layered uses shape 8: slot 48 of the offsets, then the part origin (30, -15) and the final shift (1, 19).
  const at = monumentPartCoordinates(buildings, 1, 1, 0, 29, 15, 0);
  assert.deepEqual(at, { x: 30 + REGULAR_OFFSETS[96] + 1, y: -15 + REGULAR_OFFSETS[97] + 19 });
  // The second tier (step 7) lifts by 90 pixels.
  assert.equal(monumentPartCoordinates(buildings, 1, 7, 0, 29, 15, 0).y, at.y - 90);
});

test("a walker that has reached its position stands on it", () => {
  const buildings = [{}, part({ pyramidWorkRow: 1, pyramidTargetLayers: 2 })];
  const walker = { monumentFromBuilding: 1, monumentFromPosition: 0, monumentToBuilding: 1, monumentToPosition: 1, monumentTravelProgress: 5, monumentTravelLength: 5 };
  const view = { buildings, project: (x, y) => ({ x: x * 10, y: y * 10 }), pyramidStyle: 0, tileHalfWidth: 29, tileHalfHeight: 15, viewOrientation: 0 };
  const at = pyramidWalkerPixelOffset(view, walker);
  const expected = monumentPartCoordinates(buildings, 1, 1, 0, 29, 15, 0);
  assert.deepEqual(at, { x: expected.x + 100, y: expected.y + 110 });
});

test("drawPyramidPart ignores tiles that are not pyramid parts", () => {
  const renderer = { buildingIds: new Int16Array(MAP_SIDE * MAP_SIDE) };
  assert.equal(drawPyramidPart(renderer, { buildings: [{}] }, 0, 0, 0, {}), false);
});
