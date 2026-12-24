// Tests for the flood port (js/sim/flood.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  createFloodWorld, floodQuality, computeNextFloodQuality, decreaseNextFloodQuality, processFloodList,
  updateFloodTile, endFlood, updateFlood, FloodState,
} from "../js/sim/flood.js";

/**
 * Fake random generator with a fixed 15-bit value.
 * @param {number} random1_15Bit value returned by advance()
 * @returns {{advance: function(): Object}} generator
 */
function fixedRng(random1_15Bit) {
  return { advance: () => ({ seed1: 0, random1_15Bit, random1_7Bit: 0 }) };
}

/**
 * Builds a flood state with the default world and a map of 16 by 16 tiles.
 * @param {Object} overrides fields replaced on the state
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  const size = 228 * 20;
  return {
    tick: 0, day: 0, month: 0, year: 0,
    scenario: { startYear: 0 },
    city: { templeComplexPlaced: 0, templeComplexBuildingId: 0, osirisFloodDestroysFarms: 0 },
    flood: { ...createFloodWorld(), hasFloodplain: true, progress: 10 },
    rng: fixedRng(0),
    grids: {
      terrain: new Array(size).fill(0), buildingIds: new Array(size).fill(0),
      footprints: new Array(size).fill(0), meadow: new Array(size).fill(0), random: new Array(size).fill(0),
    },
    buildings: [undefined],
    walkers: [undefined],
    mapOrigin: 0,
    ...overrides,
  };
}

test("the quality of an Osiris complex adds 10 and the result is capped at 100", () => {
  assert.equal(floodQuality({ quality: 95 }, true), 100);
  assert.equal(floodQuality({ quality: 50 }, true), 60);
  assert.equal(floodQuality({ quality: 50 }, false), 50);
});

test("the next flood quality keeps its value when the roll falls in the zero step", () => {
  const settings = { nextQuality: 50 };
  computeNextFloodQuality(settings, fixedRng(49));
  assert.equal(settings.nextQuality, 50);
});

test("a +100 roll clamps the next quality at 100", () => {
  const settings = { nextQuality: 50 };
  computeNextFloodQuality(settings, fixedRng(0));
  assert.equal(settings.nextQuality, 100);
});

test("a decrease with random 0 lowers the next quality by 30 and clamps at 0", () => {
  const settings = { nextQuality: 50 };
  decreaseNextFloodQuality(settings, () => 0);
  assert.equal(settings.nextQuality, 20);
  settings.nextQuality = 10;
  decreaseNextFloodQuality(settings, () => 0);
  assert.equal(settings.nextQuality, 0);
});

test("a flood without a floodplain sets the state to none and the quality to zero", () => {
  const state = makeState({ flood: { ...createFloodWorld(), hasFloodplain: false } });
  updateFlood(state);
  assert.equal(state.flood.state, FloodState.None);
  assert.equal(state.flood.settings.quality, 0);
});

test("the calendar reports imminent 25 cycles before the flood", () => {
  // Season 180 gives a start of 204 with a duration of 70 and a length of 10; time 4488 is cycle 179.
  const state = makeState({ tick: 0, month: 5, day: 8 });
  updateFlood(state);
  assert.equal(state.flood.state, FloodState.Imminent);
  assert.equal(state.flood.currentList, 30);
  assert.equal(state.flood.seasonMonth, 6);
});

test("the calendar reports rising inside the rise and selects the list before the crest", () => {
  // Cycle 208 is 4 past the start of 204 and inside the transition of 10 cycles (quality 100 times length 10).
  const state = makeState({ tick: 0, month: 6, day: 6 });
  state.flood.settings.lastQuality = 100;
  updateFlood(state);
  assert.equal(state.flood.state, FloodState.Rising);
  assert.equal(state.flood.currentList, 25);
});

test("processing a list visits every floodplain tile of the list when all is set", () => {
  const state = makeState();
  const list = { tiles: [], cursor: null, recedePasses: 0 };
  for (let i = 0; i < 4; i += 1) {
    list.tiles.push({ gridOffset: 100 + i, x: i, y: 0, depth: 2, isFloodplain: true });
  }
  processFloodList(state, list, 1, 0, 1);
  for (let i = 0; i < 4; i += 1) {
    assert.equal(state.grids.terrain[100 + i] & 4, 4, "tile is flooded");
  }
  assert.equal(list.cursor, null);
});

test("flooding a tile removes rubble, sets fertility and destroys an ordinary house", () => {
  const state = makeState();
  state.grids.terrain[50] = 4096 | 8;
  state.grids.buildingIds[50] = 3;
  state.buildings[3] = { state: 1, buildingType: 10, demolitionMarked: 0 };
  state.grids.tileDirection = new Uint8Array(state.grids.terrain.length).fill(1);
  updateFloodTile(state, { gridOffset: 50, x: 1, y: 1, depth: 3, isFloodplain: true }, true);
  assert.equal(state.grids.terrain[50] & 4096, 0, "rubble is gone");
  assert.equal(state.grids.terrain[50] & 4, 4, "tile holds water");
  assert.equal(state.grids.tileDirection[50], 0, "the bridge piece byte is cleared");
  assert.equal(state.grids.meadow[50], Math.trunc(3 * (1 / 30) * 99));
  assert.equal(state.buildings[3].state, 6, "house is deleted by the player");
  assert.equal(state.buildings[3].demolitionMarked, 1);
});

test("ending a flood resets the season and moves a ship off the water unless it is docked", () => {
  const moved = [];
  const state = makeState({
    walkers: [undefined,
      { type: 77, actionState: 0 },
      { type: 20, actionState: 10 },
      { type: 20, actionState: 0 },
    ],
  });
  state.flood.settings.season = 1;
  state.flood.settings.duration = 1;
  state.flood.hooks = { moveWalkerToDryTile: (_s, id) => moved.push(id) };
  endFlood(state);
  assert.equal(state.flood.settings.season, 180);
  assert.deepEqual(moved, [1, 3]);
});
