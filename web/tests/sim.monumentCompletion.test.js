// Tests for the monument completion check (js/sim/monumentCompletion.js): one message per call, the shown flags, the
// obelisk, sphinx, pyramid and royal tomb rules of MonumentCheckCompletionLive.
import { test } from "node:test";
import assert from "node:assert/strict";
import { checkMonumentCompletion, royalTombPercent, MonumentCompletionPhrase } from "../js/sim/monumentCompletion.js";
import { createMessageQueue, MessageId } from "../js/sim/cityMessages.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { ROYAL_TOMB_PART_COUNTS } from "../js/sim/royalTombProgress.js";

/** Builds a minimal state with a message queue and the given building records. */
function makeState(records) {
  const buildings = [];
  for (const [id, record] of Object.entries(records)) buildings[Number(id)] = { state: BuildingState.InUse, subtype: 0, ...record };
  return { buildings, city: { sphinxStage: 0, sphinxCompletionShown: 0 }, cityMessages: createMessageQueue(), pyramidStyle: 4, eventPopup: 0 };
}

test("a finished obelisk posts its message once", () => {
  const state = makeState({ 2: { buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 100 } });
  assert.equal(checkMonumentCompletion(state), true);
  const record = state.cityMessages.records.find((r) => r.type === MessageId.MonumentComplete);
  assert.deepEqual(record.phrases.slice(0, 2), [MonumentCompletionPhrase.obelisk, MonumentCompletionPhrase.obelisk - 1]);
  // The third phrase is missing; the twelve slots after it hold zeros, as in the original's saved games.
  assert.deepEqual(record.phrases.slice(2), [-1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
  assert.equal(state.eventPopup, 1);
  assert.equal(state.buildings[2].pyramidCompletionShown, 1);
  assert.equal(checkMonumentCompletion(state), false);
});

test("an unfinished obelisk posts nothing", () => {
  const state = makeState({ 2: { buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 40 } });
  assert.equal(checkMonumentCompletion(state), false);
  assert.equal(state.eventPopup, 0);
});

test("the sphinx announces at stage sixteen through the city flag", () => {
  const state = makeState({ 3: { buildingType: BuildingType.Sphinx } });
  state.city.sphinxStage = 15;
  assert.equal(checkMonumentCompletion(state), false);
  state.city.sphinxStage = 16;
  assert.equal(checkMonumentCompletion(state), true);
  assert.equal(state.city.sphinxCompletionShown, 1);
  assert.equal(checkMonumentCompletion(state), false);
});

test("only one monument is announced per call, in building order", () => {
  const state = makeState({
    2: { buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 100 },
    3: { buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 100 },
  });
  assert.equal(checkMonumentCompletion(state), true);
  assert.equal(state.buildings[3].pyramidCompletionShown, undefined);
  assert.equal(checkMonumentCompletion(state), true);
  assert.equal(state.buildings[3].pyramidCompletionShown, 1);
});

test("a pyramid with no blocks left announces with the phrase of its style and skips its parts", () => {
  const state = makeState({ 1: { buildingType: BuildingType.Pyramid, monumentRemainingBlocks: 0, pyramidSizeVariant: 0 } });
  state.grids = null;
  state.pyramidStyle = 3;
  state.buildings[1].pyramidSizeVariant = 0;
  assert.equal(checkMonumentCompletion(state), true);
  const record = state.cityMessages.records.find((r) => r.type === MessageId.MonumentComplete);
  assert.equal(record.phrases[0], MonumentCompletionPhrase.pyramidByStyle[2]);
});

test("a pyramid with blocks left posts nothing", () => {
  const state = makeState({ 1: { buildingType: BuildingType.Pyramid, monumentRemainingBlocks: 5, pyramidSizeVariant: 0 } });
  assert.equal(checkMonumentCompletion(state), false);
});

test("royal tomb percent counts the stages of the first parts", () => {
  const buildings = [];
  for (let i = 0; i < 40; i += 1) buildings[i] = { subtype: i, royalTombProgress: 0 };
  assert.equal(royalTombPercent(buildings, 0, 0), 0);
  for (let i = 0; i < 9; i += 1) buildings[i].royalTombProgress = 2;
  assert.equal(royalTombPercent(buildings, 0, 0), 50);
  for (let i = 0; i < 9; i += 1) buildings[i].royalTombProgress = 4;
  assert.equal(royalTombPercent(buildings, 0, 0), 100);
});

test("a small royal tomb needs a serial of at least minus one and posts once", () => {
  const records = {};
  const count = ROYAL_TOMB_PART_COUNTS[BuildingType.SmallRoyalTomb];
  for (let i = 0; i < count; i += 1) {
    records[1 + i] = { buildingType: BuildingType.SmallRoyalTomb, subtype: i, royalTombProgress: 4, serialNumber: -5 };
  }
  const state = makeState(records);
  let refreshed = 0;
  state.surfaceRefresh = () => { refreshed += 1; };
  assert.equal(checkMonumentCompletion(state), false);
  state.buildings[1].serialNumber = -1;
  assert.equal(checkMonumentCompletion(state), true);
  assert.equal(refreshed, 1);
  assert.equal(state.buildings[1].royalTombCompletionShown, 1);
  assert.equal(checkMonumentCompletion(state), false);
});
