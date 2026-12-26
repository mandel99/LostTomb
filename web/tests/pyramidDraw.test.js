import test from "node:test";
import assert from "node:assert/strict";
import { monumentPartCoordinates, pyramidWalkerPixelOffset } from "../js/sim/monumentPartCoordinates.js";
import { drawPyramidPart } from "../js/render/pyramidDraw.js";
import { REGULAR_OFFSETS, RAMP_PART_OFFSETS } from "../js/sim/pyramidCoordinateData.js";
import { PYRAMID_PART_SHAPES } from "../js/sim/pyramidShapeData.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** A part of the largest-side row whose shape has a ramp shift. */
const CORNER_PART = 9;

/** A pyramid part record with the given work state. */
function part(extra = {}) {
  return {
    buildingType: BuildingType.Pyramid, subtype: 0, pyramidSizeVariant: 0, pyramidWorkRow: 0, pyramidTargetLayers: 0, pyramidWorkerImage: 0,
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

test("only a part with a ramp picture shifts its work positions, whatever the shared anchor field still holds", () => {
  const at = (extra) => monumentPartCoordinates([{}, part({ pyramidSizeVariant: 0, subtype: CORNER_PART, ...extra })], 1, 1, 0, 29, 15, 0);
  const plain = at({});
  // The record cell of the ramp picture is also the anchor of the mausoleum; a loaded part keeps that stale copy when the view turns.
  assert.deepEqual(at({ originX: 24043 }), plain);
  const ramp = at({ pyramidWorkerImage: 24043 });
  const shape = PYRAMID_PART_SHAPES[CORNER_PART];
  assert.deepEqual([ramp.x - plain.x, ramp.y - plain.y], [RAMP_PART_OFFSETS[shape * 2], RAMP_PART_OFFSETS[shape * 2 + 1]]);
  assert.notDeepEqual(ramp, plain);
});

test("a finished layer places its masons by the shape of each part", () => {
  // Parts 4 to 7 of the smallest pyramid have the shapes 0, 7, 7 and 3: one side with a corner at each end.
  const spots = [4, 5, 6, 7].map((subtype) => monumentPartCoordinates([{}, part({ subtype })], 1, 5, 4, 29, 15, 0));
  assert.deepEqual(spots, [{ x: 31, y: -58 }, { x: 13, y: -65 }, { x: 13, y: -65 }, { x: -1, y: -73 }]);
  // A quarter turn moves the corner shape 3 on to shape 0 and the side shape 7 on to shape 4.
  const turned = [5, 7].map((subtype) => monumentPartCoordinates([{}, part({ subtype })], 1, 5, 4, 29, 15, 2));
  assert.deepEqual(turned, [{ x: 49, y: -66 }, { x: 31, y: -58 }]);
});
