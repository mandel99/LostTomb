// Tests for the guild builder images (js/sim/builderImages.js): corpse, walk, work, carry and the waiting animation.
import { test } from "node:test";
import assert from "node:assert/strict";
import { refreshBuilderImage, BuilderKind } from "../js/sim/builderImages.js";
import { BuilderImageGroup, MIGRANT_CORPSE_OFFSETS } from "../js/sim/walkerImages.js";
import { CarpenterAction, BricklayerAction, StonemasonAction } from "../js/sim/pyramidWorkerSelection.js";

/** Action state of a dying walker. */
const DYING = 4;
/** Facings per animation frame. */
const FACINGS = 8;

/**
 * Builds a builder record.
 * @param {Object} fields fields that differ from the default walking builder
 * @returns {Object} walker record
 */
function builder(fields = {}) {
  return { id: 1, direction: 2, animationFrame: 3, waitTicks: 0, actionState: 8, ...fields };
}

test("a dying builder draws its corpse group by the wait step", () => {
  const walker = builder({ actionState: DYING, waitTicks: 8 });
  refreshBuilderImage({ orientation: 0 }, walker, BuilderKind.stonemason, false);
  assert.equal(walker.imageGroup, BuilderImageGroup.stonemason.corpse);
  assert.equal(walker.imageOffset, MIGRANT_CORPSE_OFFSETS[4]);
});

test("a walking builder draws its walk group by frame and facing relative to the orientation", () => {
  const walker = builder({ direction: 1 });
  refreshBuilderImage({ orientation: 2 }, walker, BuilderKind.bricklayer, false);
  assert.equal(walker.imageGroup, BuilderImageGroup.bricklayer.walk);
  assert.equal(walker.imageOffset, 3 * FACINGS + 7);
});

test("a working carpenter draws every second frame of its work group", () => {
  const walker = builder({ actionState: CarpenterAction.working, animationFrame: 5 });
  refreshBuilderImage({}, walker, BuilderKind.carpenter, false);
  assert.equal(walker.imageGroup, BuilderImageGroup.carpenter.work);
  assert.equal(walker.imageOffset, 2 * FACINGS + 2);
});

test("a stone mason that started the work phase carries a block, otherwise it works and wraps at seven frames", () => {
  const carrying = builder({ actionState: StonemasonAction.working, waitTicks: 10 });
  refreshBuilderImage({}, carrying, BuilderKind.stonemason, true);
  assert.equal(carrying.imageGroup, BuilderImageGroup.stonemason.carry);
  assert.equal(carrying.imageOffset, 3 * FACINGS + 2);
  const working = builder({ actionState: StonemasonAction.working, animationFrame: 9 });
  refreshBuilderImage({}, working, BuilderKind.stonemason, false);
  assert.equal(working.animationFrame, 0);
  assert.equal(working.imageGroup, BuilderImageGroup.stonemason.work);
  assert.equal(working.imageOffset, 2);
});

test("a bricklayer's work frame follows the wait ticks modulo 23, its carry frame wraps at nine", () => {
  const working = builder({ actionState: BricklayerAction.working, waitTicks: 25 });
  refreshBuilderImage({}, working, BuilderKind.bricklayer, false);
  assert.equal(working.imageGroup, BuilderImageGroup.bricklayer.work);
  assert.equal(working.imageOffset, 2 * FACINGS + 2);
  const carrying = builder({ actionState: BricklayerAction.working, waitTicks: 5, animationFrame: 10 });
  refreshBuilderImage({}, carrying, BuilderKind.bricklayer, true);
  assert.equal(carrying.animationFrame, 0);
  assert.equal(carrying.imageGroup, BuilderImageGroup.bricklayer.carry);
  assert.equal(carrying.imageOffset, 2);
});

test("a waiting stone mason steps through the carry poses", () => {
  const walker = builder({ id: 1, actionState: StonemasonAction.waiting, waitTicks: 0 });
  refreshBuilderImage({}, walker, BuilderKind.stonemason, false);
  assert.equal(walker.imageGroup, BuilderImageGroup.stonemason.carry);
  assert.equal(walker.imageOffset, 1 * FACINGS + 2);
});

test("the idle step of the third waiting phase leaves the image unchanged, the turn step redraws the facing", () => {
  const idle = builder({ id: 0, actionState: StonemasonAction.waiting, waitTicks: 48, imageGroup: 9999, imageOffset: 77 });
  refreshBuilderImage({}, idle, BuilderKind.stonemason, false);
  assert.equal(idle.imageGroup, 9999);
  assert.equal(idle.imageOffset, 77);
  const turn = builder({ id: 0, actionState: StonemasonAction.waiting, waitTicks: 56 });
  refreshBuilderImage({ crtSeed: 1 }, turn, BuilderKind.stonemason, false);
  assert.equal(turn.imageGroup, BuilderImageGroup.stonemason.carry);
  assert.equal(turn.imageOffset, 2);
  assert.ok([1, 2, 3].includes(turn.direction));
});
