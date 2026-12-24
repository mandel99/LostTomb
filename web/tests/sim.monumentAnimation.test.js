// Tests for the monument work-spot animation (js/sim/monumentAnimation.js): start, frame steps, transitions, walker
// unbinding, draw info and the group dispatch.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MonumentSpotMode, MONUMENT_ANIM_VIEWS, createMonumentSpot, monumentSpotStart, monumentSpotAnimate,
  monumentSpotDrawInfo, animateMonumentGroups,
} from "../js/sim/monumentAnimation.js";
import { createCrtRandom } from "../js/sim/random.js";
import { resetMonumentSpots } from "../js/sim/monumentStageWork.js";

const VIEW_COUNT = MONUMENT_ANIM_VIEWS;

/** Five transition entries of a row: the header, then the choices (padded with sequence -1). */
function row(header, reverse, choices) {
  const entries = [{ sequence: header, reverse }];
  for (let index = 0; index < 4; index++) {
    entries.push(choices[index] ? { sequence: choices[index].sequence, reverse: choices[index].reverse ?? 0 }
      : { sequence: -1, reverse: 0 });
  }
  return entries;
}

/** A script with two sequences: sequence 0 moves from position 0 to 1 over three frames, sequence 1 stays. */
function testScript() {
  const positions = [];
  for (let view = 0; view < VIEW_COUNT; view++) positions.push({ x: 0, y: 0 });
  for (let view = 0; view < VIEW_COUNT; view++) positions.push({ x: 10, y: 4 });
  const flat = [1, 1, 1, 1];
  return {
    positions,
    images: [{ imageGroup: 0, imageOffset: 0, frames: 3, frameStep: 1 }],
    sequences: [
      { positionFrom: 0, positionTo: 1, images: 0, lastFrame: 2, imageAdd: [0, 0, 0, 0], imageAddReverse: [0, 0, 0, 0] },
      { positionFrom: 0, positionTo: 0, images: 0, lastFrame: 1, imageAdd: flat, imageAddReverse: flat },
    ],
    transitions: [
      row(-1, 0, [{ sequence: 0 }]),
      row(0, 0, [{ sequence: 1 }]),
    ],
    xOffset: 0,
    yOffset: 0,
  };
}

test("a started spot plays the start sequence and idles with no transition", () => {
  const scripts = [testScript()];
  const random = createCrtRandom(1);
  const spot = createMonumentSpot(0);
  monumentSpotStart(spot, MonumentSpotMode.transition, scripts, random);
  assert.equal(spot.sequence, 0);
  assert.equal(spot.frame, 0);
  for (let tick = 0; tick < 2; tick++) monumentSpotAnimate(spot, scripts, [], random);
  assert.equal(spot.frame, 2);
  monumentSpotAnimate(spot, scripts, [], random);
  assert.equal(spot.sequence, 1, "the end of sequence 0 moves to sequence 1 through the transition row");
  assert.equal(spot.frame, 0);
  monumentSpotAnimate(spot, scripts, [], random);
  monumentSpotAnimate(spot, scripts, [], random);
  assert.equal(spot.mode, MonumentSpotMode.idle, "sequence 1 has no transition row and goes idle");
  assert.equal(spot.sequence, 0, "the idle restart picks the start row again, as MonumentSpotStart does");
});

test("a held spot does not advance and a once spot stops at its last frame", () => {
  const scripts = [testScript()];
  const random = createCrtRandom(1);
  const held = createMonumentSpot(0);
  monumentSpotStart(held, MonumentSpotMode.hold, scripts, random);
  monumentSpotAnimate(held, scripts, [], random);
  assert.equal(held.frame, 0);
  const once = createMonumentSpot(0);
  monumentSpotStart(once, MonumentSpotMode.once, scripts, random);
  for (let tick = 0; tick < 4; tick++) monumentSpotAnimate(once, scripts, [], random);
  assert.equal(once.sequence, 0, "a once spot never takes a transition");
  assert.equal(once.frame, 2, "a once spot holds its last frame");
});

test("a walker-bound spot goes idle when the walker's action changes", () => {
  const scripts = [testScript()];
  const random = createCrtRandom(1);
  const spot = createMonumentSpot(0);
  monumentSpotStart(spot, MonumentSpotMode.transition, scripts, random);
  spot.walkerId = 3;
  spot.walkerAction = 5;
  monumentSpotAnimate(spot, scripts, [undefined, undefined, undefined, { actionState: 6 }], random);
  assert.equal(spot.walkerId, 0);
  assert.equal(spot.walkerAction, 0);
  assert.equal(spot.mode, MonumentSpotMode.idle);
});

test("draw info interpolates the position and picks the frame image", () => {
  const scripts = [testScript()];
  const context = {
    scripts,
    groups: [{ firstImage: 10 }],
    images: Array.from({ length: 20 }, () => ({ spriteOffsetX: 0, spriteOffsetY: 0 })),
    mapOrientation: 0,
  };
  const spot = createMonumentSpot(0);
  spot.sequence = 0;
  spot.mode = MonumentSpotMode.transition;
  spot.frame = 1;
  const info = monumentSpotDrawInfo(context, spot, 0);
  assert.deepEqual(info, { x: 5, y: 2, image: 11 });
  spot.mode = MonumentSpotMode.idle;
  assert.deepEqual(monumentSpotDrawInfo(context, spot, 0), { x: 0, y: 0, image: 0 });
});

test("the dispatch animates each group and an unfinished obelisk", () => {
  const scripts = [testScript()];
  const random = createCrtRandom(1);
  const spotOf = () => {
    const spot = createMonumentSpot(0);
    spot.sequence = 0;
    spot.mode = MonumentSpotMode.once;
    return spot;
  };
  const small = Array.from({ length: 10 }, () => ({ spot: spotOf() }));
  const registry = {
    sphinx: [], sunTemple: [], library: [], abuSimbel: [], caesareum: [], lighthouse: [],
    royalTomb: [],
    obelisks: { findIncomplete: () => 5, buildingTypeOf: () => 207, smallType: 207, small, large: [] },
  };
  animateMonumentGroups(registry, scripts, [], random);
  assert.equal(small[0].spot.frame, 1, "the first small obelisk spot advances one frame");
  assert.equal(small[9].spot.frame, 1);
  const none = { ...registry, obelisks: { ...registry.obelisks, findIncomplete: () => 0 } };
  animateMonumentGroups(none, scripts, [], random);
  assert.equal(small[0].spot.frame, 1, "no unfinished obelisk leaves the spots alone");
});

test("a start sets the first frame, the last one for a reversed sequence", () => {
  const forward = { ...createMonumentSpot(0), frame: 9 };
  monumentSpotStart(forward, MonumentSpotMode.transition, [testScript()], createCrtRandom(1));
  assert.equal(forward.frame, 0, "a frame of an earlier sequence does not remain");
  const script = { ...testScript(), transitions: [row(-1, 0, [{ sequence: 0, reverse: 1 }])] };
  const backward = createMonumentSpot(0);
  monumentSpotStart(backward, MonumentSpotMode.transition, [script], createCrtRandom(1));
  assert.equal(backward.frame, 2, "a reversed sequence starts at its last frame");
});

test("the royal tomb reset starts its spots in group order", () => {
  const choices = [0, 1, 0, 1].map((sequence) => ({ sequence }));
  const scripts = [{ ...testScript(), transitions: [row(-1, 0, choices)] }];
  const bindings = Array.from({ length: 6 }, () => ({ spot: createMonumentSpot(0), initialWorkRemaining: 100 }));
  const grouped = [bindings.slice(3, 6), bindings.slice(0, 3)];
  const state = { crtRandom: createCrtRandom(7), monumentAnimation: { scripts, royalTomb: grouped, royalTombBindings: bindings } };
  resetMonumentSpots(state, "royalTombBindings");
  const random = createCrtRandom(7);
  for (const binding of grouped.flat()) {
    const expected = createMonumentSpot(0);
    monumentSpotStart(expected, MonumentSpotMode.idle, scripts, random);
    assert.equal(binding.spot.sequence, expected.sequence);
    assert.equal(binding.spot.workRemaining, 100);
  }
});
