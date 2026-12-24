/** Tests of the city view camera limits (native CityViewCheckCameraBoundaries) and the two-finger pan clamp. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, Orientation } from "../js/render/cityGeometry.js";
import { clampCamera, cornerCell, settleCamera, terrainOnMap, viewBounds, widenedBounds } from "../js/render/cameraBounds.js";

const WIDTH = 640;
const HEIGHT = 480;

const VIEW = { widthTiles: 14, heightTiles: 50 };

test("view bounds of a full map are ordered and cover the probed extent", () => {
  for (const orientation of [Orientation.top, Orientation.right, Orientation.bottom, Orientation.left]) {
    const b = viewBounds(orientation, () => true);
    assert.ok(b.minRow < b.maxRow, "rows ordered");
    assert.ok(b.minColumn < b.maxColumn, "columns ordered");
    assert.equal(b.minRow % 2, 0, "row minimum is even (native mask)");
    assert.equal(b.maxRow % 2, 0, "row maximum is even (native mask)");
  }
});

test("bounds shrink when tiles are outside the city", () => {
  const all = viewBounds(Orientation.top, () => true);
  const some = viewBounds(Orientation.top, (index) => index % MAP_SIDE > 20);
  assert.ok(some.minColumn >= all.minColumn);
  assert.ok(some.maxColumn <= all.maxColumn);
});

test("terrainOnMap treats a null terrain grid as all on the map", () => {
  assert.equal(terrainOnMap(null)(5), true);
});

test("a camera inside the limits is returned unchanged", () => {
  const b = viewBounds(Orientation.top, () => true);
  const camera = { x: MAP_SIDE / 2, y: MAP_SIDE / 2 };
  assert.equal(clampCamera(camera, Orientation.top, b, WIDTH, HEIGHT, VIEW), camera);
});

test("a camera past the map edge is pulled back onto the native limits, in every orientation", () => {
  for (const orientation of [Orientation.top, Orientation.right, Orientation.bottom, Orientation.left]) {
    const b = viewBounds(orientation, () => true);
    for (const far of [{ x: -400, y: -400 }, { x: 900, y: 900 }, { x: -400, y: 900 }, { x: 900, y: -400 }]) {
      const clamped = clampCamera(far, orientation, b, WIDTH, HEIGHT, VIEW);
      const corner = cornerCell(clamped, orientation, WIDTH, HEIGHT);
      assert.ok(corner.row >= b.minRow - 1e-9, "top within limit");
      assert.ok(corner.row + VIEW.heightTiles <= b.maxRow + 1e-9, "bottom within limit");
      assert.ok(corner.column >= b.minColumn - 1e-9, "left within limit");
      assert.ok(corner.column + VIEW.widthTiles <= b.maxColumn + 1e-9, "right within limit");
      const again = clampCamera(clamped, orientation, b, WIDTH, HEIGHT, VIEW);
      assert.ok(Math.abs(again.x - clamped.x) < 1e-9 && Math.abs(again.y - clamped.y) < 1e-9, "idempotent");
    }
  }
});

test("a clamped camera sits exactly on the limit it crossed", () => {
  const b = viewBounds(Orientation.top, () => true);
  const clamped = clampCamera({ x: -400, y: MAP_SIDE / 2 }, Orientation.top, b, WIDTH, HEIGHT, VIEW);
  assert.ok(Math.abs(cornerCell(clamped, Orientation.top, WIDTH, HEIGHT).column - b.minColumn) < 1e-9);
});

test("settling puts the corner on a whole column and an even row, inside the limits", () => {
  const b = viewBounds(Orientation.top, () => true);
  const settled = settleCamera({ x: 100.37, y: 90.61 }, Orientation.top, b, WIDTH, HEIGHT, VIEW);
  const corner = cornerCell(settled, Orientation.top, WIDTH, HEIGHT);
  assert.ok(Math.abs(corner.column - Math.round(corner.column)) < 1e-9, "whole column");
  assert.ok(Math.abs(corner.row - Math.round(corner.row)) < 1e-9, "whole row");
  assert.equal(Math.round(corner.row) % 2, 0, "even row");
  assert.ok(corner.row >= b.minRow && corner.row + VIEW.heightTiles <= b.maxRow);
});

test("a view of an odd height stops on an even row at the bottom edge", () => {
  const b = viewBounds(Orientation.top, () => true);
  const view = { widthTiles: 14, heightTiles: 49 };
  const clamped = clampCamera({ x: 900, y: 900 }, Orientation.top, b, WIDTH, HEIGHT, view);
  assert.ok(Math.abs(cornerCell(clamped, Orientation.top, WIDTH, HEIGHT).row - (b.maxRow - 50)) < 1e-9);
});

test("the wider editor limits add two columns left, three right and five rows, the first row even", () => {
  assert.deepEqual(widenedBounds({ minRow: 40, maxRow: 200, minColumn: 10, maxColumn: 90 }),
    { minRow: 34, maxRow: 205, minColumn: 8, maxColumn: 93 });
  assert.equal(widenedBounds({ minRow: 2, maxRow: 200, minColumn: 1, maxColumn: 90 }).minRow, 0);
  const b = widenedBounds({ minRow: 40, maxRow: 200, minColumn: 10, maxColumn: 90 });
  const corner = cornerCell(clampCamera({ x: 900, y: 900 }, Orientation.top, b, WIDTH, HEIGHT, VIEW), Orientation.top, WIDTH, HEIGHT);
  // Row 205 less the 50 rows of the view is 155, which the mask turns into 154.
  assert.ok(Math.abs(corner.row - 154) < 1e-9);
});
