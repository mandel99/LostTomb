// Tests for the part-table monument preview (js/render/monumentPartsGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawMonumentPartsGhost, partTilePlacement } from "../js/render/monumentPartsGhost.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { monumentDefinition } from "../js/sim/monumentPlacement.js";
import { gridSizeReachesOutside, mapGridGeometry } from "../js/sim/mapGeometry.js";

test("the tile order turns with the view", () => {
  assert.deepEqual(partTilePlacement(0, 0, 2, 0), { index: 0, x: 0, y: 0 });
  assert.deepEqual(partTilePlacement(0, 1, 2, 0), { index: 2, x: 0, y: 0 });
  assert.deepEqual(partTilePlacement(0, 0, 2, 1), { index: 1, x: 30, y: -15 });
  assert.deepEqual(partTilePlacement(1, 1, 2, 2), { index: 0, x: 0, y: -30 });
  assert.deepEqual(partTilePlacement(0, 0, 2, 3), { index: 2, x: -30, y: -15 });
});

test("every part tile inside the map draws one mask", () => {
  const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { this.fills++; }, fills: 0 };
  const renderer = { viewTurn: 0, tileCentre: () => ({ sx: 0, sy: 0 }) };
  drawMonumentPartsGhost(ctx, renderer, { terrain: new Uint32Array(228 * 228) }, { x: 100, y: 100 }, BuildingType.Caesareum);
  const total = monumentDefinition(BuildingType.Caesareum).parts.reduce((sum, part) => sum + part.size * part.size, 0);
  assert.equal(ctx.fills, total);
});

test("with the map geometry the tiles that reach the edge of the diamond are skipped", () => {
  const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { this.fills++; }, fills: 0 };
  const renderer = { viewTurn: 0, tileCentre: () => ({ sx: 0, sy: 0 }) };
  const geometry = mapGridGeometry(100, 100);
  const anchor = { x: 90, y: 90 };
  drawMonumentPartsGhost(ctx, renderer, { terrain: new Uint32Array(228 * 228) }, anchor, BuildingType.Caesareum, geometry);
  let kept = 0;
  let skipped = 0;
  for (const part of monumentDefinition(BuildingType.Caesareum).parts) {
    for (let row = 0; row < part.size; row++) {
      for (let col = 0; col < part.size; col++) {
        if (gridSizeReachesOutside(geometry, anchor.x + part.dx + col, anchor.y + part.dy + row, 3)) skipped++;
        else kept++;
      }
    }
  }
  assert.ok(skipped > 0);
  assert.equal(ctx.fills, kept);
});
