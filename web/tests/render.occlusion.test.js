/** Tests of the tall things that occlude the clear tiles below them (render/occlusion.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { tileOccludes } from "../js/render/occlusion.js";
import { BuildingType } from "../js/sim/buildMenu.js";

test("only worked pyramid parts with a low first ramp occlude", () => {
  const part = { buildingType: BuildingType.Pyramid, pyramidWorkColumn: 2, pyramidWorkerImage: 5, pyramidRamp1Height: 3 };
  const state = { buildings: [null, part] };
  assert.equal(tileOccludes(state, [1, 0], 0), true);
  assert.equal(tileOccludes(state, [1, 0], 1), false);
  part.pyramidRamp1Height = 4;
  assert.equal(tileOccludes(state, [1, 0], 0), false);
  Object.assign(part, { pyramidRamp1Height: 0, pyramidWorkerImage: 0, originX: 5 });
  assert.equal(tileOccludes(state, [1, 0], 0), false);
});

test("chariots occlude and ghosts do not", () => {
  const tile = 300;
  const chariot = { state: 1, type: 50, isGhost: 0, gridOffset: tile };
  const state = { buildings: [], walkers: [null, chariot], grids: { terrain: new Uint32Array(228 * 228) } };
  assert.equal(tileOccludes(state, [], tile), true);
  chariot.isGhost = 1;
  assert.equal(tileOccludes(state, [], tile), false);
});
