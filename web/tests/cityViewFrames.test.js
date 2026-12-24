/** Tests of what a city frame leaves on the view and of the whole-map minimap (F12). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { CityRenderer } from "../js/render/cityRenderer.js";
import { Minimap } from "../js/render/minimap.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** @returns {object} canvas stand-in that counts the fills of its context */
function countingCanvas() {
  const ctx = { fills: 0, fillRect() { this.fills += 1; }, drawImage() {}, save() {}, restore() {} };
  return { width: 300, height: 200, ctx, getContext: () => ctx, addEventListener() {}, removeEventListener() {} };
}

test("a frame clears nothing: only a view of a new size starts empty, so undrawn tiles keep the old pixels", () => {
  const canvas = countingCanvas();
  const map = new CityRenderer(canvas, { imageTags: [], runtimeImages: [], sprites: { decode: async () => null } });
  const cells = MAP_SIDE * MAP_SIDE;
  map.images = new Uint32Array(cells);
  map.edges = new Uint8Array(cells);
  map.terrain = new Uint32Array(cells);
  map.buildingIds = new Uint16Array(cells);
  map.footprints = new Uint8Array(cells);
  map.draw();
  map.draw();
  assert.equal(canvas.ctx.fills, 1);
  canvas.width = 360;
  map.draw();
  assert.equal(canvas.ctx.fills, 2);
});

test("the minimap leaves the cells beyond the reach of the view black until showAll is set", () => {
  const cells = MAP_SIDE * MAP_SIDE;
  const land = { width: 2, height: 1, data: new Uint8ClampedArray([200, 0, 0, 255, 200, 0, 0, 255]) };
  const black = { width: 2, height: 1, data: new Uint8ClampedArray([0, 0, 0, 255, 0, 0, 0, 255]) };
  let image = null;
  const ctx = {
    createImageData: (width, height) => ({ width, height, data: new Uint8ClampedArray(width * height * 4) }),
    putImageData: (drawn) => { image = drawn; },
  };
  const canvas = { width: 461, height: 456, getContext: () => ctx, addEventListener() {}, removeEventListener() {} };
  const renderer = {
    images: new Array(cells).fill(1), buildingIds: new Uint16Array(cells), terrain: new Uint32Array(cells), edges: new Uint8Array(cells),
    camera: { x: 114, y: 114 }, orientation: 0, viewTurn: 0, extra: new Uint8Array(cells), random: new Uint8Array(cells),
  };
  const minimap = new Minimap(canvas, renderer);
  minimap.pictures = new Proxy({}, { get: (_, name) => new Array(64).fill(name === "black" ? black : land) });
  minimap.drawTypes = new Proxy({}, { get: () => new Array(64).fill(0) });
  const lit = () => {
    minimap.draw();
    let count = 0;
    for (let i = 0; i < image.data.length; i += 4) if (image.data[i] === 200) count += 1;
    return count;
  };
  const reachable = lit();
  minimap.showAll = true;
  assert.ok(reachable > 0 && lit() > reachable, `more cells than the ${reachable} reachable ones`);
});
