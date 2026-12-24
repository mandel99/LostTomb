import { test } from "node:test";
import assert from "node:assert/strict";
import { Minimap, MinimapColour, WalkerKind, tileColour } from "../js/render/minimap.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/** Canvas of the minimap: the native 146 by 111 box and one overflow column on its left. */
const BOX = { width: 147, height: 111 };

/** @returns {object} a 2D context stand-in that records what Minimap draws */
function fakeContext(width, height) {
  const ctx = {
    strokes: [],
    image: null,
    strokeStyle: "",
    lineWidth: 0,
    createImageData: (w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) }),
    putImageData(img) { this.image = img; },
    strokeRect(x, y, w, h) { this.strokes.push({ x, y, w, h }); },
  };
  return ctx;
}

/** @returns {{canvas: object, ctx: object, listeners: Function[]}} canvas stand-in with a click listener list */
function fakeCanvas() {
  const ctx = fakeContext(BOX.width, BOX.height);
  const listeners = [];
  const presses = [];
  const canvas = {
    width: BOX.width,
    height: BOX.height,
    getContext: () => ctx,
    addEventListener: (type, fn) => { if (type === "click") listeners.push(fn); else if (type === "pointerdown") presses.push(fn); },
    removeEventListener: (type, fn) => { if (type !== "click") return; const i = listeners.indexOf(fn); if (i >= 0) listeners.splice(i, 1); },
    getBoundingClientRect: () => ({ left: 0, top: 0, width: BOX.width, height: BOX.height }),
  };
  return { canvas, ctx, listeners, presses };
}

/** @returns {object} a renderer stand-in with empty sand, centred camera and orientation top */
function fakeRenderer() {
  const n = MAP_SIDE * MAP_SIDE;
  return {
    images: new Array(n).fill(100),
    buildingIds: new Uint16Array(n),
    terrain: new Uint32Array(n),
    edges: new Uint8Array(n),
    camera: { x: 114, y: 114 },
    orientation: 0,
  };
}

/** @returns {number[]} pixel indices in the image whose RGB equals a colour */
function pixelsOf(image, colour) {
  const found = [];
  const { data } = image;
  const r = (colour >> 16) & 255, g = (colour >> 8) & 255, b = colour & 255;
  for (let p = 0; p < data.length; p += 4) {
    if (data[p] === r && data[p + 1] === g && data[p + 2] === b && data[p + 3] === 255) found.push(p / 4);
  }
  return found;
}

test("tile colours: buildings first, then terrain flags in native order", () => {
  assert.equal(tileColour(7, 0), MinimapColour.building);
  assert.equal(tileColour(0, 4), MinimapColour.water);
  assert.equal(tileColour(0, 64), MinimapColour.road);
  assert.equal(tileColour(0, 0), MinimapColour.sand);
});

test("draw paints the box with the native size and no stroke (the view rectangle is pixels)", () => {
  const { canvas, ctx } = fakeCanvas();
  const renderer = fakeRenderer();
  new Minimap(canvas, renderer).draw();
  assert.equal(ctx.image.width, BOX.width);
  assert.equal(ctx.image.height, BOX.height);
  const sand = pixelsOf(ctx.image, MinimapColour.sand);
  assert.ok(sand.length > 0, "the flat map paints sand");
  assert.equal(ctx.strokes.length, 0);
});

test("a hostile walker colours its tile's two pixels and a click five pixels left of them, in the native click box, reports that tile", () => {
  const { canvas, ctx, listeners } = fakeCanvas();
  const renderer = fakeRenderer();
  const tile = gridIndex(114, 114);
  const minimap = new Minimap(canvas, renderer);
  minimap.state = { walkerKinds: new Uint8Array(MAP_SIDE * MAP_SIDE) };
  minimap.state.walkerKinds[tile] = WalkerKind.hostile;
  minimap.draw();
  const hits = pixelsOf(ctx.image, MinimapColour.hostile);
  assert.ok(hits.length >= 1, "the hostile cell paints its pixels, less any the view rectangle covers");
  const picked = [];
  minimap.onPick((t) => picked.push(t));
  const px = hits[0] % BOX.width, py = Math.floor(hits[0] / BOX.width);
  listeners[0]({ clientX: px - 5 + 0.5, clientY: py + 0.5 });
  assert.deepEqual(picked, [{ x: 114, y: 114 }]);
  minimap.dispose();
  assert.equal(listeners.length, 0);
});

test("a mouse press picks once, its release and click do not pick again, the right button picks too and a finger picks with its tap", () => {
  const { canvas, listeners, presses } = fakeCanvas();
  const minimap = new Minimap(canvas, fakeRenderer());
  minimap.draw();
  let picks = 0;
  minimap.onPick(() => { picks += 1; });
  const at = { clientX: BOX.width / 2, clientY: BOX.height / 2 };
  presses[0]({ ...at, pointerType: "mouse", button: 0 });
  assert.equal(picks, 1);
  listeners[0](at);
  assert.equal(picks, 1);
  presses[0]({ ...at, pointerType: "mouse", button: 2 });
  assert.equal(picks, 2);
  presses[0]({ ...at, pointerType: "touch", button: 0 });
  assert.equal(picks, 2);
  listeners[0](at);
  assert.equal(picks, 3);
});

test("a click on a cell without a valid map image picks nothing (MinimapMouseGrid)", () => {
  const { canvas, presses } = fakeCanvas();
  const renderer = fakeRenderer();
  const minimap = new Minimap(canvas, renderer);
  minimap.draw();
  const picked = [];
  minimap.onPick((t) => picked.push(t));
  const press = { clientX: BOX.width / 2, clientY: BOX.height / 2, pointerType: "mouse", button: 0 };
  presses[0](press);
  assert.equal(picked.length, 1);
  renderer.images[gridIndex(picked[0].x, picked[0].y)] = 5;
  presses[0](press);
  assert.equal(picked.length, 1);
});
