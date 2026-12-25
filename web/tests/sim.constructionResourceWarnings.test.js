// Tests of the resource warnings of a placed tool (constructionResourceWarnings in constructionWarnings.js, native
// game/building/ConstructionResourceWarnings.c). Message ids are the WarningIds.h values used by the native code.
import { test } from "node:test";
import assert from "node:assert/strict";
import { constructionResourceWarnings, beginConstructionCommit } from "../js/sim/constructionWarnings.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";

const SIDE = 228;

/**
 * A city state without stock, industry or trade, with an open warning strip.
 * @param {Object} [extra] state fields
 * @returns {Object} the state
 */
function resourceState(extra = {}) {
  return {
    warningGate: { enabled: 1, constructionEnabled: 1, editorActive: 0 },
    city: { population: 100, treasury: 1000, resourcesStored: new Array(40).fill(0), tradeStatus: new Array(40).fill(0),
      militaryCounts: new Array(11).fill(0) },
    grids: { terrain: new Uint32Array(SIDE * SIDE) }, mapOrigin: 0, mapWidth: SIDE, mapHeight: SIDE,
    buildingModels: {}, totalBuildings: [], serviceTotals: [], serviceActives: [],
    empire: { objects: [] }, scenarioEvents: [], formations: [],
    ...extra,
  };
}

/**
 * Runs the resource warnings of one tool on a fresh state.
 * @param {number} tool placed building type
 * @param {Object} [extra] state fields
 * @returns {number[]} the posted warning ids in order
 */
function warningsFor(tool, extra = {}) {
  const state = resourceState(extra);
  beginConstructionCommit(state);
  constructionResourceWarnings(state, tool);
  return (state.cityWarnings ?? []).filter((slot) => slot.inUse).map((slot) => slot.warningId);
}

test("a brewery without barley asks for barley, then for a trade route", () => {
  assert.deepEqual(warningsFor(BuildingType.Brewery), [27, 31]);
});

test("a brewery with barley in storage posts nothing", () => {
  const stock = new Array(40).fill(0);
  stock[ResourceId.Barley] = 5;
  assert.deepEqual(warningsFor(BuildingType.Brewery, { city: { ...resourceState().city, resourcesStored: stock } }), []);
});

test("resource warnings stay silent in the editor", () => {
  assert.deepEqual(warningsFor(BuildingType.Brewery, { warningGate: { enabled: 1, constructionEnabled: 1, editorActive: 1 },
    editorActive: 1 }), []);
});

test("a tool without a resource rule posts nothing", () => {
  assert.deepEqual(warningsFor(BuildingType.Granary), []);
});

test("a senet house without beer asks for beer and then the brewery", () => {
  assert.deepEqual(warningsFor(BuildingType.SenetHouse), [137]);
});

test("a zoo without game meat or straw asks for the lodge sequence and straw", () => {
  assert.deepEqual(warningsFor(BuildingType.Zoo), [237, 82, 148]);
});

test("brickworks without clay or straw post the joint message and both dedicated hints", () => {
  assert.deepEqual(warningsFor(BuildingType.Brickworks), [145, 146, 148]);
});

/** Goal definition ids of a stepped pyramid, a true pyramid and a sphinx (the monument definition rows). */
const STEPPED_PYRAMID_GOAL = 8;
const TRUE_PYRAMID_GOAL = 13;
const SPHINX_GOAL = 21;

test("a stepped pyramid without plain stone posts its message and the generic hint", () => {
  assert.deepEqual(warningsFor(BuildingType.Pyramid, { goalDefinitionIds: [STEPPED_PYRAMID_GOAL, 0, 0] }), [157, 31]);
  // The first goal that names a pyramid decides, whichever slot it is in.
  assert.deepEqual(warningsFor(BuildingType.Pyramid, { goalDefinitionIds: [SPHINX_GOAL, 0, STEPPED_PYRAMID_GOAL] }), [157, 31]);
});

test("a pyramid whose goals name no pyramid takes the pyramid style (two inputs)", () => {
  const missing = warningsFor(BuildingType.Pyramid);
  assert.deepEqual(missing, [150, 152, 155]);
  assert.deepEqual(warningsFor(BuildingType.Pyramid, { goalDefinitionIds: [TRUE_PYRAMID_GOAL, 0, 0] }), missing);
  assert.deepEqual(warningsFor(BuildingType.Pyramid, { goalDefinitionIds: [SPHINX_GOAL, 0, 0] }), missing);
});

test("the pyramid warning reads the goals of the scenario, not the style of the scene load", () => {
  // Native ScenarioGetPyramidStyle: the style loaded with the scene (state.pyramidStyle) plays no part here.
  assert.deepEqual(warningsFor(BuildingType.Pyramid, { pyramidStyle: 3 }), [150, 152, 155]);
  assert.deepEqual(warningsFor(BuildingType.Pyramid, { pyramidStyle: 4, goalDefinitionIds: [STEPPED_PYRAMID_GOAL, 0, 0] }), [157, 31]);
});

test("a ptolemaic library without marble and copper posts the marble and copper hints", () => {
  assert.deepEqual(warningsFor(BuildingType.AlexandriaLibrary), [242, 31, 241, 31]);
});
