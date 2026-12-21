import test from "node:test";
import assert from "node:assert/strict";
import { flagPoint, updateMapFlag } from "../js/sim/walkerTypes/mapFlags.js";
import { flagNumber } from "../js/render/walkerLayer.js";

test("flagNumber numbers the flag groups", () => {
  assert.equal(flagNumber(4), 1);
  assert.equal(flagNumber(13), 0);
  assert.equal(flagNumber(14), 1);
  assert.equal(flagNumber(65), 16);
  assert.equal(flagNumber(1), 0);
});

test("flagPoint reads the entry point bytes and picks the picture", () => {
  const meta = new Uint8Array(2000);
  meta[908] = 5;
  meta[910] = 9;
  const point = flagPoint(meta, 2, (group) => group * 10);
  assert.deepEqual(point, { x: 5, y: 9, image: 4092 });
});

test("updateMapFlag places the flag and steps its animation", () => {
  const meta = new Uint8Array(2000);
  meta[904] = 3;
  meta[906] = 4;
  const state = { scenarioMetadata: { data: meta }, imageGroupBases: { 408: 1000, 409: 2000 }, mapOrigin: 0 };
  const walker = { resourceId: 1, animationFrame: 7, x: -1, y: -1 };
  updateMapFlag(state, walker);
  assert.equal(walker.animationFrame, 0);
  assert.equal(walker.imageId, 1000);
  assert.equal(walker.cartImageId, 2000);
  assert.equal(walker.gridOffset, 3 + 4 * 228);
  assert.equal(walker.crossCountryX, 52);
});
