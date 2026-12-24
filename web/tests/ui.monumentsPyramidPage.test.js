// Tests for the pyramid info page lines (pyramidPageLines in js/ui/buildingInfo/pages/monumentsPage.js): the percent line,
// the no-work-camp entry of the site phase and the staging area line when the pyramid has no road.
import { test } from "node:test";
import assert from "node:assert/strict";
import { pyramidPageLines } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { FloodState } from "../js/sim/flood.js";
import { BuildingState } from "../js/sim/cityState.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";

/** Entries of the monument text group used by the assertions (native MonumentText* values). */
const PERCENT_ENTRY = 61;
const NO_WORK_CAMP_ENTRY = 13;
const STAGING_AREA_ENTRY = 52;
const NO_PEASANTS_ENTRY = 17;
const FLOODPLAIN_ENTRY = 51;
/** Work phase of a root that is still being prepared. */
const SITE_WORK_PHASE = 2;

/** Building records of a fresh pyramid (root at id 1 and 16 parts), as in sim.pyramidProgress.test.js. */
function freshCity(style = PyramidStyle.pyramid) {
  const buildings = [undefined];
  for (let subtype = 0; subtype < 16; subtype++) {
    buildings.push({
      buildingType: BuildingType.Pyramid, state: BuildingState.InUse, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: 0, pyramidWorkRow: 0, pyramidWorkColumn: 0, monumentStage: 0, pyramidWorkerId: 0,
      pyramidPrepMask: 0, distanceFromEntry: 1, prevPartBuildingId: subtype, monumentRemainingBlocks: subtype === 0 ? 216 : 0,
    });
  }
  return { buildings, walkers: [], pyramidStyle: style, highestBuildingId: 16, cityOrientation: 0, currentCity: 0,
    activeBuildings: [], resourceStock: [], };
}

test("fresh pyramid lines carry the percent line (its percent is a token) and the pyramid help", () => {
  const { help, details } = pyramidPageLines(freshCity(), 1);
  assert.equal(help, 38);
  assert.deepEqual(details[0], [PERCENT_ENTRY]);
});

test("a city without a work camp shows the no-work-camp entry", () => {
  const { status, offset } = pyramidPageLines(freshCity(), 1);
  assert.deepEqual([status, offset], [[NO_WORK_CAMP_ENTRY], 0]);
});

test("the site phase tells that the peasants farm while the flood nears", () => {
  const state = freshCity();
  state.buildings[1].pyramidWorkPhase = SITE_WORK_PHASE;
  state.buildings.push({ buildingType: BuildingType.WorkCamp, state: BuildingState.InUse, player: 0 });
  assert.deepEqual(pyramidPageLines(state, 1).status, [NO_PEASANTS_ENTRY]);
  state.flood = { state: FloodState.Imminent };
  assert.deepEqual(pyramidPageLines(state, 1).status, [FLOODPLAIN_ENTRY]);
});

test("a pyramid the workers cannot reach shows the staging area one line lower", () => {
  const state = freshCity();
  state.buildings[1].distanceFromEntry = 0;
  const { status, offset } = pyramidPageLines(state, 1);
  assert.deepEqual([status, offset], [[STAGING_AREA_ENTRY], 24]);
});

test("the staging road tile is read from the first map tile, not from the grid start", () => {
  const state = freshCity();
  const origin = 40;
  const road = 3 + 228 * 2;
  Object.assign(state.buildings[1], { roadAccessX: 3, roadAccessY: 2 });
  state.mapOrigin = origin;
  state.grids = { citizenRouting: new Int8Array(228 * 4) };
  state.grids.citizenRouting[road] = -1;
  assert.notDeepEqual(pyramidPageLines(state, 1).status, [STAGING_AREA_ENTRY]);
  state.grids.citizenRouting[road] = 0;
  state.grids.citizenRouting[origin + road] = -1;
  assert.deepEqual(pyramidPageLines(state, 1).status, [STAGING_AREA_ENTRY]);
});
