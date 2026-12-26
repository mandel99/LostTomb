/** Tests of the map loader steps of the map editor (js/sim/editor/mapLoad.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { finishEditorMap, prepareEditorMap } from "../js/sim/editor/mapLoad.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { stepVegetationGrowth } from "../js/sim/vegetationGrowth.js";

/** Walker types of a map flag, a river walker, the fish of a fishing point and its birds. */
const MAP_FLAG = 36;
const RIVER_WALKER = 37;
const FISH = 95;
const SEAGULLS = 65;
/** Flags the editor reserves and river walkers a river gets. */
const RESERVED_FLAGS = 41;
const RIVER_WALKERS = 20;
/** Side of the city grids, the terrain flag of a tree and the growth of a fully grown tile. */
const SIDE = 228;
const TREE = 1;
const FULLY_GROWN = 255;

/**
 * City state of the editor with a fishing point and the given river points.
 * @param {{riverEntryX: number, riverEntryY: number, riverExitX: number, riverExitY: number}} river the river cells
 * @returns {Object} the state
 */
function editorState(river) {
  return {
    editorActive: 1, rng: createRandomGenerator(1, 2), fishingPoints: [{ x: 7, y: 9 }], buildings: [null], formations: [],
    gridStart: 0, mapOrigin: 0, walkerSequence: 9, scenarioEvents: [],
    // Walker 5 is one the map before left: the loader clears the table.
    walkers: Array.from({ length: 120 }, (_, id) => ({ id, state: id === 5 ? 1 : 0, type: id === 5 ? FISH : 0 })),
    city: { ...river, festivalSquarePlaced: 1, festivalSquareX: 3, festivalSquareY: 3 },
  };
}

/**
 * Types of the walkers in use, in table order.
 * @param {Object} state city state
 * @returns {number[]} the types
 */
function typesInUse(state) {
  return state.walkers.filter((walker) => walker.state).map((walker) => walker.type);
}

test("a map file with a river gets the reserved flags, then twenty river walkers, and no fish or birds", () => {
  const state = editorState({ riverEntryX: 3, riverEntryY: 4, riverExitX: 20, riverExitY: 4 });
  prepareEditorMap(state);
  const types = typesInUse(state);
  assert.deepEqual(types.slice(0, RESERVED_FLAGS), new Array(RESERVED_FLAGS).fill(MAP_FLAG));
  assert.deepEqual(types.slice(RESERVED_FLAGS), new Array(RIVER_WALKERS).fill(RIVER_WALKER));
  assert.equal(types.includes(FISH) || types.includes(SEAGULLS), false);
  const first = state.walkers.find((walker) => walker.state && walker.type === RIVER_WALKER);
  assert.deepEqual([first.id, first.x, first.y], [RESERVED_FLAGS + 1, 3, 4]);
  assert.deepEqual(
    [state.city.festivalSquarePlaced, state.city.festivalSquareX, state.city.festivalSquareY], [0, -1, -1],
    "the map is reset like the map of a new game",
  );
});

test("a river without both its points gets no river walkers, whatever else is set", () => {
  for (const river of [
    { riverEntryX: 3, riverEntryY: 4, riverExitX: -1, riverExitY: -1 },
    { riverEntryX: -1, riverEntryY: -1, riverExitX: 20, riverExitY: 4 },
    { riverEntryX: 3, riverEntryY: -1, riverExitX: 20, riverExitY: 4 },
  ]) {
    const state = editorState(river);
    prepareEditorMap(state);
    assert.deepEqual(typesInUse(state), new Array(RESERVED_FLAGS).fill(MAP_FLAG));
  }
});

test("the last step is the vegetation pass over the loaded map", () => {
  /** A map with one fully grown tree and standing routing grids. */
  const grown = () => {
    const grids = { terrain: new Uint32Array(SIDE * SIDE), variation: new Uint8Array(SIDE * SIDE).fill(FULLY_GROWN), citizenRouting: new Int8Array(SIDE * SIDE) };
    grids.terrain[SIDE * 100 + 100] = TREE;
    return { grids, rng: createRandomGenerator(1, 2), buildings: [null], walkers: [], mapWidth: SIDE, mapHeight: SIDE };
  };
  const finished = grown();
  const stepped = grown();
  finishEditorMap(finished);
  stepVegetationGrowth(stepped);
  assert.ok(finished.vegetation, "the pass ran");
  assert.deepEqual(finished.vegetation, stepped.vegetation);
  assert.deepEqual(finished.rng.values, stepped.rng.values);
});
