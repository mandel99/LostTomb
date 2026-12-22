// Tests for the sun temple construction preview (js/render/sunTempleGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawSunTempleGhost, sunTemplePartOffset } from "../js/render/sunTempleGhost.js";
import { SUN_TEMPLE_PARTS, monumentParts } from "../js/sim/monumentPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";

test("the part offsets follow the native view projection", () => {
  const part = { dx: 2, dy: -1 };
  assert.deepEqual(sunTemplePartOffset(part, 0), { x: 90, y: 15 });
  assert.deepEqual(sunTemplePartOffset(part, 1), { x: 30, y: -45 });
  assert.deepEqual(sunTemplePartOffset(part, 2), { x: -90, y: -15 });
  assert.deepEqual(sunTemplePartOffset(part, 3), { x: -30, y: 45 });
});

test("every part draws the masks of its square", () => {
  const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { this.fills++; }, fills: 0 };
  const renderer = { viewTurn: 0, tileCentre: () => ({ sx: 0, sy: 0 }) };
  drawSunTempleGhost(ctx, renderer, { terrain: new Uint32Array(228 * 228) }, { x: 100, y: 100 }, BuildingType.SunTemple);
  const total = SUN_TEMPLE_PARTS.reduce((sum, part) => sum + part.size * part.size, 0);
  assert.equal(ctx.fills, total);
  drawSunTempleGhost(ctx, renderer, { terrain: new Uint32Array(228 * 228) }, { x: 100, y: 100 }, BuildingType.Mausoleum);
  const mausoleum = monumentParts(BuildingType.Mausoleum, 0).reduce((sum, part) => sum + part.size * part.size, 0);
  assert.equal(ctx.fills, total + mausoleum);
});
