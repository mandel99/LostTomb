// Tests for the royal tomb part images (js/sim/royalTombImages.js) and the stored image defaults (royalTombImageData.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { royalTombQueryImage, royalTombUpdateMap } from "../js/sim/royalTombImages.js";
import { writeRoyalTombPart } from "../js/sim/royalTombRecords.js";
import { writeChainedParts } from "./monumentRecordFixture.js";
import { ROYAL_TOMB_IMAGE_DATA } from "../js/sim/royalTombImageData.js";
import { crtRandomNext, createCrtRandom } from "../js/sim/random.js";
import { redrawMonumentParts } from "../js/sim/monumentImages.js";
import { pyramidViewTurn } from "../js/sim/pyramidImages.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, decodeRecord, BuildingField } from "../js/sim/cityState.js";

/** Context whose group images start at 10000 + group * 1000. */
const CONTEXT = { imageTags: [], runtimeImages: [] };
/** Number of parts of the medium royal tomb and the record of its main part in the tests. */
const MEDIUM_TOMB_PARTS = 158;
const TOMB_ROOT = 1;
/** Parts per row of the test tomb. */
const PARTS_PER_ROW = 100;

/**
 * One-tile parts of the medium tomb laid out in rows from tile (20, 20).
 * @returns {Array<{size: number, tiles: Array<{x: number, y: number}>}>} the part footprints
 */
function tombRows() {
  return Array.from({ length: MEDIUM_TOMB_PARTS },
    (_, k) => ({ size: 1, tiles: [{ x: 20 + (k % PARTS_PER_ROW), y: 20 + Math.floor(k / PARTS_PER_ROW) }] }));
}

/**
 * Writes the chained part records of a medium tomb from the root record on.
 * @param {Object} state city state
 * @param {Array<{size: number, tiles: Array<{x: number, y: number}>}>} parts part footprints
 * @returns {number[]} the record ids, root first
 */
function writeMediumTomb(state, parts) {
  return writeChainedParts(state, TOMB_ROOT, parts.length,
    (id, part) => writeRoyalTombPart(state, BuildingType.MediumRoyalTomb, id, part, parts[part], 0));
}

/**
 * Builds a state with grids and empty building records.
 * @returns {Object} state
 */
function makeState() {
  const cells = MAP_SIDE * MAP_SIDE;
  const grids = {
    terrain: new Uint32Array(cells), images: new Uint32Array(cells), footprints: new Uint8Array(cells),
    edges: new Uint8Array(cells), buildingIds: new Uint16Array(cells), random: new Uint8Array(cells),
  };
  return {
    grids, gridStart: 0, cityOrientation: 0,
    buildings: Array.from({ length: 700 }, (_, id) => ({ id, state: BuildingState.Unused, subtype: 0 })),
  };
}

test("the stored defaults repeat the native constructor random sequence", () => {
  /* Native order of construction: small, medium, grand, large from seed one; every ground part takes one value modulo five. */
  const random = createCrtRandom(1);
  const first = crtRandomNext(random) % 5;
  assert.equal(ROYAL_TOMB_IMAGE_DATA.small.closed.length, 167);
  assert.equal(ROYAL_TOMB_IMAGE_DATA.medium.closed.length, 158);
  assert.equal(ROYAL_TOMB_IMAGE_DATA.large.closed.length, 437);
  assert.equal(ROYAL_TOMB_IMAGE_DATA.grand.closed.length, 513);
  /* The first random part of the small tomb (index 9 of its views) takes the first value. */
  assert.equal(Number(ROYAL_TOMB_IMAGE_DATA.small.closed[9]), first);
});

test("the royal tomb fields of a saved part record are decoded", () => {
  const bytes = new Uint8Array(264);
  const view = new DataView(bytes.buffer);
  view.setInt32(96, 3, true);
  view.setInt32(104, 17, true);
  view.setUint32(144, 2, true);
  view.setUint8(148, 1);
  view.setUint8(156, 4);
  view.setInt32(108, 5, true);
  view.setInt32(136, 9, true);
  const record = decodeRecord(view, 0, BuildingField);
  assert.equal(record.royalTombProgress, 3);
  assert.equal(record.royalTombChamberKind, 17);
  assert.equal(record.royalTombView, 2);
  assert.equal(record.royalTombCompletedImage, 1);
  assert.equal(record.royalTombClosedImage, 4);
  assert.equal(record.royalTombNeighbourOffsets[0], 5);
  assert.equal(record.royalTombRemainingWork[1], 9);
});

test("placed tomb parts carry the stored view and images", () => {
  const state = makeState();
  const parts = Array.from({ length: MEDIUM_TOMB_PARTS }, (_, k) => ({ size: 1, tiles: [{ x: 20 + k, y: 20 }] }));
  writeMediumTomb(state, parts);
  const data = ROYAL_TOMB_IMAGE_DATA.medium;
  for (const k of [0, 5, 40, 157]) {
    assert.equal(state.buildings[1 + k].royalTombView, Number(data.views[k]));
    assert.equal(state.buildings[1 + k].royalTombClosedImage, Number(data.closed[k]));
    assert.equal(state.buildings[1 + k].royalTombCompletedImage, Number(data.completed[k]));
  }
});

test("an unstarted ground part draws its tombground variant and marks its tiles as building", () => {
  const state = makeState();
  writeMediumTomb(state, tombRows());
  const part = state.buildings[1 + 60];
  assert.equal(part.royalTombProgress, 0);
  part.x = 30;
  part.y = 30;
  const query = royalTombQueryImage(state, CONTEXT, 1 + 60);
  assert.equal(query.groundOnly, true);
  royalTombUpdateMap(state, 1 + 60, { context: CONTEXT });
  const index = gridIndex(30, 30);
  assert.equal(state.grids.terrain[index], 8);
  assert.equal(state.grids.buildingIds[index], 61);
});

test("the root at stage one redraws the rock of its parts", () => {
  const state = makeState();
  writeMediumTomb(state, tombRows());
  state.buildings[1].monumentStage = 1;
  const part = state.buildings[3];
  part.x = 40;
  part.y = 40;
  royalTombUpdateMap(state, 3, { context: CONTEXT });
  const index = gridIndex(40, 40);
  assert.equal(state.grids.edges[index] & 64, 64);
});

test("the tomb parts are chained and a stage advance redraws its part", () => {
  const state = makeState();
  state.spriteSlotContext = CONTEXT;
  writeMediumTomb(state, tombRows());
  const links = (id) => [state.buildings[id].prevPartBuildingId, state.buildings[id].nextPartBuildingId];
  assert.deepEqual([links(1), links(2), links(158)], [[0, 2], [1, 3], [157, 0]]);
  Object.assign(state.buildings[200], {
    state: BuildingState.InUse, buildingType: BuildingType.Lighthouse, subtype: 1, x: 50, y: 60, monumentStage: 1,
  });
  redrawMonumentParts(state, 200);
  assert.equal(state.grids.buildingIds[gridIndex(50, 60)], 200);
});

test("the pyramid pictures follow the city view", () => {
  assert.deepEqual([0, 2, 4, 6].map((cityOrientation) => pyramidViewTurn({ cityOrientation })), [0, 1, 2, 3]);
});
