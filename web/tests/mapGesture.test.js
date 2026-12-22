// Tests for the city map gesture state machine (js/ui/mapGesture.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMapGesture, TAP_DISTANCE } from "../js/ui/mapGesture.js";

const TILE = { x: 5, y: 7 };
/**
 * Builds a pointer event for the tracker.
 * @param {number} id pointer id
 * @param {string} type pointer type
 * @param {number} x x in game pixels
 * @param {number} y y in game pixels
 * @returns {object} event
 */
const ev = (id, type, x, y) => ({ id, type, button: 0, x, y, tile: { x: x / 10, y: y / 10 } });
const kinds = (actions) => actions.map((a) => a.kind);

test("a touch tap without movement places on its tile", () => {
  const g = createMapGesture({ drawing: () => true });
  assert.deepEqual(kinds(g.down(ev(1, "touch", 50, 70))), ["capture"]);
  const up = g.up(ev(1, "touch", 51, 70));
  assert.deepEqual(kinds(up), ["tap"]);
  assert.deepEqual(up[0].tile, { x: 5.1, y: 7 });
});

test("a movement below the tap distance is still a tap and starts no drag", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down(ev(1, "touch", 50, 70));
  assert.deepEqual(g.move(ev(1, "touch", 50 + TAP_DISTANCE - 2, 70)), []);
  assert.deepEqual(kinds(g.up(ev(1, "touch", 50, 70))), ["tap"]);
});

test("a build drag starts at the press tile, previews, and commits on release", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down({ ...ev(1, "touch", 50, 70), tile: TILE });
  const first = g.move(ev(1, "touch", 60, 70));
  assert.deepEqual(kinds(first), ["dragStart", "dragMove"]);
  assert.deepEqual(first[0].tile, TILE);
  assert.deepEqual(kinds(g.move(ev(1, "touch", 70, 70))), ["dragMove"]);
  assert.deepEqual(kinds(g.up(ev(1, "touch", 80, 70))), ["dragEnd"]);
});

test("without a construction tool one finger scrolls and does not tap", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down(ev(1, "touch", 100, 100));
  const move = g.move(ev(1, "touch", 90, 104));
  assert.deepEqual(move, [{ kind: "scroll", dx: 10, dy: -4 }]);
  assert.deepEqual(g.up(ev(1, "touch", 90, 104)), []);
});

test("a second finger cancels the build drag and starts a pan", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down(ev(1, "touch", 50, 70));
  g.move(ev(1, "touch", 80, 70));
  assert.deepEqual(kinds(g.down(ev(2, "touch", 150, 70))), ["dragCancel", "capture"]);
  assert.equal(g.panning(), true);
  assert.deepEqual(g.up(ev(1, "touch", 80, 70)), []);
  assert.deepEqual(g.up(ev(2, "touch", 150, 70)), []);
});

test("two fingers scroll by the centre movement, pixel by pixel", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down(ev(1, "touch", 100, 100));
  g.down(ev(2, "touch", 200, 100));
  let total = 0;
  for (let i = 1; i <= 37; i++) {
    const a = g.move(ev(1, "touch", 100 + i, 100));
    const b = g.move(ev(2, "touch", 200 + i, 100));
    for (const action of [...a, ...b]) total += action.dx;
  }
  assert.equal(total, -37);
});

test("lifting one of two fingers ends the pan and the remaining finger neither taps nor builds", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down(ev(1, "touch", 50, 70));
  g.down(ev(2, "touch", 150, 70));
  g.up(ev(2, "touch", 150, 70));
  assert.equal(g.panning(), false);
  assert.deepEqual(g.move(ev(1, "touch", 200, 70)), []);
  assert.deepEqual(g.up(ev(1, "touch", 200, 70)), []);
});

test("a system cancel drops a build drag and a press", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down(ev(1, "touch", 50, 70));
  g.move(ev(1, "touch", 80, 70));
  assert.deepEqual(kinds(g.cancel({ id: 1 })), ["dragCancel"]);
  g.down(ev(1, "touch", 50, 70));
  assert.deepEqual(g.cancel({ id: 1 }), []);
});

test("the mouse hovers without a press and its right button starts nothing", () => {
  const g = createMapGesture({ drawing: () => true });
  assert.deepEqual(kinds(g.move(ev(1, "mouse", 10, 10))), ["hover"]);
  assert.deepEqual(g.down({ ...ev(1, "mouse", 10, 10), button: 2 }), []);
  assert.deepEqual(g.up(ev(1, "mouse", 10, 10)), []);
});

test("a two-finger tap without movement is reported once both fingers are lifted", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down({ id: 1, type: "touch", x: 10, y: 10, tile: null });
  g.down({ id: 2, type: "touch", x: 40, y: 10, tile: null });
  g.move({ id: 2, type: "touch", x: 41, y: 10, tile: null });
  assert.deepEqual(g.up({ id: 1, tile: null }), []);
  assert.deepEqual(g.up({ id: 2, tile: null }), [{ kind: "twoFingerTap" }]);
});

test("a two-finger pan is not a two-finger tap", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down({ id: 1, type: "touch", x: 10, y: 10, tile: null });
  g.down({ id: 2, type: "touch", x: 40, y: 10, tile: null });
  g.move({ id: 1, type: "touch", x: 60, y: 10, tile: null });
  g.up({ id: 1, tile: null });
  assert.deepEqual(g.up({ id: 2, tile: null }), []);
});
