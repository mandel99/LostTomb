/** Tests of the house sickness and frog markers (HouseStatusOverlay) and the Abu Simbel built statue parts. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawHouseStatusMarker, HOUSE_MARKER_GROUP } from "../js/render/overlays.js";
import { drawAbuSimbelBuiltParts, MonumentImageGroup } from "../js/render/monumentDraw.js";

/** Fake renderer that records runtime image draws and resolves group numbers to first images. */
function fakeRenderer(firstImages) {
  const draws = [];
  return {
    draws,
    groupRuntimeId: (group) => (firstImages[group] ?? null),
    drawRuntimeImage: (image, x, y) => draws.push({ image, x, y }),
  };
}

test("a sick house gets the sickness marker at the footprint's right edge", () => {
  const renderer = fakeRenderer({ [HOUSE_MARKER_GROUP.sick]: 900, [HOUSE_MARKER_GROUP.frog]: 950 });
  drawHouseStatusMarker(renderer, { houseSize: 2, size: 2, houseDiseaseState: 1 }, 100, 50);
  assert.deepEqual(renderer.draws, [{ image: 900, x: 100 + 29 + 18, y: 50 }]);
});

test("a frog-infected single-tile house gets the frog marker at the inset", () => {
  const renderer = fakeRenderer({ [HOUSE_MARKER_GROUP.sick]: 900, [HOUSE_MARKER_GROUP.frog]: 950 });
  drawHouseStatusMarker(renderer, { houseSize: 1, size: 1, houseDiseaseState: 2 }, 10, 20);
  assert.deepEqual(renderer.draws, [{ image: 950, x: 10 + 18, y: 20 }]);
});

test("healthy houses and non-houses draw no marker", () => {
  const renderer = fakeRenderer({ [HOUSE_MARKER_GROUP.sick]: 900, [HOUSE_MARKER_GROUP.frog]: 950 });
  drawHouseStatusMarker(renderer, { houseSize: 1, size: 1, houseDiseaseState: 0 }, 0, 0);
  drawHouseStatusMarker(renderer, { houseSize: 0, size: 1, houseDiseaseState: 1 }, 0, 0);
  assert.equal(renderer.draws.length, 0);
});

test("the built statue parts draw only in views 0 and 3, from the first or second statue group", () => {
  const renderer = fakeRenderer({ [MonumentImageGroup.abuSimbelStatueTopFirst]: 1000, [MonumentImageGroup.abuSimbelStatueTopSecond]: 2000 });
  const flags = new Array(12).fill(0);
  flags[0] = 1;
  flags[7] = 1;
  const root = { abuSimbelBuiltParts: flags };
  drawAbuSimbelBuiltParts(renderer, root, 500, 300, 1);
  assert.equal(renderer.draws.length, 0);
  drawAbuSimbelBuiltParts(renderer, root, 500, 300, 0);
  assert.deepEqual(renderer.draws, [
    { image: 1000, x: 500 + 243, y: 300 - 99 },
    { image: 2000, x: 500 + 386, y: 300 - 348 },
  ]);
  renderer.draws.length = 0;
  drawAbuSimbelBuiltParts(renderer, root, 500, 300, 3);
  assert.deepEqual(renderer.draws, [
    { image: 1001, x: 500 - 411, y: 300 - 247 },
    { image: 2001, x: 500 - 238, y: 300 - 341 },
  ]);
});

test("a complex without built parts or without loaded groups draws nothing", () => {
  const renderer = fakeRenderer({});
  drawAbuSimbelBuiltParts(renderer, { abuSimbelBuiltParts: new Array(12).fill(1) }, 0, 0, 0);
  drawAbuSimbelBuiltParts(renderer, undefined, 0, 0, 0);
  assert.equal(renderer.draws.length, 0);
});
