import test from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { boatAnimationSprite, hasBoatAnimation } from "../js/render/boatAnimations.js";

/** Group lookup that gives every group a first image of group * 100. */
const first = (group) => group * 100;

test("the boat animation branches cover water lift, dock, shipwright and fishing wharf", () => {
  assert.equal(hasBoatAnimation(BuildingType.Dock), true);
  assert.equal(hasBoatAnimation(BuildingType.Bazaar), false);
});

test("a water lift draws its view group at the native offset", () => {
  const sprite = boatAnimationSprite({ type: BuildingType.WaterLift, image: 54700 + 2, frame: 3, boatWalkerId: 0, first, walkers: [] });
  assert.deepEqual(sprite, { image: 58000 - 1 + 3, dx: 12 - 8 + 58, dy: 15 });
});

test("a dock with a docked ship uses the docked group and caps the frame", () => {
  const walkers = [null, { actionState: 10 }];
  const sprite = boatAnimationSprite({ type: BuildingType.Dock, image: 54600 + 1, frame: 30, boatWalkerId: 1, first, walkers });
  assert.equal(sprite.image, 63300 + 0 - 4 + 20 * 4);
  assert.equal(sprite.dx, 123);
});

test("a shipwright with a fishing boat order draws the fishing group", () => {
  const sprite = boatAnimationSprite({ type: BuildingType.Shipwright, image: 52300 + 1, frame: 2, boatWalkerId: 4096 + 25, first, walkers: [] });
  assert.deepEqual(sprite, { image: 63100 - 1 + 2, dx: 85, dy: 20 });
});

test("a fishing wharf with an unloading boat shifts to the boat group", () => {
  const walkers = [null, { actionState: 12 }];
  const sprite = boatAnimationSprite({ type: BuildingType.FishingWharf, image: 51500 + 1, frame: 2, boatWalkerId: 1, first, walkers });
  assert.equal(sprite.image, 62300 + 8 - 4 + 0);
  assert.deepEqual([sprite.dx, sprite.dy], [78, 7]);
});
