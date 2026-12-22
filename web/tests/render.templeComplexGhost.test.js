// Tests for the temple complex construction preview (js/render/templeComplexGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawTempleComplexGhost } from "../js/render/templeComplexGhost.js";

/** Builds a renderer stub that records each picture draw with its tile. */
function recordingRenderer() {
  const draws = [];
  let last = null;
  return {
    draws,
    tint: 0,
    tileCentre(x, y) { last = { x, y }; return { sx: x * 100, sy: y * 100 }; },
    groupRuntimeId(group) { return group * 1000; },
    drawFootprintImage(image, x, y) { draws.push({ image, x, y, tile: last, tint: this.tint }); },
  };
}

test("each allowed view and rotation draws the 64 decoration tiles once and the three parts", () => {
  const allowed = [[0, 0], [0, 3], [2, 0], [2, 1], [4, 1], [4, 2], [6, 2], [6, 3]];
  for (const [view, rotation] of allowed) {
    const renderer = recordingRenderer();
    drawTempleComplexGhost(renderer, { x: 50, y: 50 }, view, rotation);
    assert.equal(renderer.draws.length, 67, `view ${view} rotation ${rotation}`);
    const parts = renderer.draws.filter((d) => [569, 570, 571].includes(Math.floor(d.image / 1000)) && Math.floor(d.image / 1000) <= 571);
    const tiles = new Set(renderer.draws.filter((d) => d.image >= 572000).map((d) => `${d.tile.x},${d.tile.y}`));
    assert.equal(tiles.size, 64);
    assert.equal(parts.length, 3);
    assert.ok(renderer.draws.every((d) => d.tint === 8163));
    assert.equal(renderer.tint, 0);
  }
});
