// Tests for the new-items animation of the sidebar build buttons (js/ui/city/cityChrome.js stepButtonAnimation,
// native ImageButtonsDraw) and for the values the chrome follows every frame (undoFollower, chromeKey).
import { test } from "node:test";
import assert from "node:assert/strict";
import { chromeKey, stepButtonAnimation, undoFollower } from "../js/ui/city/cityChrome.js";

test("a new-items animation shows the pointer picture for 16 frames, then the button's own for 16, and repeats", () => {
  let animation = 1;
  const variants = [];
  for (let frame = 0; frame < 48; frame++) {
    const next = stepButtonAnimation(animation);
    variants.push(next.variant);
    animation = next.animation;
  }
  assert.deepEqual(variants.slice(0, 16), new Array(16).fill(2));
  assert.deepEqual(variants.slice(16, 32), new Array(16).fill(1));
  assert.deepEqual(variants.slice(32, 48), new Array(16).fill(2));
  // The byte never returns to zero by itself: only a click ends the animation.
  assert.notEqual(animation, 0);
});

test("the undo button follows the undo state of every frame and is switched only when the state changes", () => {
  let armed = false;
  const switched = [];
  const follow = undoFollower(() => armed, { setEnabled: (on) => switched.push(on) });
  // The first frame shows the state, whatever it is.
  follow();
  follow();
  assert.deepEqual(switched, [false]);
  // The lifecycle arms the undo of a demolition during a tick: the button lights up in the next frame.
  armed = true;
  follow();
  follow();
  assert.deepEqual(switched, [false, true]);
  // The undo ticks run out, or the undo is used: the button goes dark.
  armed = false;
  follow();
  assert.deepEqual(switched, [false, true, false]);
});

test("the undo follower takes a missing state as no undo and works without a button", () => {
  const switched = [];
  const follow = undoFollower(() => undefined, { setEnabled: (on) => switched.push(on) });
  follow();
  assert.deepEqual(switched, [false]);
  assert.doesNotThrow(() => undoFollower(() => true, undefined)());
});

/** Getters of a city for chromeKey, with the given values over the defaults. */
function cityOf(values = {}) {
  const v = { funds: 500, population: 120, month: 3, year: -2600, messages: 2, problems: 0, custom: false, undo: false,
    hint: 17, status: null, ...values };
  return {
    funds: () => v.funds, population: () => v.population, date: () => ({ month: v.month, year: v.year }),
    messages: () => v.messages, problems: () => v.problems, customScenario: () => v.custom, canUndo: () => v.undo,
    hint: () => v.hint, missionStatus: () => v.status,
  };
}

test("the chrome key is the same for the same city and changes with every value the chrome shows", () => {
  const base = chromeKey(cityOf(), true);
  assert.equal(chromeKey(cityOf(), true), base);
  const changes = [{ funds: 499 }, { population: 122 }, { month: 4 }, { year: -2599 }, { messages: 3 }, { problems: 1 },
    { custom: true }, { undo: true }, { hint: 18 }, { hint: null }, { status: { entry: 2 } }, { status: { entry: 4, months: 7 } }];
  for (const change of changes) assert.notEqual(chromeKey(cityOf(change), true), base, JSON.stringify(change));
  // The months of a deadline count down: the status line is drawn again.
  assert.notEqual(chromeKey(cityOf({ status: { entry: 4, months: 7 } }), true), chromeKey(cityOf({ status: { entry: 4, months: 6 } }), true));
  // Another window over the city view, or its closing, also draws the chrome again.
  assert.notEqual(chromeKey(cityOf(), false), base);
});

test("the chrome key works with the getters a city may leave out", () => {
  const city = { funds: () => 0, population: () => 0, date: () => ({ month: 0, year: 0 }) };
  assert.equal(chromeKey(city, true), chromeKey(city, true));
});
