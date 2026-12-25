// Tests for the city map gesture state machine (js/ui/mapGesture.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  createMapGesture, placementVibration, EDGE_SPEED, GHOST_LIFT, INERTIA_DECAY, RESUME_GRACE, TAP_DISTANCE, TAP_TIME,
} from "../js/ui/mapGesture.js";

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

test("a mouse tap without movement places on its tile", () => {
  const g = createMapGesture({ drawing: () => true });
  assert.deepEqual(kinds(g.down(ev(1, "mouse", 50, 70))), ["capture"]);
  const up = g.up(ev(1, "mouse", 51, 70));
  assert.deepEqual(kinds(up), ["tap"]);
  assert.deepEqual(up[0].tile, { x: 5.1, y: 7 });
});

test("a movement below the tap distance is still a tap and starts no drag", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down(ev(1, "mouse", 50, 70));
  assert.deepEqual(g.move(ev(1, "mouse", 50 + TAP_DISTANCE - 2, 70)), []);
  assert.deepEqual(kinds(g.up(ev(1, "mouse", 50, 70))), ["tap"]);
});

test("a build drag starts at the press tile, previews, and commits on release", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down({ ...ev(1, "mouse", 50, 70), tile: TILE });
  const first = g.move(ev(1, "mouse", 60, 70));
  assert.deepEqual(kinds(first), ["dragStart", "dragMove"]);
  assert.deepEqual(first[0].tile, TILE);
  assert.deepEqual(kinds(g.move(ev(1, "mouse", 70, 70))), ["dragMove"]);
  assert.deepEqual(kinds(g.up(ev(1, "mouse", 80, 70))), ["dragEnd"]);
});

test("without a construction tool the mouse scrolls and does not tap", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down(ev(1, "mouse", 100, 100));
  const move = g.move(ev(1, "mouse", 90, 104));
  assert.deepEqual(move, [{ kind: "scroll", dx: 10, dy: -4 }]);
  assert.deepEqual(g.up(ev(1, "mouse", 90, 104)), []);
});

test("two fingers scroll by the centre movement, pixel by pixel", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down(ev(1, "touch", 100, 100));
  g.down(ev(2, "touch", 200, 100));
  let total = 0;
  for (let i = 1; i <= 37; i++) {
    const a = g.move(ev(1, "touch", 100 + i, 100));
    const b = g.move(ev(2, "touch", 200 + i, 100));
    for (const action of [...a, ...b]) if (action.kind === "scroll") total += action.dx;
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
  g.down(ev(1, "mouse", 50, 70));
  g.move(ev(1, "mouse", 80, 70));
  assert.deepEqual(kinds(g.cancel({ id: 1, type: "mouse" })), ["dragCancel"]);
  g.down(ev(1, "mouse", 50, 70));
  assert.deepEqual(g.cancel({ id: 1, type: "mouse" }), []);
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
  assert.deepEqual(g.up({ id: 1, type: "touch", tile: null }), []);
  assert.deepEqual(g.up({ id: 2, type: "touch", tile: null }), [{ kind: "twoFingerTap", tile: null }]);
});

test("a two-finger tap gives the tile at the centre of the fingers and a three-finger tap is its own action", () => {
  const g = createMapGesture({ drawing: () => false, tileAt: (x, y) => ({ x, y }) });
  g.down({ id: 1, type: "touch", x: 10, y: 10, tile: null });
  g.down({ id: 2, type: "touch", x: 40, y: 30, tile: null });
  g.up({ id: 1, type: "touch", tile: null });
  assert.deepEqual(g.up({ id: 2, type: "touch", tile: null }), [{ kind: "twoFingerTap", tile: { x: 25, y: 20 } }]);
  g.down({ id: 1, type: "touch", x: 10, y: 10, tile: null });
  g.down({ id: 2, type: "touch", x: 40, y: 10, tile: null });
  g.down({ id: 3, type: "touch", x: 70, y: 10, tile: null });
  g.up({ id: 1, type: "touch", tile: null });
  g.up({ id: 2, type: "touch", tile: null });
  assert.deepEqual(g.up({ id: 3, type: "touch", tile: null }), [{ kind: "threeFingerTap" }]);
});

test("fingers that tremble on the glass still make a two-finger tap", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down({ id: 1, type: "touch", x: 100, y: 100, tile: null });
  g.down({ id: 2, type: "touch", x: 160, y: 120, tile: null });
  // Many small moves around the press points: their path is long, but no finger leaves its place.
  for (let step = 0; step < 12; step++) {
    g.move({ id: 1, type: "touch", x: 100 + (step % 2) * 3, y: 100 + (step % 3), tile: null });
    g.move({ id: 2, type: "touch", x: 160 - (step % 2) * 3, y: 120 + (step % 2) * 2, tile: null });
  }
  g.up({ id: 1, type: "touch", tile: null });
  assert.deepEqual(kinds(g.up({ id: 2, type: "touch", tile: null })), ["twoFingerTap"]);
});

test("a finger that slid away from its place and back made no two-finger tap", () => {
  const g = createMapGesture({ drawing: () => true });
  g.down({ id: 1, type: "touch", x: 100, y: 100, tile: null });
  g.down({ id: 2, type: "touch", x: 160, y: 120, tile: null });
  g.move({ id: 2, type: "touch", x: 190, y: 120, tile: null });
  g.move({ id: 2, type: "touch", x: 160, y: 120, tile: null });
  g.up({ id: 1, type: "touch", tile: null });
  assert.deepEqual(g.up({ id: 2, type: "touch", tile: null }), []);
});

test("a finger that panned before the second one came makes no two-finger tap, and its pinch zooms at once", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down({ id: 1, type: "touch", x: 100, y: 100, tile: null });
  g.move({ id: 1, type: "touch", x: 160, y: 100, tile: null });
  g.down({ id: 2, type: "touch", x: 260, y: 100, tile: null });
  // The fingers part by two pixels each: less than a tap allows, yet the first finger had already moved.
  assert.ok(kinds(g.move({ id: 2, type: "touch", x: 264, y: 100, tile: null })).includes("zoom"));
  g.up({ id: 1, type: "touch", tile: null });
  assert.deepEqual(g.up({ id: 2, type: "touch", tile: null }), []);
});

test("a two-finger pan is not a two-finger tap", () => {
  const g = createMapGesture({ drawing: () => false });
  g.down({ id: 1, type: "touch", x: 10, y: 10, tile: null });
  g.down({ id: 2, type: "touch", x: 40, y: 10, tile: null });
  g.move({ id: 1, type: "touch", x: 60, y: 10, tile: null });
  g.up({ id: 1, type: "touch", tile: null });
  assert.deepEqual(g.up({ id: 2, type: "touch", tile: null }), []);
});

/** Edges of the test map in game pixels. */
const VIEW = { left: 0, top: 0, right: 800, bottom: 600 };
/**
 * Builds a finger event with a time.
 * @param {number} id pointer id
 * @param {number} x x in game pixels
 * @param {number} y y in game pixels
 * @param {number} [time] time in ms
 * @returns {object} event
 */
const finger = (id, x, y, time = 0) => ({ ...ev(id, "touch", x, y), time });
/**
 * Creates a tracker whose tiles are a tenth of the point, moved by `camera`.
 * @param {"browse"|"ghost"|"draw"} mode what one finger does
 * @param {{x: number, y: number}} [camera] scroll of the test map
 * @returns {object} tracker
 */
const tracker = (mode, camera = { x: 0, y: 0 }) => createMapGesture({
  drawing: () => mode !== "browse", dragTool: () => mode === "draw", view: () => VIEW,
  tileAt: (x, y) => ({ x: (x + camera.x) / 10, y: (y + camera.y) / 10 }),
});

test("touch browse: a jittering short press taps, a long one does not, a longer way pans", () => {
  const g = tracker("browse");
  g.down(finger(1, 100, 100));
  for (let i = 0; i < 20; i++) assert.deepEqual(g.move(finger(1, 100 + (i % 2) * 4, 100, i)), []);
  assert.deepEqual(kinds(g.up(finger(1, 102, 100, 100))), ["tap"]);
  g.down(finger(1, 100, 100, 1000));
  assert.deepEqual(g.up(finger(1, 100, 100, 1001 + TAP_TIME)), []);
  g.down(finger(1, 100, 100, 3000));
  assert.deepEqual(g.move(finger(1, 88, 100.5, 3010)), [{ kind: "scroll", dx: 12, dy: -0.5 }]);
  assert.deepEqual(g.up(finger(1, 88, 100.5, 3400)), []);
  assert.equal(g.animating(), false, "a finger that rested leaves no inertia");
});

/**
 * Flings the view: 20 pixels left every 10 ms.
 * @param {object} g tracker
 * @returns {number} release time
 */
const fling = (g) => {
  g.down(finger(1, 300, 100, 0));
  for (let i = 1; i <= 5; i++) g.move(finger(1, 300 - 20 * i, 100, 10 * i));
  g.up(finger(1, 200, 100, 50));
  return 50;
};

test("inertia keeps the release speed, decays and stops", () => {
  const g = tracker("browse");
  let now = fling(g);
  assert.equal(g.animating(), true);
  const steps = [];
  while (g.animating() && steps.length < 1000) steps.push(g.frame(now += 16)[0].dx);
  assert.ok(steps[0] > 30 && steps[0] < 32);
  assert.ok(steps.every((dx, i) => i === 0 || dx < steps[i - 1]));
  const total = steps.reduce((sum, dx) => sum + dx, 0);
  assert.ok(total > 0.9 * 2 * INERTIA_DECAY && total <= 2 * INERTIA_DECAY);
  assert.deepEqual(g.frame(now + 16), []);
});

test("a touch stops the inertia without a tap", () => {
  const g = tracker("browse");
  fling(g);
  g.down(finger(1, 100, 100, 100));
  assert.equal(g.animating(), false);
  assert.deepEqual(g.up(finger(1, 100, 100, 120)), []);
});

test("a single building shows its ghost above the finger and places there on release", () => {
  const g = tracker("ghost");
  const at = (x, y) => ({ x: x / 10, y: (y - GHOST_LIFT) / 10 });
  assert.deepEqual(g.down(finger(1, 100, 200))[1], { kind: "hover", tile: at(100, 200) });
  assert.deepEqual(g.move(finger(1, 150, 220)), [{ kind: "hover", tile: at(150, 220) }]);
  assert.deepEqual(g.up(finger(1, 150, 220, 2000)), [{ kind: "tap", tile: at(150, 220) }]);
});

test("two fingers with a single building pan and zoom without placing it", () => {
  const g = tracker("ghost");
  g.down(finger(1, 100, 200));
  assert.deepEqual(kinds(g.down(finger(2, 200, 200))), ["capture"]);
  assert.deepEqual(g.move(finger(2, 240, 200)), [{ kind: "scroll", dx: -20, dy: 0 }, { kind: "zoom", factor: 1.4, x: 170, y: 200 }]);
  assert.deepEqual(g.up(finger(2, 240, 200, 500)), []);
  assert.deepEqual(g.move(finger(1, 150, 200, 900)), []);
  assert.deepEqual(g.up(finger(1, 150, 200, 1000)), []);
});

test("a dragged tool draws from the press tile and commits on release; a tap stays a tap", () => {
  const g = tracker("draw");
  g.down(finger(1, 200, 200));
  assert.deepEqual(g.move(finger(1, 230, 200)), [
    { kind: "dragStart", tile: { x: 20, y: 20 } }, { kind: "dragMove", tile: { x: 23, y: 20 } }]);
  assert.deepEqual(g.up(finger(1, 260, 200)), [{ kind: "dragEnd", tile: { x: 26, y: 20 } }]);
  g.down(finger(1, 200, 200));
  assert.deepEqual(kinds(g.up(finger(1, 201, 200))), ["tap"]);
});

test("a second finger pauses the drawing, pans, and the remaining finger goes on from the same start", () => {
  const g = tracker("draw");
  g.down(finger(1, 200, 200));
  g.move(finger(1, 230, 200));
  assert.deepEqual(kinds(g.down(finger(2, 400, 200))), ["capture"]);
  assert.deepEqual(kinds(g.move(finger(2, 420, 200))), ["scroll", "zoom"]);
  assert.deepEqual(kinds(g.up(finger(1, 230, 200, 1000))), ["dragMove"]);
  assert.deepEqual(kinds(g.move(finger(2, 430, 200, 1100))), ["dragMove"]);
  assert.deepEqual(g.up(finger(2, 430, 200, 1001 + RESUME_GRACE)), [{ kind: "dragEnd", tile: { x: 43, y: 20 } }]);
});

test("two fingers lifted together during a drawing commit nothing", () => {
  const g = tracker("draw");
  g.down(finger(1, 200, 200));
  g.move(finger(1, 230, 200));
  g.down(finger(2, 400, 200));
  g.up(finger(2, 400, 200, 1000));
  assert.deepEqual(kinds(g.up(finger(1, 230, 200, 1020))), ["dragCancel"]);
});

test("a drawing finger near an edge scrolls the map steadily and extends the drag", () => {
  const camera = { x: 0, y: 0 };
  const g = tracker("draw", camera);
  g.down(finger(1, 700, 300));
  g.move(finger(1, 740, 300));
  assert.equal(g.animating(), false);
  g.move(finger(1, 790, 300));
  assert.equal(g.animating(), true);
  const tiles = [];
  for (const now of [100, 116, 132, 148]) {
    for (const a of g.frame(now)) {
      if (a.kind === "scroll") {
        camera.x += a.dx;
        assert.equal(a.dy, 0);
      } else tiles.push(a.tile.x);
    }
  }
  assert.ok(Math.abs(camera.x - 3 * 16 * EDGE_SPEED) < 1e-9);
  assert.ok(tiles[3] > tiles[0]);
  g.down(finger(2, 400, 300));
  assert.equal(g.animating(), false, "a paused drawing does not scroll");
});

test("a drawing that starts at an edge and leaves it does not scroll", () => {
  const g = tracker("draw");
  g.down(finger(1, 10, 300));
  g.move(finger(1, 30, 300));
  assert.equal(g.animating(), false);
});

test("a browser cancel commits nothing and drops the preview", () => {
  for (const mode of ["ghost", "draw"]) {
    const g = tracker(mode);
    g.down(finger(1, 200, 200));
    g.move(finger(1, 240, 200));
    assert.deepEqual(kinds(g.cancel({ id: 1, type: "touch" })), ["dragCancel"]);
    assert.deepEqual(g.up(finger(1, 240, 200)), []);
  }
  const paused = tracker("draw");
  paused.down(finger(1, 200, 200));
  paused.move(finger(1, 240, 200));
  paused.down(finger(2, 400, 200));
  assert.deepEqual(kinds(paused.cancel({ id: 2, type: "touch" })), ["dragCancel"]);
  assert.deepEqual(paused.up(finger(1, 240, 200, 900)), []);
  const browse = tracker("browse");
  browse.down(finger(1, 200, 200));
  assert.deepEqual(browse.cancel({ id: 1, type: "touch" }), []);
});

test("a long press acts as a right click only for a finger resting on its press point", () => {
  const g = tracker("ghost");
  assert.equal(g.longPress(), true, "the mouse is not affected");
  g.down(finger(1, 200, 200));
  g.move(finger(1, 240, 200));
  assert.equal(g.longPress(), false);
  assert.deepEqual(kinds(g.up(finger(1, 240, 200))), ["tap"]);
  g.down(finger(1, 200, 200));
  assert.equal(g.longPress(), true);
  assert.deepEqual(g.up(finger(1, 200, 200)), []);
});

test("placed and refused placements vibrate differently, other results not at all", () => {
  assert.notDeepEqual(placementVibration(true), placementVibration(false));
  assert.equal(placementVibration(undefined), null);
});

test("a two-finger tap during a drag cancels the drag and reports the right click", () => {
  const g = createMapGesture({ drawing: () => true, dragTool: () => true, tileAt: (x, y) => ({ x, y }) });
  g.down({ id: 1, type: "touch", x: 10, y: 10, time: 0, tile: { x: 1, y: 1 } });
  g.move({ id: 1, type: "touch", x: 80, y: 10, time: 50, tile: { x: 3, y: 1 } });
  g.down({ id: 2, type: "touch", x: 120, y: 10, time: 60, tile: null });
  g.up({ id: 2, type: "touch", x: 120, y: 10, time: 100, tile: null });
  const actions = g.up({ id: 1, type: "touch", x: 80, y: 10, time: 110, tile: { x: 3, y: 1 } });
  assert.deepEqual(actions.map((a) => a.kind), ["dragCancel", "twoFingerTap"]);
});
