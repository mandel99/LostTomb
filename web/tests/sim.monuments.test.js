// Tests for the monument sites (js/sim/monuments.js): stone delivery, one completion per tick and the speedup flag.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MonumentKind, createMonumentSite, deliverStone, monumentIsReady, stepMonuments, stepPyramids,
} from "../js/sim/monuments.js";

test("stone delivery is capped at the amount still needed", () => {
  const site = createMonumentSite(7, MonumentKind.obelisk, 10);
  assert.equal(deliverStone(site, 6), 6);
  assert.equal(deliverStone(site, 9), 4);
  assert.equal(deliverStone(site, 1), 0);
  assert.equal(monumentIsReady(site), true);
});

test("a site with no positive stone need is rejected", () => {
  assert.throws(() => createMonumentSite(1, MonumentKind.mastaba, 0), RangeError);
});

test("stepMonuments completes at most one ready site per tick", () => {
  const state = {
    monumentSites: [
      { ...createMonumentSite(3, MonumentKind.pyramid, 2), stoneDelivered: 2 },
      { ...createMonumentSite(4, MonumentKind.sphinx, 1), stoneDelivered: 1 },
    ],
  };
  const first = stepMonuments(state);
  assert.equal(first.buildingId, 3);
  assert.equal(stepMonuments(state).buildingId, 4);
  assert.equal(stepMonuments(state), null);
  assert.deepEqual(state.completedMonuments, [3, 4]);
});

test("stepMonuments ignores sites still missing stone", () => {
  const state = { monumentSites: [createMonumentSite(5, MonumentKind.sunTemple, 4)] };
  assert.equal(stepMonuments(state), null);
  assert.equal(state.completedMonuments, undefined);
});

test("stepPyramids sets the speedup flag while the countdown is positive", () => {
  const state = { pyramidSpeedupCountdown: 3 };
  assert.equal(stepPyramids(state), true);
  state.pyramidSpeedupCountdown = 0;
  assert.equal(stepPyramids(state), false);
  assert.equal(state.pyramidSpeedupActive, false);
});
