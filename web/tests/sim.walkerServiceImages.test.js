// Tests for the dying and walking images of the service roamers (native WalkerServiceAction corpse and walk groups).
import { test } from "node:test";
import assert from "node:assert/strict";
import { walkerImage } from "../js/sim/walkerImages.js";
import { setRoamerImage, ServiceRoamerType } from "../js/sim/walkerTypes/serviceRoamers.js";

/** Action state of a dying walker (WalkerActionDying). */
const DYING = 4;

test("a dying labor seeker draws its corpse group 246 with the corpse frame of its wait", () => {
  const walker = { type: ServiceRoamerType.laborSeeker, actionState: DYING, waitTicks: 10, animationFrame: 0, direction: 0 };
  assert.deepEqual(walkerImage(walker), { group: 246, offset: 4 });
});

test("the corpse frame index wraps at sixty-four steps like the native table", () => {
  const walker = { type: ServiceRoamerType.teacher, actionState: DYING, waitTicks: 130, animationFrame: 0, direction: 0 };
  assert.deepEqual(walkerImage(walker), { group: 97, offset: 1 });
});

test("each service roamer type has its own corpse group", () => {
  const expected = { 5: 246, 29: 97, 30: 241, 31: 222, 32: 111, 33: 220, 34: 235, 64: 246 };
  for (const [type, group] of Object.entries(expected)) {
    const walker = { type: Number(type), actionState: DYING, waitTicks: 0, animationFrame: 0, direction: 0 };
    assert.equal(walkerImage(walker).group, group, `type ${type}`);
  }
});

test("a walking teacher draws group 96 at the frame times eight plus facing", () => {
  const walker = { type: ServiceRoamerType.teacher, actionState: 1, waitTicks: 0, animationFrame: 3, direction: 2, previousDirection: 2 };
  assert.deepEqual(walkerImage(walker), { group: 96, offset: 3 * 8 + 2 });
});

test("a dying water carrier takes the corpse frame with the mask of the native table", () => {
  const walker = { type: ServiceRoamerType.waterCarrier, actionState: DYING, waitTicks: 130, animationFrame: 0, direction: 0 };
  setRoamerImage({ orientation: 0 }, walker, 98, 99);
  assert.equal(walker.imageGroup, 99);
  assert.equal(walker.imageOffset, 1);
});
