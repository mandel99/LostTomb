// Tests for the altar and oracle construction preview (js/render/templeUpgradeGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawTempleUpgradeGhost } from "../js/render/templeUpgradeGhost.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Builds a complex of three parts at (20, 20) facing top, with its pictures on the grid. */
function complexState() {
  const cells = MAP_SIDE * MAP_SIDE;
  const grids = { images: new Array(cells).fill(0), buildingIds: new Array(cells).fill(0) };
  const buildings = [{ id: 0, prevPartBuildingId: 0 }];
  const groups = [569, 570, 571];
  for (let part = 0; part < 3; part++) {
    const id = part + 1;
    buildings.push({ id, x: 20 + part * 3, y: 20, buildingType: BuildingType.TempleComplexRa, prevPartBuildingId: part, nextPartBuildingId: part < 2 ? id + 1 : 0, templeUpgrade: 0 });
    for (let row = 0; row < 3; row++) for (let col = 0; col < 3; col++) grids.buildingIds[(20 + row) * MAP_SIDE + 20 + part * 3 + col] = id;
    grids.images[20 * MAP_SIDE + 20 + part * 3] = groups[part] * 1000;
  }
  const state = { buildings, gridStart: 0, city: { templeComplexPlaced: 1, templeComplexUpgrades: 2, templeComplexBuildingId: 1, treasury: 1000 } };
  return { state, grids };
}

/** Builds a renderer stub that records the picture draws and the masks. */
function stubRenderer() {
  const draws = [];
  let last = null;
  return {
    draws, viewTurn: 0, tint: 0,
    tileCentre(x, y) { last = { x, y }; return { sx: 0, sy: 0 }; },
    groupRuntimeId: (group) => group * 1000,
    drawFootprintImage(image) { draws.push({ image, tile: last, tint: this.tint }); },
  };
}

/** Canvas stub for the masks. */
const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { ctx.fills++; }, fills: 0 };

test("the altar is drawn on the last part and the oracle on the middle part", () => {
  const { state, grids } = complexState();
  const altar = stubRenderer();
  drawTempleUpgradeGhost(ctx, altar, state, grids, { x: 21, y: 21 }, BuildingType.TempleComplexAltar);
  assert.deepEqual(altar.draws.map((d) => [d.image, d.tile.x, d.tile.y, d.tint]), [[575002, 26, 20, 8163]]);
  const oracle = stubRenderer();
  drawTempleUpgradeGhost(ctx, oracle, state, grids, { x: 21, y: 21 }, BuildingType.TempleComplexOracle);
  assert.deepEqual(oracle.draws.map((d) => [d.image, d.tile.x]), [[575000, 23]]);
});

test("a refused upgrade draws nine masks and no picture", () => {
  const { state, grids } = complexState();
  state.buildings[1].templeUpgrade = 1;
  const renderer = stubRenderer();
  ctx.fills = 0;
  drawTempleUpgradeGhost(ctx, renderer, state, grids, { x: 21, y: 21 }, BuildingType.TempleComplexAltar);
  assert.equal(renderer.draws.length, 0);
  assert.equal(ctx.fills, 9);
});
