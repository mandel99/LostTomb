// Tests for the monument scene tables (js/sim/monumentSceneData.js), the registry built from them
// (js/sim/monumentRegistry.js) and the stage draw (js/render/monumentDraw.js), with a fake renderer.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  MONUMENT_ANIM_SCRIPTS, MONUMENT_ANIM_SCRIPT_COUNT, MONUMENT_LIBRARY_POSITION_VARIANTS, MONUMENT_SPOT_GROUPS,
  ROYAL_TOMB_GROUP_STARTS, ROYAL_TOMB_SPOT_TABLE,
} from "../js/sim/monumentSceneData.js";
import { createMonumentRegistry, setLibraryPositionVariant } from "../js/sim/monumentRegistry.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MONUMENT_ANIM_VIEWS } from "../js/sim/monumentAnimation.js";
import { directionView, drawMonumentStages, drawWorkSpots } from "../js/render/monumentDraw.js";

/** Fake renderer that records every runtime image draw. */
function fakeRenderer(orientation = 0) {
  const draws = [];
  return {
    orientation,
    draws,
    groupRuntimeId: (group) => (group === 568 ? 1000 : group === 752 ? 2000 : 100 + group),
    spriteOffsetOf: () => ({ x: 0, y: 0 }),
    drawRuntimeImage: (image, x, y) => draws.push({ image, x, y }),
  };
}

test("scene tables match the native counts", () => {
  assert.equal(MONUMENT_ANIM_SCRIPT_COUNT, 253);
  assert.equal(MONUMENT_ANIM_SCRIPTS.length, 253);
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].positions.length, 344, "86 positions of four views");
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].images.length, 20);
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].sequences.length, 1);
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].transitions.length, 2);
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].xOffset, 189);
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].yOffset, 123);
  assert.equal(MONUMENT_ANIM_SCRIPTS[0].transitions[0].length, 5);
  assert.deepEqual(MONUMENT_ANIM_SCRIPTS[0].transitions[1][1], { sequence: 0, reverse: 0 });
  assert.equal(MONUMENT_SPOT_GROUPS.smallObelisk.initial.length, 10);
  assert.equal(MONUMENT_SPOT_GROUPS.royalTomb.bindings.length, 75);
  assert.equal(MONUMENT_SPOT_GROUPS.abuSimbel.bindings.length, 56);
  assert.equal(MONUMENT_LIBRARY_POSITION_VARIANTS.length, 2);
  assert.equal(ROYAL_TOMB_GROUP_STARTS.length, 25);
  assert.equal(ROYAL_TOMB_SPOT_TABLE.length, 30);
  assert.equal(ROYAL_TOMB_SPOT_TABLE[0], 5);
  assert.equal(ROYAL_TOMB_SPOT_TABLE[17], -1);
});

test("every script transition row has five entries and spot bindings point in range", () => {
  for (const script of MONUMENT_ANIM_SCRIPTS) {
    for (const row of script.transitions) assert.equal(row.length, 5);
  }
  for (const group of Object.values(MONUMENT_SPOT_GROUPS)) {
    for (const binding of group.bindings) {
      assert.ok(binding.spot >= 0 && binding.spot < group.initial.length);
      assert.equal(Number.isInteger(binding.tag), true);
    }
  }
});

test("registry copies spot states and binds them to the copies", () => {
  const a = createMonumentRegistry({ buildings: [], currentCity: 0 });
  const b = createMonumentRegistry({ buildings: [], currentCity: 0 });
  assert.equal(a.sphinx.length, 22);
  assert.equal(a.royalTomb.length, 25);
  assert.equal(a.royalTomb[0].length, 3);
  a.sphinx[0].spot.frame = 9;
  assert.equal(b.sphinx[0].spot.frame, 0, "registries do not share spot states");
  assert.equal(a.sphinx[0].spot.script, MONUMENT_SPOT_GROUPS.sphinx.initial[0].script);
});

test("library variant swaps the library scripts only", () => {
  const registry = createMonumentRegistry({ buildings: [], currentCity: 0 });
  const libraryScript = registry.scripts.findIndex((s) => s.positions === MONUMENT_LIBRARY_POSITION_VARIANTS[0]);
  assert.ok(libraryScript >= 0, "some scripts use the standard library table");
  setLibraryPositionVariant(registry, 1);
  assert.equal(registry.libraryVariant, 1);
  assert.equal(registry.scripts[libraryScript].positions, MONUMENT_LIBRARY_POSITION_VARIANTS[1]);
  assert.equal(registry.scripts[0].positions.length, 344, "non-library scripts keep their table");
  setLibraryPositionVariant(registry, 4);
  assert.equal(registry.scripts[libraryScript].positions, MONUMENT_LIBRARY_POSITION_VARIANTS[0]);
});

test("obelisk lookup finds the first unfinished obelisk in use", () => {
  const buildings = [
    null,
    { state: BuildingState.InUse, buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 100 },
    { state: BuildingState.InUse, buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 40 },
  ];
  const state = { buildings, city: { monumentBuildingIds: [1, 2, 0] } };
  const registry = createMonumentRegistry(state);
  assert.equal(registry.obelisks.findIncomplete(), 2);
  assert.equal(registry.obelisks.buildingTypeOf(2), BuildingType.LargeObelisk);
  buildings[2].pyramidWorkPhase = 100;
  assert.equal(registry.obelisks.findIncomplete(), 0);
});

test("directionView wraps the direction less the orientation", () => {
  assert.equal(directionView(1, 2), 0);
  assert.equal(directionView(0, 2), MONUMENT_ANIM_VIEWS - 1);
  assert.equal(directionView(3, 0), 3);
});

test("drawWorkSpots skips images that are zero and offsets by the origin", () => {
  const renderer = fakeRenderer();
  const context = { scripts: [], groups: {}, images: {}, mapOrientation: 0 };
  drawWorkSpots(renderer, context, [{ spot: { mode: 3 } }], 1, 10, 20, 0);
  assert.deepEqual(renderer.draws, [], "idle spots draw nothing");
});

test("drawMonumentStages draws obelisk ground columns for the progress", () => {
  const registry = createMonumentRegistry({ buildings: [], currentCity: 0 });
  const renderer = fakeRenderer(0);
  const record = { buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 40 };
  drawMonumentStages(renderer, { registry, style: 0 }, record, 500, 500);
  const ground = renderer.draws.filter((d) => d.image === 1000);
  // amount = 40 * 3 - 99 = 21, step 25: one column of the ground image.
  assert.equal(ground.length, 1);
  assert.equal(ground[0].x, 500 + 90 - 60 - 1);
  assert.equal(ground[0].y, 500 + 18 - 60);
});

test("drawMonumentStages draws nothing for finished obelisks and unknown buildings", () => {
  const registry = createMonumentRegistry({ buildings: [], currentCity: 0 });
  const renderer = fakeRenderer(0);
  drawMonumentStages(renderer, { registry, style: 0 }, { buildingType: BuildingType.LargeObelisk, pyramidWorkPhase: 100 }, 0, 0);
  drawMonumentStages(renderer, { registry, style: 0 }, { buildingType: BuildingType.House }, 0, 0);
  drawMonumentStages(renderer, { registry, style: 0 }, null, 0, 0);
  assert.deepEqual(renderer.draws, []);
});

test("sun temple blocks follow the stage count", () => {
  const registry = createMonumentRegistry({ buildings: [], currentCity: 0 });
  const renderer = fakeRenderer(0);
  drawMonumentStages(renderer, { registry, style: 0 }, { buildingType: BuildingType.SunTemple, monumentStage: 4 }, 0, 0);
  const blocks = renderer.draws.filter((d) => d.image >= 1000 + 13 && d.image <= 1000 + 14);
  assert.equal(blocks.length, 4);
  assert.deepEqual(blocks.map((d) => d.image), [1013, 1014, 1013, 1014]);
});

test("the work spots stand on the part that carries them in the view", () => {
  /** Draw count of one part with every spot of its group at work. */
  const drawn = (type, subtype, group, orientation, extra = {}, walkers = []) => {
    const registry = createMonumentRegistry({ buildings: [], currentCity: 0 });
    for (const binding of registry[group]) Object.assign(binding.spot, { mode: 2, script: 1, sequence: 0, frame: 0, reverse: 0 });
    const renderer = fakeRenderer(orientation);
    drawMonumentStages(renderer, { registry, walkers }, { buildingType: type, subtype, ...extra }, 0, 0);
    return renderer.draws.length;
  };
  assert.ok(drawn(BuildingType.Sphinx, 0, "sphinx", 4) > 0);
  assert.equal(drawn(BuildingType.Sphinx, 0, "sphinx", 0), 0);
  assert.ok(drawn(BuildingType.Sphinx, 2, "sphinx", 0) > 0);
  assert.ok(drawn(BuildingType.AlexandriaLibrary, 6, "library", 0) > 0);
  assert.equal(drawn(BuildingType.AlexandriaLibrary, 5, "library", 0), 0);
  assert.equal(drawn(BuildingType.Library, 6, "library", 0), 0);
  assert.ok(drawn(BuildingType.Caesareum, 0, "caesareum", 0) > 0);
  assert.equal(drawn(BuildingType.Caesareum, 1, "caesareum", 0), 0);
  assert.equal(drawn(BuildingType.Lighthouse, 1, "lighthouse", 0), 0);
  assert.equal(drawn(BuildingType.SunTemple, 1, "sunTemple", 0, { monumentStage: 4 }), 0);
});
