/** Tests of the walker (figure) layer: facing, progress and placement math, and the sprite cache. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  DIRECTION_COUNT,
  DIRECTION_TOP,
  PROGRESS_STEPS,
  TALL_FIGURE_TYPES,
  crossCountryOffset,
  figureFacing,
  figureOffset,
  figureTopLeft,
  imageFacing,
  isDrawableWalker,
  isTallFigure,
  progressOffset,
  walkerSprite,
  preloadWalkerSprites,
  drawWalkers,
  ballistaRaise,
  drawHighTileWalkers,
} from "../js/render/walkerLayer.js";
import { Orientation } from "../js/render/cityGeometry.js";
import { WalkerState } from "../js/sim/cityState.js";
import { attachToTile, ensureTileChain } from "../js/sim/tileChain.js";

/** Walker type id of a plain infantry figure (WalkerTypeIds.h). */
const INFANTRY = 12;
/** Walker type id of a cart pusher, which is a short figure (WalkerTypeIds.h). */
const CART_PUSHER = 4;

/**
 * Builds a walker record with every field the layer reads set to a neutral value.
 * @param {Object} [overrides] fields to set
 * @returns {Object} walker record fields
 */
function walker(overrides = {}) {
  return {
    type: CART_PUSHER,
    state: WalkerState.Alive,
    direction: DIRECTION_TOP,
    previousDirection: DIRECTION_TOP,
    imageId: 1,
    x: 0,
    y: 0,
    progressOnTile: 0,
    isOnRoad: 0,
    currentHeight: 0,
    useCrossCountry: 0,
    crossCountryX: 0,
    crossCountryY: 0,
    missileDamage: 0,
    ...overrides,
  };
}

test("tall figure types are listed and recognised", () => {
  assert.ok(TALL_FIGURE_TYPES.includes(INFANTRY));
  assert.equal(isTallFigure(INFANTRY), true);
  assert.equal(isTallFigure(CART_PUSHER), false);
});

test("facing uses the current direction, then the previous one, then the top", () => {
  assert.equal(figureFacing(walker({ direction: 5 })), 5);
  assert.equal(figureFacing(walker({ direction: 200, previousDirection: 3 })), 3);
  assert.equal(figureFacing(walker({ direction: 200, previousDirection: 200 })), DIRECTION_TOP);
});

test("image facing subtracts the orientation and wraps negative values", () => {
  assert.equal(imageFacing(0, Orientation.top), 0);
  assert.equal(imageFacing(0, Orientation.right), DIRECTION_COUNT - 1);
  assert.equal(imageFacing(5, Orientation.left), 2);
  for (let facing = 0; facing < DIRECTION_COUNT; facing++) {
    for (const orientation of [0, 1, 2, 3]) {
      const result = imageFacing(facing, orientation);
      assert.ok(result >= 0 && result < DIRECTION_COUNT);
    }
  }
});

test("progress tables hold eight facings of sixteen steps", () => {
  const first = progressOffset(0, 0);
  assert.deepEqual(first, { x: 2, y: -1 });
  const lastOfFacing0 = progressOffset(0, PROGRESS_STEPS - 1);
  assert.deepEqual(lastOfFacing0, { x: 0, y: 0 });
  assert.deepEqual(progressOffset(1, 8), { x: -24, y: 0 });
  assert.deepEqual(progressOffset(2, 0), { x: 2, y: 1 });
  for (let facing = 0; facing < DIRECTION_COUNT; facing++) {
    for (let step = 0; step < PROGRESS_STEPS; step++) {
      const offset = progressOffset(facing, step);
      assert.equal(Number.isFinite(offset.x) && Number.isFinite(offset.y), true);
    }
  }
});

test("cross-country offset follows the orientation", () => {
  const base = walker({ crossCountryX: 4, crossCountryY: 1, missileDamage: 3 });
  assert.deepEqual(crossCountryOffset(base, Orientation.top), { x: 2 * (4 - 1), y: 4 + 1 - 3 });
  assert.deepEqual(crossCountryOffset(base, Orientation.right), { x: 2 * (4 + 1), y: -(4 - 1) - 3 });
  assert.deepEqual(crossCountryOffset(base, Orientation.bottom), { x: -2 * (4 - 1), y: -(4 + 1) - 3 });
  assert.deepEqual(crossCountryOffset(base, Orientation.left), { x: -2 * (4 + 1), y: 4 - 1 - 3 });
});

test("cross-country position wraps modulo the cross-country tile", () => {
  const wrapped = walker({ crossCountryX: 17, crossCountryY: 2 });
  assert.deepEqual(crossCountryOffset(wrapped, Orientation.top), { x: 2 * (2 - 2), y: 2 + 2 });
});

test("figure offset adds the base, the progress and the height", () => {
  const plain = walker({ type: CART_PUSHER, progressOnTile: 0, currentHeight: 2 });
  assert.deepEqual(figureOffset(plain, 0, Orientation.top), { x: 2 + 2, y: 10 + -1 - 2 });
});

test("tall figures on a road are raised", () => {
  const onRoad = walker({ type: INFANTRY, isOnRoad: 1 });
  const offRoad = walker({ type: INFANTRY, isOnRoad: 0 });
  const a = figureOffset(onRoad, 0, Orientation.top);
  const b = figureOffset(offRoad, 0, Orientation.top);
  // The native adds ROAD_RAISE_Y to y, so a figure on a road is drawn 5 px lower on the screen.
  assert.equal(a.y - b.y, 5);
});

test("sprite offsets shift the top-left corner", () => {
  const centre = { sx: 400, sy: 300 };
  const corner = figureTopLeft(centre, { x: 4, y: 9 }, { offsetX: 6, offsetY: 20 });
  // The native half tile width is 29, one pixel less than the distance from the tile's edge to its drawn centre.
  assert.deepEqual(corner, { left: 400 - 1 + 4 - 6, top: 300 + 9 - 20 });
});

test("only alive walkers with an image are drawable", () => {
  assert.equal(isDrawableWalker(walker()), true);
  assert.equal(isDrawableWalker(walker({ state: WalkerState.Unused })), false);
  assert.equal(isDrawableWalker(walker({ imageId: 0 })), false);
});

test("ghost walkers, such as soldiers away in the kingdom, are not drawn", () => {
  const ghost = walker({ isGhost: 1 });
  assert.equal(isDrawableWalker(ghost), false);
  const drawn = [];
  const ctx = { drawImage: (...args) => drawn.push(args) };
  const renderer = { viewTurn: Orientation.top, orientation: 0, tileCentre: () => ({ sx: 0, sy: 0 }), sprites: {}, runtimeImages: [] };
  drawWalkers(ctx, renderer, { walkers: [ghost] });
  assert.equal(drawn.length, 0);
});

test("sprites load once and drawWalkers draws them after they arrive", async () => {
  const drawn = [];
  const bitmap = { close() {} };
  let ready = 0;
  const renderer = {
    disposed: false,
    viewTurn: Orientation.top, orientation: 0,
    runtimeImages: [{ name: "lib", count: 10, first: 1, last: 10, skip: 0 }],
    sprites: {
      library: async () => ({ images: [{ animation: { offsetX: 3, offsetY: 4 } }] }),
      bitmap: async () => bitmap,
    },
    onImageReady: () => { ready++; },
    tileCentre: () => ({ sx: 100, sy: 50 }),
  };
  const ctx = { drawImage: (...args) => drawn.push(args) };
  const state = { walkers: [walker({ imageId: 1, x: 2, y: 3 })] };

  assert.equal(walkerSprite(renderer, 1), null);
  drawWalkers(ctx, renderer, state);
  assert.equal(drawn.length, 0);
  await new Promise((resolve) => setTimeout(resolve, 0));
  assert.equal(ready, 1);
  drawWalkers(ctx, renderer, state);
  assert.equal(drawn.length, 1);
  assert.equal(drawn[0][0], bitmap);
  // Facing 0, progress 0: offset (2 + 2, 10 - 1), then minus the sprite offsets (3, 4).
  assert.deepEqual(drawn[0].slice(1), [100 - 1 + 4 - 3, 50 + 9 - 4]);
});

test("a figure picture of an opened library is drawn on its first frame, not one frame later", async () => {
  const opened = new Set();
  const drawn = [];
  const record = { animation: { offsetX: 0, offsetY: 0 }, width: 8, height: 9 };
  const renderer = {
    disposed: false, viewTurn: Orientation.top, orientation: 0, imageTags: [],
    runtimeImages: [
      { name: "ui", count: 5, first: 1, last: 5, skip: 0 },
      { name: "figures", count: 200, first: 6, last: 205, skip: 0 },
      { name: "ground", count: 5, first: 206, last: 210, skip: 200 },
    ],
    sprites: {
      open: async (name) => { opened.add(name); },
      bitmapNow: (library, index) => (opened.has(library) ? { bitmap: { library, index }, record } : null),
      library: async () => ({ images: [] }),
      bitmap: async () => null,
    },
    tileCentre: () => ({ sx: 0, sy: 0 }),
  };
  const ctx = { drawImage: (bitmap) => drawn.push(bitmap) };
  // An ostrich waits hidden at the load, then grazes with a picture no preload list names.
  const ostrich = walker({ type: 69, imageId: 0 });
  await preloadWalkerSprites(renderer, [ostrich], 0);
  assert.deepEqual([...opened], ["figures"]);
  ostrich.imageId = 150;
  ostrich.type = 0;
  drawWalkers(ctx, renderer, { walkers: [ostrich] });
  assert.deepEqual(drawn, [{ library: "figures", index: 144 }]);
});

test("the high layer draws the walkers of a tile whose height timer runs, ghosts included", async () => {
  const drawn = [];
  const bitmap = { close() {} };
  const renderer = {
    disposed: false,
    viewTurn: Orientation.top, orientation: 0,
    runtimeImages: [{ name: "lib", count: 10, first: 1, last: 10, skip: 0 }],
    sprites: { library: async () => ({ images: [{ animation: { offsetX: 0, offsetY: 0 } }] }), bitmap: async () => bitmap },
    onImageReady: () => {},
    tileCentre: () => ({ sx: 0, sy: 0 }),
  };
  const tile = 44 + 2 * 228;
  const sentry = walker({ isGhost: 1, heightAdjustedTicks: 3, gridOffset: tile, x: 44, y: 2 });
  const plain = walker({ gridOffset: tile, x: 44, y: 2 });
  const state = { walkers: [null, sentry, plain], grids: { terrain: new Uint32Array(228 * 228) } };
  const ctx = { drawImage: (...args) => drawn.push(args) };
  drawHighTileWalkers(ctx, renderer, state, tile);
  await new Promise((resolve) => setTimeout(resolve, 0));
  drawHighTileWalkers(ctx, renderer, state, tile);
  assert.equal(drawn.length, 1, "only the raised walker is drawn again");
  drawn.length = 0;
  drawWalkers(ctx, renderer, { walkers: [sentry] });
  assert.equal(drawn.length, 0, "a raised ghost is left to the high layer");
});

test("a turned view subtracts the native orientation from the facing, not the quarter turn", async () => {
  const drawn = [];
  const renderer = {
    disposed: false, viewTurn: 1, orientation: 2,
    runtimeImages: [{ name: "lib", count: 10, first: 1, last: 10, skip: 0 }],
    sprites: { library: async () => ({ images: [{ animation: { offsetX: 0, offsetY: 0 } }] }), bitmap: async () => ({ close() {} }) },
    onImageReady: () => {}, tileCentre: () => ({ sx: 0, sy: 0 }),
  };
  const ctx = { drawImage: (...args) => drawn.push(args) };
  const state = { walkers: [walker({ imageId: 1, direction: 2, progressOnTile: 0 })] };
  drawWalkers(ctx, renderer, state);
  await new Promise((resolve) => setTimeout(resolve, 0));
  drawWalkers(ctx, renderer, state);
  // Direction 2 seen from orientation 2 faces the top: step (2, -1) on the base (2, 10), one pixel left of the drawn centre.
  assert.deepEqual(drawn[0].slice(1), [3, 9]);
});

test("a javelin of a ballista starts above the machine", () => {
  const state = { walkers: [null, { type: 62, currentHeight: 7 }, { type: 61, currentHeight: 7 }] };
  assert.equal(ballistaRaise(state, { type: 60, useCrossCountry: 1, buildingId: 1 }), 25);
  assert.equal(ballistaRaise(state, { type: 60, useCrossCountry: 1, buildingId: 2 }), 0);
  assert.equal(ballistaRaise(state, { type: 71, useCrossCountry: 1, buildingId: 1 }), 0);
});

test("a selected walker is drawn alone and its corner is kept", async () => {
  const drawn = [];
  const renderer = {
    disposed: false, viewTurn: Orientation.top, orientation: 0, selectedWalker: null, selectedCorner: null,
    runtimeImages: [{ name: "lib", count: 10, first: 1, last: 10, skip: 0 }],
    sprites: { library: async () => ({ images: [{ animation: { offsetX: 3, offsetY: 4 } }] }), bitmap: async () => ({ close() {} }) },
    onImageReady: null,
    tileCentre: () => ({ sx: 100, sy: 50 }),
  };
  const ctx = { drawImage: (...args) => drawn.push(args) };
  const state = { walkers: [walker({ imageId: 1, x: 2, y: 3 }), walker({ imageId: 1, x: 2, y: 3 })] };
  walkerSprite(renderer, 1);
  await new Promise((resolve) => setTimeout(resolve, 0));
  drawWalkers(ctx, renderer, state);
  assert.equal(drawn.length, 2);
  assert.equal(renderer.selectedCorner, null);
  drawn.length = 0;
  renderer.selectedWalker = state.walkers[1];
  drawWalkers(ctx, renderer, state);
  assert.equal(drawn.length, 1);
  assert.deepEqual([Math.round(renderer.selectedCorner.left), Math.round(renderer.selectedCorner.top)], drawn[0].slice(1));
});

test("a walker off its tile list, such as a soldier aboard a transport ship, is not drawn", async () => {
  const drawn = [];
  const ctx = { drawImage: (...args) => drawn.push(args) };
  const renderer = {
    disposed: false, viewTurn: Orientation.top, orientation: 0, imageTags: [],
    runtimeImages: [{ name: "lib", count: 10, first: 1, last: 10, skip: 0 }],
    sprites: { library: async () => ({ images: [{ animation: { offsetX: 0, offsetY: 0 } }] }), bitmap: async () => ({ close() {} }) },
    tileCentre: () => ({ sx: 100, sy: 50 }),
  };
  const soldier = walker({ id: 1, imageId: 1, gridOffset: 5, type: 12, actionState: 18 });
  const state = { walkers: [walker({ id: 0, state: WalkerState.Unused }), soldier], grids: {} };
  walkerSprite(renderer, 1);
  await new Promise((resolve) => setTimeout(resolve, 0));
  drawWalkers(ctx, renderer, state);
  assert.equal(drawn.length, 0);
  soldier.actionState = 11;
  attachToTile(ensureTileChain(state), soldier);
  drawWalkers(ctx, renderer, state);
  assert.equal(drawn.length, 1);
});
