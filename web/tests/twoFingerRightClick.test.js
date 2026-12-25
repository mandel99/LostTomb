import test from "node:test";
import assert from "node:assert/strict";
import { createTwoFingerTap, TWO_FINGER_TAP_TIME } from "../js/ui/twoFingerRightClick.js";

test("two fingers down and up without moving give the point between them", () => {
  const tap = createTwoFingerTap();
  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  tap.down({ id: 2, x: 50, y: 30, time: 20 });
  assert.equal(tap.up({ id: 1, x: 10, y: 10, time: 100 }), null);
  assert.deepEqual(tap.up({ id: 2, x: 50, y: 30, time: 120 }), { x: 30, y: 20, onMap: false });
});

test("a tap tells whether both fingers went down on a map", () => {
  const tap = createTwoFingerTap();
  tap.down({ id: 1, x: 10, y: 10, time: 0, onMap: true });
  tap.down({ id: 2, x: 50, y: 30, time: 20, onMap: true });
  tap.up({ id: 1, time: 100 });
  assert.deepEqual(tap.up({ id: 2, time: 120 }), { x: 30, y: 20, onMap: true });
  tap.down({ id: 1, x: 10, y: 10, time: 200, onMap: true });
  tap.down({ id: 2, x: 50, y: 30, time: 220, onMap: false });
  tap.up({ id: 2, time: 300 });
  assert.deepEqual(tap.up({ id: 1, time: 320 }), { x: 30, y: 20, onMap: false });
});

test("a finger of a tap that reaches beyond the map is known while the tap is under way and at its last release", () => {
  const tap = createTwoFingerTap();
  // One finger alone, and two fingers on the map, are the map's own business.
  tap.down({ id: 1, x: 10, y: 10, time: 0, onMap: true });
  assert.equal(tap.reachesBeyondMap(50), false);
  tap.down({ id: 2, x: 50, y: 10, time: 20, onMap: true });
  assert.equal(tap.reachesBeyondMap(50), false);
  tap.up({ id: 1, time: 60 });
  tap.up({ id: 2, time: 70 });
  assert.equal(tap.reachesBeyondMap(70), false);

  // A finger on the map and one beside it: the map finger lifted first is not a tap of its own...
  tap.down({ id: 1, x: 10, y: 10, time: 100, onMap: true });
  tap.down({ id: 2, x: 900, y: 10, time: 120, onMap: false });
  assert.equal(tap.reachesBeyondMap(180), true);
  tap.up({ id: 1, time: 180 });
  assert.equal(tap.reachesBeyondMap(180), true);
  tap.up({ id: 2, time: 200 });
  // ...and neither is the one lifted last, at the release that completes the tap.
  assert.equal(tap.reachesBeyondMap(200), true);
  assert.equal(tap.reachesBeyondMap(201), false);
});

test("a finger that rests beside the map, or one that moved, leaves the taps on the map alone", () => {
  const tap = createTwoFingerTap();
  tap.down({ id: 1, x: 900, y: 10, time: 0, onMap: false });
  tap.down({ id: 2, x: 10, y: 10, time: TWO_FINGER_TAP_TIME + 100, onMap: true });
  assert.equal(tap.reachesBeyondMap(TWO_FINGER_TAP_TIME + 150), false);
  tap.up({ id: 2, time: TWO_FINGER_TAP_TIME + 150 });
  assert.equal(tap.up({ id: 1, time: TWO_FINGER_TAP_TIME + 200 }), null);
  assert.equal(tap.reachesBeyondMap(TWO_FINGER_TAP_TIME + 200), false);

  tap.down({ id: 1, x: 10, y: 10, time: 1000, onMap: true });
  tap.down({ id: 2, x: 900, y: 10, time: 1010, onMap: false });
  tap.move({ id: 1, x: 60, y: 10, time: 1030 });
  assert.equal(tap.reachesBeyondMap(1050), false);
});

test("one finger, three fingers, a moved finger, a slow press and a cancelled finger are no right click", () => {
  const tap = createTwoFingerTap();
  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  assert.equal(tap.up({ id: 1, x: 10, y: 10, time: 50 }), null);

  for (const id of [1, 2, 3]) tap.down({ id, x: id * 30, y: 10, time: 0 });
  tap.up({ id: 1, time: 50 });
  tap.up({ id: 2, time: 50 });
  assert.equal(tap.up({ id: 3, time: 50 }), null);

  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  tap.down({ id: 2, x: 50, y: 10, time: 0 });
  tap.move({ id: 2, x: 80, y: 10, time: 30 });
  tap.up({ id: 1, time: 50 });
  assert.equal(tap.up({ id: 2, time: 50 }), null);

  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  tap.down({ id: 2, x: 50, y: 10, time: 0 });
  tap.up({ id: 1, time: 50 });
  assert.equal(tap.up({ id: 2, time: TWO_FINGER_TAP_TIME + 1 }), null);

  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  tap.down({ id: 2, x: 50, y: 10, time: 0 });
  tap.cancel({ id: 1 });
  assert.equal(tap.up({ id: 2, time: 50 }), null);
});

test("a finger put down again after one was lifted does not make a tap of two", () => {
  const tap = createTwoFingerTap();
  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  tap.down({ id: 2, x: 50, y: 10, time: 0 });
  tap.up({ id: 2, time: 30 });
  tap.down({ id: 3, x: 50, y: 10, time: 60 });
  tap.up({ id: 3, time: 90 });
  assert.equal(tap.up({ id: 1, time: 100 }), null);
});
