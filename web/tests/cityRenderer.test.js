/** Tests of the pure tile and screen math behind the city renderer (no canvas needed). */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MAP_SIDE,
  FOOTPRINT_OFFSETS,
  Orientation,
  gridIndex,
  gridXY,
  insideMap,
  isoOffset,
  isoPoint,
  rotateTile,
  unrotateTile,
  scrollToTiles,
  screenToTile,
  pixelCell,
  tileCentre,
  visibleDiagonalRange,
} from "../js/render/cityGeometry.js";
import { tileColour, MinimapColour } from "../js/render/minimap.js";
import { projectedCell as projectedCellFromModule, tileFromProjectedCell as tileFromProjectedCellFromModule, cameraPlacingTile as cameraPlacingFromModule } from "../js/render/cityGeometry.js";

const ORIENTATIONS = [Orientation.top, Orientation.right, Orientation.bottom, Orientation.left];
const CANVAS = { width: 800, height: 600 };
const SAMPLE_TILES = [
  [0, 0], [227, 0], [0, 227], [227, 227], [100, 37], [114, 114], [5, 200],
];

test("grid index and tile coordinates are inverse", () => {
  assert.equal(gridIndex(0, 0), 0);
  assert.equal(gridIndex(3, 2), 2 * MAP_SIDE + 3);
  assert.deepEqual(gridXY(gridIndex(227, 227)), { x: 227, y: 227 });
});

test("insideMap accepts only whole tiles on the 228 grid", () => {
  assert.equal(insideMap(0, 0), true);
  assert.equal(insideMap(227, 227), true);
  assert.equal(insideMap(228, 0), false);
  assert.equal(insideMap(-1, 5), false);
  assert.equal(insideMap(1.5, 2), false);
});

test("every orientation rotates a tile and unrotates it back", () => {
  for (const o of ORIENTATIONS) {
    for (const [x, y] of SAMPLE_TILES) {
      const r = rotateTile(x, y, o);
      assert.deepEqual(unrotateTile(r.a, r.b, o), { x, y }, `orientation ${o} tile ${x},${y}`);
    }
  }
});

test("rotations keep the grid square onto itself", () => {
  for (const o of ORIENTATIONS) {
    const corners = [[0, 0], [227, 0], [0, 227], [227, 227]].map(([x, y]) => rotateTile(x, y, o));
    const as = corners.map((c) => c.a).sort((p, q) => p - q);
    const bs = corners.map((c) => c.b).sort((p, q) => p - q);
    assert.deepEqual([as[0], as[3]], [0, 227]);
    assert.deepEqual([bs[0], bs[3]], [0, 227]);
  }
});

test("iso projection and its inverse agree", () => {
  const cam = { a: 110.25, b: 97.5 };
  for (const [a, b] of [[110, 97], [120, 90], [100, 105]]) {
    const { dx, dy } = isoOffset(a, b, cam.a, cam.b);
    const p = isoPoint(dx, dy, cam.a, cam.b);
    assert.ok(Math.abs(p.a - a) < 1e-9 && Math.abs(p.b - b) < 1e-9);
  }
});

test("a diamond's centre maps back to its own tile", () => {
  for (const o of ORIENTATIONS) {
    const camera = { x: 114.5, y: 100.25 };
    for (const [x, y] of SAMPLE_TILES) {
      const { sx, sy } = tileCentre(x, y, CANVAS.width, CANVAS.height, camera, o);
      assert.deepEqual(screenToTile(sx, sy, CANVAS.width, CANVAS.height, camera, o), { x, y });
    }
  }
});

test("the camera tile is at the canvas centre", () => {
  const camera = { x: 60, y: 70 };
  for (const o of ORIENTATIONS) {
    const { sx, sy } = tileCentre(60, 70, CANVAS.width, CANVAS.height, camera, o);
    assert.equal(sx, CANVAS.width / 2);
    assert.equal(sy, CANVAS.height / 2);
  }
});

test("neighbouring tiles are one diamond step apart", () => {
  const camera = { x: 50, y: 50 };
  const a = tileCentre(50, 50, CANVAS.width, CANVAS.height, camera, Orientation.top);
  const b = tileCentre(51, 50, CANVAS.width, CANVAS.height, camera, Orientation.top);
  assert.equal(Math.abs(b.sx - a.sx), 30);
  assert.equal(Math.abs(b.sy - a.sy), 15);
});

test("screen points off the grid give null", () => {
  const camera = { x: 1, y: 1 };
  assert.equal(screenToTile(0, 0, CANVAS.width, CANVAS.height, camera, Orientation.top), null);
});

test("scrolling moves the drawn content opposite to the camera, by the pixel amount", () => {
  for (const o of ORIENTATIONS) {
    const camera = { x: 90, y: 80 };
    const before = tileCentre(92, 85, CANVAS.width, CANVAS.height, camera, o);
    const move = scrollToTiles(45, -30, o);
    const moved = { x: camera.x + move.x, y: camera.y + move.y };
    const after = tileCentre(92, 85, CANVAS.width, CANVAS.height, moved, o);
    assert.ok(Math.abs(after.sx - before.sx + 45) < 1e-9, `orientation ${o} x`);
    assert.ok(Math.abs(after.sy - before.sy - 30) < 1e-9, `orientation ${o} y`);
  }
});

test("footprint pieces are offset like the native pass", () => {
  assert.deepEqual(FOOTPRINT_OFFSETS[1], { dx: 30, dy: 15 });
  assert.deepEqual(FOOTPRINT_OFFSETS[2], { dx: 60, dy: 30 });
  assert.deepEqual(FOOTPRINT_OFFSETS[5], { dx: 150, dy: 75 });
});

test("the visible diagonal range covers the canvas corners", () => {
  const range = visibleDiagonalRange(CANVAS.width, CANVAS.height);
  assert.ok(range.minSum < 0 && range.maxSum > 0 && range.minDiff < 0 && range.maxDiff > 0);
  const corner = { x: CANVAS.width, y: CANVAS.height };
  const p = isoPoint(corner.x - CANVAS.width / 2, corner.y - CANVAS.height / 2, 0, 0);
  assert.ok(p.a + p.b <= range.maxSum * 1 + 2 && p.a - p.b <= range.maxDiff + 2);
});

test("minimap colours follow buildings first, then terrain flags", () => {
  assert.equal(tileColour(7, 0), MinimapColour.building);
  assert.equal(tileColour(0, 4), MinimapColour.water);
  assert.equal(tileColour(0, 64), MinimapColour.road);
  assert.equal(tileColour(0, 0), MinimapColour.sand);
});

test("the saved projected cell maps back to the same map tile for every orientation", () => {
  const geometry = { projectedCell: projectedCellFromModule, tileFromProjectedCell: tileFromProjectedCellFromModule };
  for (const o of ORIENTATIONS) {
    for (const [x, y] of SAMPLE_TILES) {
      const cell = geometry.projectedCell(x, y, o);
      const back = geometry.tileFromProjectedCell(cell.row, cell.column, o);
      assert.ok(back, `orientation ${o} tile ${x},${y} has a projected cell`);
      assert.deepEqual(projectedOf(back, o), cell);
    }
  }
});

test("placing a tile at an offset puts its centre there", () => {
  for (const o of ORIENTATIONS) {
    const tile = { x: 70, y: 90 };
    const camera = geometryCameraFor(tile, 0, 0, o);
    const { sx, sy } = tileCentre(tile.x, tile.y, CANVAS.width, CANVAS.height, camera, o);
    assert.ok(Math.abs(sx - (CANVAS.width / 2 + 0)) < 1e-9);
    assert.ok(Math.abs(sy - (CANVAS.height / 2 + 0)) < 1e-9);
    const shifted = geometryCameraFor(tile, 29 - CANVAS.width / 2, 15 - CANVAS.height / 2, o);
    const p = tileCentre(tile.x, tile.y, CANVAS.width, CANVAS.height, shifted, o);
    assert.ok(Math.abs(p.sx - 29) < 1e-9 && Math.abs(p.sy - 15) < 1e-9);
  }
});

/** Projected cell of a tile, for the test above. */
function projectedOf(tile, o) {
  return projectedCellFromModule(tile.x, tile.y, o);
}
/** Camera that places a tile at an offset from the canvas centre. */
function geometryCameraFor(tile, dx, dy, o) {
  return cameraPlacingFromModule(tile, dx, dy, o);
}

test("the pixels of a diamond's edge pick the tile the original picks", () => {
  // The upper left block of an even row: the pixels below the falling diagonal belong to the next row.
  assert.deepEqual(pixelCell(0, 0), { row: 0, column: 0 });
  assert.deepEqual(pixelCell(0, 1), { row: 1, column: 0 });
  assert.deepEqual(pixelCell(2, 1), { row: 0, column: 0 });
  // The upper right block: the last pixel row before the rising diagonal already belongs to the next one.
  assert.deepEqual(pixelCell(30, 13), { row: 0, column: 0 });
  assert.deepEqual(pixelCell(30, 14), { row: 1, column: 1 });
  assert.deepEqual(pixelCell(58, 0), { row: 1, column: 1 });
  assert.deepEqual(pixelCell(57, 0), { row: 0, column: 0 });
  // An odd row below the first one.
  assert.deepEqual(pixelCell(0, 15), { row: 1, column: 0 });
  assert.deepEqual(pixelCell(30, 15), { row: 1, column: 1 });
});
