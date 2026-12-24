import test from "node:test";
import assert from "node:assert/strict";
import { limitMapZoom, mapZoomLimits, MAX_MAP_ZOOM, MIN_MAP_ZOOM, wheelZoom, zoomScroll } from "../js/ui/mapZoom.js";
import { createMapGesture } from "../js/ui/mapGesture.js";
import { cornerCell, terrainOnMap, viewBounds } from "../js/render/cameraBounds.js";
import { CityRenderer } from "../js/render/cityRenderer.js";

/**
 * Renderer without pictures on a map whose every tile is playable, sized as the page sizes it for a zoom.
 * @param {number} zoom zoom of the view
 * @returns {CityRenderer} the renderer
 */
function zoomedRenderer(zoom) {
  const map = new CityRenderer({ width: 838, height: 768, getContext: () => ({}) }, { sprites: {} });
  map.terrain = new Uint32Array(228 * 228);
  map.images = new Uint32Array(228 * 228);
  setZoom(map, zoom);
  return map;
}

/**
 * Gives a renderer a zoom and the canvas size of it.
 * @param {CityRenderer} map the renderer
 * @param {number} zoom zoom of the view
 * @returns {void}
 */
function setZoom(map, zoom) {
  map.zoom = zoom;
  map.canvas.width = Math.round(838 / zoom);
  map.canvas.height = Math.round(768 / zoom);
}

test("the map point under the cursor stays under it", () => {
  const map = zoomedRenderer(1);
  map.setCamera(114, 114);
  for (const zoom of [1.5, 0.75, 2, 1]) {
    for (const [fx, fy] of [[0.1, 0.2], [0.5, 0.5], [0.9, 0.7]]) {
      const { width, height } = map.canvas;
      const before = map.tileCentre(110, 116);
      const offset = { x: fx * width - before.sx, y: fy * height - before.sy };
      setZoom(map, zoom);
      map.scrollBy(zoomScroll(fx, width, map.canvas.width), zoomScroll(fy, height, map.canvas.height));
      const after = map.tileCentre(110, 116);
      assert.ok(Math.abs(after.sx + offset.x - fx * map.canvas.width) < 1e-6);
      assert.ok(Math.abs(after.sy + offset.y - fy * map.canvas.height) < 1e-6);
      setZoom(map, 1);
      map.setCamera(114, 114);
    }
  }
});

test("a zoomed view keeps the native limits below the top bar on every turn", () => {
  for (let turn = 0; turn < 4; turn += 1) {
    for (const zoom of [0.5, 1, 3]) {
      const map = zoomedRenderer(zoom);
      map.viewTurn = turn;
      const bounds = viewBounds(turn, terrainOnMap(map.terrain));
      for (const [x, y] of [[-1, -1], [1, 1]]) {
        map.scrollBy(x * 20000, y * 20000);
        const corner = cornerCell(map.camera, turn, map.canvas.width, map.canvas.height, 30 / zoom);
        assert.ok(corner.row >= bounds.minRow - 1e-6 && corner.column >= bounds.minColumn - 1e-6);
        assert.ok(corner.row + map.viewport.heightTiles <= bounds.maxRow + 1e-6);
        assert.ok(corner.column + map.viewport.widthTiles <= bounds.maxColumn + 1e-6);
      }
    }
  }
});

test("a file keeps the corner of the plain view whatever the zoom", () => {
  const map = zoomedRenderer(1);
  map.setCamera(114, 114);
  const plain = map.savedViewCell;
  for (const zoom of [0.5, 2]) {
    setZoom(map, zoom);
    assert.deepEqual(map.savedViewCell, plain);
  }
});

test("a wheel notch is one step and the small events of a touchpad are parts of it", () => {
  assert.deepEqual(wheelZoom({ deltaY: -100, deltaMode: 0 }), { factor: 1.1, notch: true });
  assert.deepEqual(wheelZoom({ deltaY: -3, deltaMode: 1 }), { factor: 1.1, notch: true });
  const small = wheelZoom({ deltaY: -10, deltaMode: 0 });
  assert.equal(small.notch, false);
  assert.ok(Math.abs(small.factor ** 10 - 1.1) < 1e-9);
  assert.equal(wheelZoom({ deltaY: 0, deltaMode: 0 }).factor, 1);
});

test("the unsteady fingers of a two-finger tap do not zoom", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down({ id: 1, type: "touch", x: 100, y: 100, time: 0, tile: null });
  g.down({ id: 2, type: "touch", x: 200, y: 100, time: 10, tile: null });
  assert.deepEqual(g.move({ id: 2, type: "touch", x: 204, y: 100, time: 20, tile: null }).map((a) => a.kind), ["scroll"]);
  g.up({ id: 1, type: "touch", x: 100, y: 100, time: 60, tile: null });
  assert.ok(g.up({ id: 2, type: "touch", x: 204, y: 100, time: 70, tile: null }).some((a) => a.kind === "twoFingerTap"));
});

test("zooming out ends where the view would be larger than the map allows", () => {
  assert.deepEqual(mapZoomLimits({ width: 800, height: 600 }, { width: 1000, height: 2400 }), { min: 0.8, max: MAX_MAP_ZOOM });
  assert.deepEqual(mapZoomLimits({ width: 800, height: 600 }, { width: 3200, height: 800 }), { min: 0.75, max: MAX_MAP_ZOOM });
  assert.equal(mapZoomLimits({ width: 800, height: 600 }, { width: 80000, height: 80000 }).min, MIN_MAP_ZOOM);
  // The top bar keeps its screen size, so it does not count as map.
  assert.equal(mapZoomLimits({ width: 800, height: 630 }, { width: 3200, height: 800, top: 30 }).min, 0.75);
});

test("a map smaller than the plain view and an unknown map keep the plain view as the farthest zoom", () => {
  assert.equal(mapZoomLimits({ width: 800, height: 600 }, { width: 400, height: 2400 }).min, 1);
  assert.equal(mapZoomLimits({ width: 800, height: 600 }, null).min, 1);
});

test("a zoom stays inside its limits and snaps to the plain view only when asked", () => {
  const limits = { min: 0.5, max: 3 };
  assert.equal(limitMapZoom(0.2, limits), 0.5);
  assert.equal(limitMapZoom(7, limits), 3);
  assert.equal(limitMapZoom(1.02, limits), 1.02);
  assert.equal(limitMapZoom(1.02, limits, true), 1);
  assert.equal(limitMapZoom(Number.NaN, limits), 1);
});

test("two fingers moving apart zoom about their centre and still pan by it", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down({ id: 1, type: "touch", x: 100, y: 100, tile: null });
  g.down({ id: 2, type: "touch", x: 200, y: 100, tile: null });
  const actions = g.move({ id: 2, type: "touch", x: 300, y: 100, tile: null });
  assert.deepEqual(actions, [{ kind: "scroll", dx: -50, dy: 0 }, { kind: "zoom", factor: 2, x: 200, y: 100 }]);
});

test("fingers too close together or moving side by side do not zoom", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down({ id: 1, type: "touch", x: 100, y: 100, tile: null });
  g.down({ id: 2, type: "touch", x: 110, y: 100, tile: null });
  assert.deepEqual(g.move({ id: 2, type: "touch", x: 120, y: 100, tile: null }).map((a) => a.kind), ["scroll"]);
  g.up({ id: 1, type: "touch", tile: null });
  g.up({ id: 2, type: "touch", tile: null });
  g.down({ id: 1, type: "touch", x: 100, y: 100, tile: null });
  g.down({ id: 2, type: "touch", x: 200, y: 100, tile: null });
  g.move({ id: 1, type: "touch", x: 100, y: 150, tile: null });
  const kinds = g.move({ id: 2, type: "touch", x: 200, y: 150, tile: null }).map((a) => a.kind);
  assert.deepEqual(kinds.filter((kind) => kind === "scroll").length, 1);
});
