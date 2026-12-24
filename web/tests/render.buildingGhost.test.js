// Tests for the preview of the ordinary buildings, the road and the ditch (js/render/buildingGhost.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { buildingGhostSite, canalWithRoadOffset, ditchGhostImage, drawBuildingGhost, roadGhostImage, toolStartRotation } from "../js/render/buildingGhost.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const SIDE = 228;
const CELLS = SIDE * SIDE;
const at = (x, y) => y * SIDE + x;
const first = (group) => group * 1000;

/** A city of clear land with an off-screen renderer that records its draws. */
function scene() {
  const grids = {
    terrain: new Uint32Array(CELLS), images: new Int32Array(CELLS), footprints: new Uint8Array(CELLS), buildingIds: new Uint16Array(CELLS),
    meadow: new Uint8Array(CELLS), fertility: new Uint8Array(CELLS), tileDirection: new Uint8Array(CELLS), orientation: 0,
    imageBases: { canal: 506000, floodplainEdge: 528000, floodplainRoad: 548000, plazaRoad: 437000, pavedRoad: 530000, dirtRoad: 540000 },
  };
  const state = { grids, buildings: [null], walkers: [null], city: { treasury: 500 }, gridStart: 0, mapWidth: SIDE, mapHeight: SIDE, goalDefinitionIds: [0, 23, 0] };
  const draws = [];
  const renderer = {
    viewTurn: 0, tint: 0, tileCentre: (x, y) => ({ sx: (x - y) * 30, sy: (x + y) * 15 }), groupRuntimeId: first,
    drawFootprintImage(image, x, y) { draws.push([image, x, y, this.tint]); },
    drawPlainImage(image, x, y) { draws.push([image, x, y, this.tint]); },
  };
  const fills = [];
  const ctx = { fillStyle: "", beginPath() {}, moveTo() {}, lineTo() {}, closePath() {}, fill() { fills.push(this.fillStyle.includes("200")); } };
  return { grids, state, renderer, ctx, draws, fills };
}

test("a free site draws the tool's picture in the valid colour", () => {
  const s = scene();
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.Firehouse);
  assert.deepEqual(s.draws, [[347000, -30, 2985, 8163]]);
  assert.equal(s.renderer.tint, 0);
});

test("a taken tile alone is red, a refused site is red everywhere", () => {
  const s = scene();
  s.grids.terrain[at(101, 100)] = 8;
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.Brewery);
  // Draw order of the first view: the tile, one row on, one column on, both.
  assert.deepEqual(s.fills, [true, true, false, true]);
  s.fills.length = 0;
  s.state.city.treasury = -5000;
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.Brewery);
  assert.deepEqual(s.fills, [false, false, false, false]);
});

test("a turned view starts at the corner it faces", () => {
  const s = scene();
  s.renderer.viewTurn = 2;
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 90 }, BuildingType.Brewery);
  assert.deepEqual(s.draws, [[385000, (101 - 91) * 30 - 30, 192 * 15 - 15, 8163]]);
});

test("a farm needs meadow or floodplain, and floodplain picks the fertility picture", () => {
  const s = scene();
  assert.equal(buildingGhostSite(s.state, s.grids, { x: 100, y: 100 }, BuildingType.GrainFarm, 0).cells.includes(true), false);
  s.grids.terrain[at(100, 100)] = 2048;
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.GrainFarm);
  assert.equal(s.draws[0][0], 494000);
  s.draws.length = 0;
  for (let i = 0; i < 9; i++) {
    s.grids.terrain[at(100 + (i % 3), 100 + Math.trunc(i / 3))] = 65536;
    s.grids.meadow[at(100 + (i % 3), 100 + Math.trunc(i / 3))] = 40;
  }
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.GrainFarm);
  // Fertility 40 gives the quality 42, three steps of 14.
  assert.equal(s.draws[0][0], 306003);
});

test("floodplain refuses a dry building but keeps the dry tiles green", () => {
  const s = scene();
  s.grids.terrain[at(100, 100)] = 65536;
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.Brewery);
  assert.deepEqual(s.fills, [false, true, true, true]);
});

test("the storage yard draws its corner, the roof and eight empty spaces", () => {
  const s = scene();
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.StorageYard);
  assert.equal(s.draws.length, 10);
  assert.deepEqual(s.draws[1], [351017, -34, 2943, 8163]);
  assert.deepEqual(s.draws[2], [352000, -60, 3000, 8163]);
});

test("a unique building is refused once it stands, an obelisk takes its goal slot's group", () => {
  const s = scene();
  s.state.city.militaryAcademyPlaced = 1;
  assert.equal(buildingGhostSite(s.state, s.grids, { x: 100, y: 100 }, BuildingType.MilitaryAcademy, 0).cells.includes(true), false);
  drawBuildingGhost(s.ctx, s.renderer, s.state, s.grids, { x: 100, y: 100 }, BuildingType.LargeObelisk);
  assert.equal(s.draws[0][0], 565000);
});

test("the plaza lies on roads of buildable ground, the roadblock on a dry road", () => {
  const s = scene();
  const site = (type) => buildingGhostSite(s.state, s.grids, { x: 100, y: 100 }, type, 0).fits;
  assert.equal(site(BuildingType.Plaza), false);
  assert.equal(site(BuildingType.Roadblock), false);
  s.grids.terrain[at(100, 100)] = 64;
  assert.equal(site(BuildingType.Plaza), false);
  assert.equal(site(BuildingType.Roadblock), true);
  s.grids.terrain[at(100, 100)] = 64 + 8192;
  assert.equal(site(BuildingType.Plaza), true);
});

test("the road preview follows its neighbours and refuses a taken tile", () => {
  const s = scene();
  const tile = { x: 100, y: 100 };
  assert.equal(roadGhostImage(s.state, s.grids, tile, first), 540000);
  s.grids.terrain[at(101, 100)] = 64;
  assert.equal(roadGhostImage(s.state, s.grids, tile, first), 540001);
  s.grids.terrain[at(100, 101)] = 64;
  assert.equal(roadGhostImage(s.state, s.grids, tile, first), 540000);
  s.grids.terrain[at(100, 100)] = 1;
  assert.equal(roadGhostImage(s.state, s.grids, tile, first), null);
});

test("a road on a canal takes the bridge picture of the canal's axis", () => {
  const s = scene();
  s.grids.images[at(100, 100)] = 506048;
  assert.equal(canalWithRoadOffset(s.grids, at(100, 100), 506000), 15);
  s.grids.terrain[at(100, 100)] = 8192;
  assert.equal(canalWithRoadOffset(s.grids, at(100, 100), 506000), 42);
  s.grids.images[at(100, 100)] = 506003;
  assert.equal(canalWithRoadOffset(s.grids, at(100, 100), 506000), 1);
});

test("the ditch preview is a dry canal picture, or a refusal on taken ground", () => {
  const s = scene();
  const image = ditchGhostImage(s.state, s.grids, { x: 100, y: 100 }, first);
  assert.ok(image >= 506048 && image < 506096);
  s.grids.terrain[at(100, 100)] = 1;
  assert.equal(ditchGhostImage(s.state, s.grids, { x: 100, y: 100 }, first), null);
});

test("a picked tool starts with its native rotation", () => {
  assert.equal(toolStartRotation(BuildingType.Gatehouse, 4), 1);
  assert.equal(toolStartRotation(BuildingType.ShrineRa, 4), 1);
  assert.equal(toolStartRotation(BuildingType.TempleComplexRa, 4), 4);
  assert.equal(toolStartRotation(BuildingType.SmallStatue, 4), 0);
});
