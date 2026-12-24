import test from "node:test";
import assert from "node:assert/strict";
import { createTwoFingerTap, TWO_FINGER_TAP_TIME } from "../js/ui/twoFingerRightClick.js";

test("two fingers down and up without moving give the point between them", () => {
  const tap = createTwoFingerTap();
  tap.down({ id: 1, x: 10, y: 10, time: 0 });
  tap.down({ id: 2, x: 50, y: 30, time: 20 });
  assert.equal(tap.up({ id: 1, x: 10, y: 10, time: 100 }), null);
  assert.deepEqual(tap.up({ id: 2, x: 50, y: 30, time: 120 }), { x: 30, y: 20 });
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
