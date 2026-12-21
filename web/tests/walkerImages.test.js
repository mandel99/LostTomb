/** Tests of the walker image groups and the image offset of a walker (sim/walkerImages.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  WALKER_ANIMATION_FRAMES,
  WALKER_DIRECTION_COUNT,
  WalkerImageGroup,
  WalkerTypeNumber,
  walkerImage,
  walkerImageFacing,
  walkerImageGroups,
} from "../js/sim/walkerImages.js";

/**
 * Builds a walker record with only the fields the image formula reads.
 * @param {Object} fields walker fields to set
 * @returns {Object} walker record
 */
function walker(fields) {
  return { type: WalkerTypeNumber.teacher, direction: 0, previousDirection: 0, animationFrame: 0, ...fields };
}

test("every verified walker type has a group with twelve frames and eight facings", () => {
  for (const entry of Object.values(walkerImageGroups)) {
    assert.equal(entry.frames, WALKER_ANIMATION_FRAMES);
    assert.equal(entry.directions, WALKER_DIRECTION_COUNT);
  }
  assert.equal(walkerImageGroups[WalkerTypeNumber.teacher].group, WalkerImageGroup.teacherWalk);
  assert.equal(walkerImageGroups[WalkerTypeNumber.missionary].group, WalkerImageGroup.laborSeekerWalk);
});

test("the image offset is frame times eight plus the facing", () => {
  assert.deepEqual(walkerImage(walker({ direction: 2, animationFrame: 3 })), {
    group: WalkerImageGroup.teacherWalk,
    offset: 3 * WALKER_DIRECTION_COUNT + 2,
  });
});

test("the animation frame wraps at the frame count", () => {
  const wrapped = walkerImage(walker({ animationFrame: WALKER_ANIMATION_FRAMES }));
  assert.equal(wrapped.offset, 0);
});

test("the facing is taken relative to the city orientation", () => {
  assert.equal(walkerImageFacing(2, 1), 1);
  assert.equal(walkerImageFacing(0, 2), 6);
  assert.equal(walkerImage(walker({ direction: 0 }), { orientation: 2 }).offset, 6);
});

test("an invalid direction falls back to the previous direction, then to the top", () => {
  assert.equal(walkerImage(walker({ direction: 9, previousDirection: 4 })).offset, 4);
  assert.equal(walkerImage(walker({ direction: 9, previousDirection: 9 })).offset, 0);
});

test("a type without a verified group has no image", () => {
  assert.equal(walkerImage(walker({ type: 6 })), null);
});

test("migrants walk their native groups and show a corpse group while dying", () => {
  assert.deepEqual(walkerImage(walker({ type: 1, animationFrame: 2, direction: 3 })), { group: 53, offset: 19 });
  assert.deepEqual(walkerImage(walker({ type: 2, animationFrame: 0, direction: 1 })), { group: 41, offset: 1 });
  assert.deepEqual(walkerImage(walker({ type: 3, animationFrame: 0, direction: 0 })), { group: 51, offset: 0 });
  assert.deepEqual(walkerImage(walker({ type: 1, actionState: 4, waitTicks: 8 })), { group: 54, offset: 4 });
});
