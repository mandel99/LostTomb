// Tests for the sphinx placement (js/sim/sphinxPlacement.js, construction.js) and the sprite slot swap (spriteSlots.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { canPlace, placeBuilding, constructionTiles } from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { sphinxPartImages, sphinxSubtypes, SPHINX_DEFINITION } from "../js/sim/sphinxPlacement.js";
import { loadSpriteLibrarySlot } from "../js/sim/spriteSlots.js";
import { loadSphinxStageLibraries, sphinxAdvanceStage } from "../js/sim/sphinxWork.js";

const CELLS = MAP_SIDE * MAP_SIDE;

/** Builds empty grids for placeBuilding. */
function emptyGrids(orientation = 0) {
  return {
    images: new Array(CELLS).fill(0), buildingIds: new Array(CELLS).fill(0), footprints: new Array(CELLS).fill(0),
    edges: new Array(CELLS).fill(0), terrain: new Array(CELLS).fill(0), orientation,
  };
}

/** Builds a city state with free records. */
function emptyState() {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let id = 1; id < 50; id++) buildings.push({ id, state: BuildingState.Unused });
  return { buildings, city: { treasury: 5000, sphinxStage: 0 }, currentCity: 1, onEvent: null, goalDefinitionIds: [SPHINX_DEFINITION, 0, 0] };
}

test("the sphinx covers three squares of six tiles in a row", () => {
  const tiles = constructionTiles(BuildingType.Sphinx, 10, 20);
  assert.equal(tiles.length, 108);
  assert.deepEqual(tiles[0], { x: 10, y: 20 });
  assert.equal(Math.max(...tiles.map((t) => t.x)), 27);
});

test("subtypes and pictures follow the view orientation", () => {
  assert.deepEqual(sphinxSubtypes(0), [0, 1, 2]);
  assert.deepEqual(sphinxSubtypes(2), [0, 1, 2]);
  assert.deepEqual(sphinxSubtypes(1), [3, 4, 5]);
  const first = (group) => (group - 563) * 100;
  assert.deepEqual(sphinxPartImages(0, first), [101, 201, 301]);
  assert.deepEqual(sphinxPartImages(2, first), [301, 201, 101]);
  assert.deepEqual(sphinxPartImages(1, first), [300, 200, 100]);
  assert.deepEqual(sphinxPartImages(3, first), [100, 200, 300]);
});

test("placing a sphinx writes three linked records and refuses a second", () => {
  const grids = emptyGrids();
  const state = emptyState();
  const result = placeBuilding(grids, state, BuildingType.Sphinx, 30, 30, { [BuildingType.Sphinx]: { cost: 400 } });
  assert.equal(result.ok, true);
  const [a, b, c] = [result.id, state.buildings[result.id].nextPartBuildingId, 0];
  const end = state.buildings[b].nextPartBuildingId;
  assert.equal(state.buildings[end].nextPartBuildingId, 0);
  assert.equal(state.buildings[b].prevPartBuildingId, a);
  assert.equal(state.buildings[end].prevPartBuildingId, b);
  assert.deepEqual([a, b, end].map((id) => state.buildings[id].subtype), [0, 1, 2]);
  assert.equal(state.city.sphinxStage, 1);
  assert.equal(state.city.treasury, 4600);
  assert.equal(state.city.monumentBuildingIds[0], a);
  assert.equal(grids.buildingIds[gridIndex(30, 30)], a);
  assert.equal(grids.buildingIds[gridIndex(36, 35)], b);
  assert.equal(grids.buildingIds[gridIndex(47, 30)], end);
  assert.equal(grids.buildingIds[gridIndex(48, 30)], 0);
  assert.equal(c, 0);
  assert.equal(canPlace(grids, BuildingType.Sphinx, 60, 60, state).reason, "only-one");
});

test("a blocked square or the map margin refuses the sphinx", () => {
  const grids = emptyGrids();
  const state = emptyState();
  grids.terrain[gridIndex(45, 31)] = 8;
  assert.equal(canPlace(grids, BuildingType.Sphinx, 30, 30, state).reason, "terrain");
  assert.equal(canPlace(emptyGrids(), BuildingType.Sphinx, MAP_SIDE - 20, 30, state).reason, "outside-map");
});

test("a library loaded into a slot renames the slot's entry and tags and reports the id range", () => {
  const context = {
    runtimeImages: [{ name: "a", first: 1, last: 0, count: 0 }, { name: "SPHINX1A", first: 5, last: 9, count: 5 }],
    imageTags: [{ library: "SPHINX1A", imageIndex: 3 }, { library: "other", imageIndex: 0 }],
  };
  const seen = [];
  context.onSpriteSlotChanged = (first, last) => seen.push([first, last]);
  assert.equal(loadSpriteLibrarySlot(context, 1, "sphinx1a"), false);
  assert.equal(loadSpriteLibrarySlot(context, 1, "SPHINX2A"), true);
  assert.equal(context.runtimeImages[1].name, "SPHINX2A");
  assert.deepEqual(context.imageTags.map((t) => t.library), ["SPHINX2A", "other"]);
  assert.deepEqual(seen, [[5, 9]]);
});

test("a sphinx stage loads its four libraries into slots 5 to 8", () => {
  const names = ["x", "x", "x", "x", "x", "SPHINX1A", "SPHINX1B", "SPHINX1C", "SPHINX1D"];
  const context = { runtimeImages: names.map((name, i) => ({ name, first: i * 10 + 1, last: i * 10 + 10, count: 10 })), imageTags: [] };
  loadSphinxStageLibraries(context, 3);
  assert.deepEqual(context.runtimeImages.slice(5).map((e) => e.name), ["SPHINX2A", "SPHINX2B", "SPHINX1C", "SPHINX1D"]);
  const state = { city: { sphinxStage: 3 }, spriteSlotContext: context };
  sphinxAdvanceStage(state);
  assert.equal(state.city.sphinxStage, 4);
  assert.equal(context.runtimeImages[7].name, "SPHINX2C");
});

test("a scenario entry point in any of the three squares refuses the sphinx", () => {
  const state = emptyState();
  state.gridStart = 0;
  const entries = (x, y) => ({ primaryX: [x, -1, -1, -1], primaryY: [y, -1, -1, -1], secondaryX: [-1, -1, -1, -1], secondaryY: [-1, -1, -1, -1] });
  for (const x of [30, 36, 47]) {
    state.scenarioEntries = entries(x, 32);
    assert.equal(canPlace(emptyGrids(), BuildingType.Sphinx, 30, 30, state).reason, "protected-region");
  }
  state.scenarioEntries = entries(48, 32);
  assert.equal(canPlace(emptyGrids(), BuildingType.Sphinx, 30, 30, state).ok, true);
});
