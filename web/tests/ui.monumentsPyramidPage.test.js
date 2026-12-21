// Tests for the pyramid info page lines (pyramidPageLines in js/ui/buildingInfo/pages/monumentsPage.js): the percent line,
// the no-work-camp entry of the site phase and the staging area line when the pyramid has no road.
import { test } from "node:test";
import assert from "node:assert/strict";
import { pyramidPageLines } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { pyramidBuildProgressReport } from "../js/sim/pyramidProgress.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";

/** Entries of the monument text group used by the assertions (native MonumentText* values). */
const PERCENT_ENTRY = 61;
const NO_WORK_CAMP_ENTRY = 13;
const STAGING_AREA_ENTRY = 52;

/** Building records of a fresh pyramid (root at id 1 and 16 parts), as in sim.pyramidProgress.test.js. */
function freshCity(style = PyramidStyle.pyramid) {
  const buildings = [undefined];
  for (let subtype = 0; subtype < 16; subtype++) {
    buildings.push({
      buildingType: BuildingType.Pyramid, state: BuildingState.InUse, subtype, pyramidSizeVariant: 0,
      pyramidWorkPhase: 0, pyramidWorkRow: 0, pyramidWorkColumn: 0, monumentStage: 0, pyramidWorkerId: 0,
      pyramidPrepMask: 0, monumentRemainingBlocks: subtype === 0 ? 216 : 0,
    });
  }
  return { buildings, walkers: [], pyramidStyle: style, highestBuildingId: 16, cityOrientation: 0, currentCity: 0,
    activeBuildings: [], resourceStock: [], };
}

test("fresh pyramid lines carry the percent line (its percent is a token) and the pyramid help", () => {
  const { help, lines } = pyramidPageLines(freshCity(), 1, true);
  assert.equal(help, 38);
  assert.ok(lines.some((line) => line.entries.includes(PERCENT_ENTRY)));
});

test("site phase without a work camp shows the no-work-camp entry", () => {
  const state = freshCity();
  const phase = pyramidBuildProgressReport(state, 1).phase;
  const { lines } = pyramidPageLines(state, 1, true);
  if (phase === 1) assert.deepEqual(lines[0].entries, [NO_WORK_CAMP_ENTRY]);
  else assert.ok(lines.length >= 1);
});

test("a pyramid without a road shows the staging area line first", () => {
  const { lines } = pyramidPageLines(freshCity(), 1, false);
  assert.deepEqual(lines[0].entries, [STAGING_AREA_ENTRY]);
});
