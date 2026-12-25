/** Tests of the city animation rules: slot timing, water cycles, building sprite frames and the renderer API. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  ANIMATION_SLOT_COUNT,
  ANIMATION_STAGGER_TICKS,
  CityRenderer,
  GroundGroup,
  WaterCycle,
  advanceAnimationSlots,
  advanceSpriteFrame,
  animationPlacesFor,
  decodeBuildingTypes,
  nextWaterImage,
  tickAtOrAfter,
} from "../js/render/cityRenderer.js";
import { BUILDING_RECORD_SIZE, BuildingField } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Fresh slot state with every slot last updated at tick zero. */
function freshState() {
  return { lastUpdateTick: new Uint32Array(ANIMATION_SLOT_COUNT), updateDue: new Uint8Array(ANIMATION_SLOT_COUNT) };
}

test("tickAtOrAfter compares plain ticks", () => {
  assert.equal(tickAtOrAfter(10, 10), true);
  assert.equal(tickAtOrAfter(9, 10), false);
  assert.equal(tickAtOrAfter(11, 10), true);
});

test("tickAtOrAfter survives the 32-bit wrap", () => {
  const near = 4294967290;
  assert.equal(tickAtOrAfter(3, near), true, "a tick just past the wrap is after a deadline before it");
  assert.equal(tickAtOrAfter(near, 3), false, "a tick before the wrap is not after a deadline past it");
});

test("slot zero is due every tick and slot n every stagger * n ticks", () => {
  const state = freshState();
  advanceAnimationSlots(state, 1);
  assert.equal(state.updateDue[0], 1);
  assert.equal(state.updateDue[1], 0, "slot 1 waits ANIMATION_STAGGER_TICKS after tick 0");
  advanceAnimationSlots(state, ANIMATION_STAGGER_TICKS);
  assert.equal(state.updateDue[1], 1);
  assert.equal(state.lastUpdateTick[1], ANIMATION_STAGGER_TICKS);
  assert.equal(state.updateDue[2], 0, "slot 2 is due at tick 2 * stagger from zero");
});

test("a due slot records the tick and stops being due until its next deadline", () => {
  const state = freshState();
  advanceAnimationSlots(state, 5);
  advanceAnimationSlots(state, 6);
  assert.equal(state.updateDue[0], 1, "slot 0 is due on every tick");
  assert.equal(state.lastUpdateTick[0], 6);
});

test("nextWaterImage steps shallow water through six frames and wraps", () => {
  const base = 100;
  const frames = [];
  let image = base;
  for (let i = 0; i < 7; i++) {
    frames.push(image);
    image = nextWaterImage(image, base, WaterCycle.shallow);
  }
  assert.deepEqual(frames, [100, 101, 102, 103, 104, 105, 100]);
});

test("nextWaterImage steps deep water by fifteen and wraps by ninety", () => {
  const base = 200;
  let image = base;
  const seen = [];
  for (let i = 0; i < 7; i++) {
    seen.push(image - base);
    image = nextWaterImage(image, base, WaterCycle.deep);
  }
  assert.deepEqual(seen, [0, 15, 30, 45, 60, 75, 0]);
});

test("nextWaterImage leaves images outside the cycle alone", () => {
  assert.equal(nextWaterImage(99, 100, WaterCycle.shallow), 99);
  assert.equal(nextWaterImage(106, 100, WaterCycle.shallow), 106);
});

test("advanceSpriteFrame wraps a plain animation from the last frame to the first", () => {
  const animation = { sprites: 3, canReverse: false };
  assert.equal(advanceSpriteFrame(1, animation, true), 2);
  assert.equal(advanceSpriteFrame(3, animation, true), 1);
});

test("advanceSpriteFrame runs a reversible animation forward, then backward", () => {
  const animation = { sprites: 3, canReverse: true };
  const reverseBit = 128;
  let sprite = 1;
  sprite = advanceSpriteFrame(sprite, animation, true);
  assert.equal(sprite, 2);
  sprite = advanceSpriteFrame(sprite, animation, true);
  assert.equal(sprite, 3);
  sprite = advanceSpriteFrame(sprite, animation, true);
  assert.equal(sprite, 3 | reverseBit, "the last frame turns the animation around");
  sprite = advanceSpriteFrame(sprite, animation, true);
  assert.equal(sprite & 127, 2);
  assert.equal(sprite & reverseBit, reverseBit);
  sprite = advanceSpriteFrame(sprite, animation, true);
  sprite = advanceSpriteFrame(sprite, animation, true);
  assert.equal(sprite, 1, "the first frame turns it forward again");
});

test("advanceSpriteFrame keeps the frame when the speed slot is not due", () => {
  assert.equal(advanceSpriteFrame(2, { sprites: 3, canReverse: false }, false), 2);
  assert.equal(advanceSpriteFrame(130, { sprites: 3, canReverse: true }, false), 2);
});

test("GroundGroup holds the ImageGroups.h numbers of the ground pass", () => {
  assert.equal(GroundGroup.riverbank, 516);
  assert.equal(GroundGroup.clearedLand, 517);
  assert.equal(GroundGroup.deepWater, 558);
  assert.equal(GroundGroup.monumentRock, 743);
});

test("advanceAnimation keeps the public renderer API and needs no loaded grids", () => {
  const renderer = new CityRenderer({ getContext: () => null, width: 0, height: 0 }, { sprites: null });
  assert.equal(typeof renderer.advanceAnimation, "function");
  assert.doesNotThrow(() => renderer.advanceAnimation(1));
  assert.doesNotThrow(() => renderer.advanceAnimation());
  assert.equal(renderer.gatingDirty, true);
  assert.equal(renderer.waterDue, false, "simulation ticks do not step the water");
});

test("advanceFrame steps the water on the millisecond clock, not on the ticks", () => {
  const renderer = new CityRenderer({ getContext: () => null, width: 0, height: 0 }, { sprites: null });
  assert.equal(renderer.advanceFrame(1000), true, "the first frame steps the water");
  assert.equal(renderer.waterDue, true);
  renderer.waterDue = false;
  renderer.advanceFrame(1060);
  assert.equal(renderer.waterDue, false, "sixty milliseconds are not enough");
  renderer.advanceFrame(1061);
  assert.equal(renderer.waterDue, true, "the water steps once more than sixty milliseconds have passed");
});

test("decodeBuildingTypes reads the type field of each building record", () => {
  const stride = BUILDING_RECORD_SIZE;
  const bytes = new Uint8Array(stride * 3);
  const view = new DataView(bytes.buffer);
  view.setInt16(stride + BuildingField.buildingType.offset, BuildingType.GoldMine, true);
  view.setInt16(2 * stride + BuildingField.buildingType.offset, BuildingType.Booth, true);
  const types = decodeBuildingTypes({ data: bytes });
  assert.equal(types[0], 0);
  assert.equal(types[1], BuildingType.GoldMine);
  assert.equal(types[2], BuildingType.Booth);
  assert.equal(types[3], 0);
});

test("decodeBuildingTypes yields zeros when the save lacks the section", () => {
  assert.equal(decodeBuildingTypes(undefined).every((type) => type === 0), true);
});

test("animationPlacesFor lists the group sprites of each animated building type", () => {
  assert.deepEqual(animationPlacesFor(BuildingType.GoldMine, 1, null), [{ group: 625, dx: 54, dy: 15 }]);
  assert.equal(animationPlacesFor(BuildingType.GraniteQuarry, 1, null).length, 2);
  assert.deepEqual(animationPlacesFor(BuildingType.Booth, 1, null), [{ group: 584, dx: 29, dy: 14 }]);
  assert.deepEqual(animationPlacesFor(BuildingType.Bandstand, 7, 7), [{ group: 586, dx: 52, dy: -3 }]);
  assert.deepEqual(animationPlacesFor(BuildingType.Bandstand, 8, 7), [{ group: 587, dx: 20, dy: 0 }]);
  assert.deepEqual(animationPlacesFor(BuildingType.BuildingNone, 1, null), []);
});
