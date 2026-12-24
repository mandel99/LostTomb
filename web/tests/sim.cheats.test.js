// Tests for the cheat codes (js/sim/cheats.js) and their switches (js/sim/cheatSession.js).
import { test, beforeEach } from "node:test";
import assert from "node:assert/strict";
import { CHEATS, debugGodKey, findCheat, submitCheat } from "../js/sim/cheats.js";
import { cheatSession, debugRequested } from "../js/sim/cheatSession.js";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { hippoTick, HIPPO_TYPE } from "../js/sim/walkerTypes/predators.js";
import { unlockCampaign } from "../js/sim/campaign.js";
import { updateRoadNetworks } from "../js/sim/roadNetworks.js";
import { DebugGridMode, debugGridValue, freeRouteSlots } from "../js/render/debugOverlay.js";

/** Cells of the city grids. */
const CELLS = 228 * 228;

/**
 * City state with empty grids for the cheats.
 * @returns {Object} city state
 */
function makeState() {
  return {
    cityMessages: createMessageQueue(),
    messageOptions: 0,
    year: 1200,
    month: 3,
    mapOrigin: 0,
    rng: createRandomGenerator(5, 9),
    crtSeed: 1,
    city: { treasury: 100, cityScoreBase: 0 },
    walkers: Array.from({ length: 60 }, (_, id) => ({ id, state: 0 })),
    formations: Array.from({ length: 50 }, () => ({ state: 0, herdKind: 0 })),
    buildings: [{ state: 0 }],
    scenarioMetadata: null,
    grids: {
      terrain: new Uint32Array(CELLS), buildingIds: new Int16Array(CELLS), images: new Uint32Array(CELLS),
      serviceVisits: new Uint32Array(CELLS), heat: new Int16Array(CELLS),
    },
  };
}

beforeEach(() => {
  Object.assign(cheatSession, { enabled: true, debug: false, text: "", sideShow: false, allowAll: false, debugGod: 0, debugUnused: 0, debugEffect: 0, debugGrid: 0 });
});

test("a code is found by its exact text, only while the cheats are on, and debug codes only with the debug switch", () => {
  assert.equal(CHEATS.length, 34);
  assert.equal(findCheat("Treasure Chest"), 1);
  assert.equal(findCheat("treasure chest"), -1);
  assert.equal(findCheat("mockattack1"), -1);
  cheatSession.debug = true;
  assert.equal(findCheat("mockattack1"), 4);
  cheatSession.enabled = false;
  assert.equal(findCheat("Treasure Chest"), -1);
});

test("the treasure adds money below its limit and every run code raises the score base", () => {
  const state = makeState();
  assert.equal(submitCheat(state, "Treasure Chest", { x: 0, y: 0 }), true);
  assert.equal(state.city.treasury, 1100);
  assert.equal(state.city.cityScoreBase, 1001);
  state.city.treasury = 15000;
  submitCheat(state, "Treasure Chest", { x: 0, y: 0 });
  assert.equal(state.city.treasury, 15000);
  assert.equal(state.city.cityScoreBase, 1002);
  assert.equal(submitCheat(state, "nothing", { x: 0, y: 0 }), false);
});

test("the tomb code wins the mission as a cheat", () => {
  const state = makeState();
  submitCheat(state, "Pharaohs Tomb", { x: 0, y: 0 });
  assert.equal(state.forceWin, true);
  assert.equal(state.victoryCheated, 1);
});

test("the hippo code creates one herd of eight hippos around the pointer", () => {
  const state = makeState();
  submitCheat(state, "Hippo Stomp", { x: 100, y: 90 });
  const hippos = state.walkers.filter((walker) => walker.state !== 0 && walker.type === HIPPO_TYPE);
  assert.equal(hippos.length, 8);
  const herd = hippos[0].formationIndex;
  assert.ok(herd >= 10);
  assert.equal(state.formations[herd].maximumWalkers, 8);
  assert.deepEqual(hippos.map((walker) => walker.indexInFormation), [0, 1, 2, 3, 4, 5, 6, 7]);
  assert.ok(hippos.every((walker) => Math.abs(walker.x - 100) <= 1 && Math.abs(walker.y - 90) <= 1));
});

test("the hippo search reads the pointer row without the stride and stops at the first tile that is not allowed", () => {
  const state = makeState();
  // The tile of the third offset (one column right) of the row-less pointer index 100 + 90 is rock.
  state.grids.terrain[100 + 90 + 1] = 2;
  // The tile at the real pointer position is rock too; the search never reads it.
  state.grids.terrain[90 * 228 + 100] = 2;
  submitCheat(state, "Hippo Stomp", { x: 100, y: 90 });
  const hippos = state.walkers.filter((walker) => walker.state !== 0 && walker.type === HIPPO_TYPE);
  // Every hippo stands on the offset after the rock: one row down.
  assert.deepEqual(hippos.map((walker) => [walker.x, walker.y]), Array.from({ length: 8 }, () => [100, 91]));
});

test("the free route slot count reads the entries 1 to 999 of the route walker table", () => {
  const owners = new Int16Array(1001);
  assert.equal(freeRouteSlots(owners), 999);
  owners[0] = 5;
  owners[1000] = 5;
  assert.equal(freeRouteSlots(owners), 999);
  owners[1] = 7;
  owners[999] = 8;
  assert.equal(freeRouteSlots(owners), 997);
});

test("the side show draws the hippo from its own sheet", () => {
  const state = makeState();
  const walker = { id: 1, type: HIPPO_TYPE, state: 1, x: 5, y: 5, gridOffset: 5 * 228 + 5, actionState: 4, waitTicks: 3, frameTick: 0, direction: 0 };
  state.walkers[1] = walker;
  submitCheat(state, "Side Show", { x: 0, y: 0 });
  hippoTick(state, walker);
  assert.equal(walker.imageGroup, 606);
  assert.equal(walker.imageOffset, walker.waitTicks + 19);
  assert.equal(walker.framesPerImage, 18);
});

test("the debug keys step the god, the counter and the effect as the original does", () => {
  const state = makeState();
  for (let i = 0; i < 5; i += 1) debugGodKey(state, "G");
  assert.equal(cheatSession.debugGod, 0);
  for (let i = 0; i < 4; i += 1) debugGodKey(state, "H");
  assert.equal(cheatSession.debugUnused, 1);
  debugGodKey(state, "J");
  assert.equal(cheatSession.debugEffect, 1);
  assert.equal(debugGodKey(state, "X"), false);
});

test("the debug switch is read from the address in any letter case", () => {
  assert.equal(debugRequested("?Debug"), true);
  assert.equal(debugRequested("?a=1&debug=1"), true);
  assert.equal(debugRequested("?bug"), false);
});

test("unlocking the campaign marks every mission in the campaign and the profile", () => {
  const campaign = { links: [{ played: false }, { played: false }] };
  const profile = { raw: new Uint8Array(2000) };
  unlockCampaign(campaign, profile);
  assert.ok(campaign.links.every((link) => link.played));
  assert.equal(profile.raw.filter((byte) => byte === 1).length, 2);
});

test("the road flood numbers its segments every 31 forward steps", () => {
  const state = makeState();
  state.mapWidth = 100;
  state.mapHeight = 3;
  for (let x = 0; x < 70; x += 1) state.grids.terrain[228 + x] = 64;
  updateRoadNetworks(state);
  const segments = state.grids.roadSegment;
  assert.equal(segments[228], 1);
  assert.equal(segments[228 + 30], 1);
  assert.equal(segments[228 + 31], 2);
  assert.equal(segments[228 + 62], 3);
});

test("the debug grid reads the value of its mode", () => {
  const state = makeState();
  state.grids.terrain[10] = 64;
  state.grids.heat[10] = -3;
  state.grids.serviceVisits[10] = 5 << 3;
  state.grids.buildingIds[10] = 0;
  assert.equal(debugGridValue(state, DebugGridMode.terrain, 10), 64);
  assert.equal(debugGridValue(state, DebugGridMode.buildingDamage, 10), -3);
  assert.equal(debugGridValue(state, DebugGridMode.serviceVisits, 10), 5);
  assert.equal(debugGridValue(state, 99, 10), null);
});
