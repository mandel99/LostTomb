// Tests for the sphinx and obelisk page texts (sphinxStatusEntry, sphinxWorkPercents and obeliskStatus in
// js/ui/buildingInfo/pages/monumentsPage.js), translated from InfoMonumentsDrawSphinx and InfoMonumentsDrawObelisk.
import { test } from "node:test";
import assert from "node:assert/strict";
import { obeliskStatus, sphinxStatusEntry, sphinxWorkPercents } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { SeededWalkerType } from "../js/sim/seededMonumentWork.js";

/** In-use building record of the current city. */
const record = (buildingType, extra = {}) => ({ buildingType, state: BuildingState.InUse, player: 0, ...extra });
/** Spot binding: stage or part tag, worker type, assigned walker and work left. */
const spot = (tag, aux, walkerId = 0, workRemaining = 1) => ({ tag, aux, spot: { walkerId, workRemaining } });

/** City with both guilds and a sphinx whose road access routes. */
function sphinxCity(stage, sphinx) {
  return {
    currentCity: 0,
    city: { sphinxStage: stage },
    buildings: [null, record(BuildingType.Sphinx, { roadAccessX: 1, roadAccessY: 1, distanceFromEntry: 3 }),
      record(BuildingType.StonemasonsGuild), record(BuildingType.CarpentersGuild)],
    grids: { citizenRouting: new Int8Array(500), buildingIds: new Int16Array(500) },
    monumentAnimation: { sphinx },
    walkers: [],
  };
}

test("sphinx text follows the stage once both guilds send workers", () => {
  const busy = [spot(3, SeededWalkerType.stoneMason, 5), spot(3, SeededWalkerType.carpenter, 6)];
  assert.equal(sphinxStatusEntry(sphinxCity(3, busy), 1), 45);
  assert.equal(sphinxStatusEntry(sphinxCity(8, busy), 1), 46);
  assert.equal(sphinxStatusEntry(sphinxCity(13, busy), 1), 47);
  assert.equal(sphinxStatusEntry(sphinxCity(16, busy), 1), 48);
});

test("sphinx reports a blocked staging road and missing stonemasons", () => {
  const city = sphinxCity(3, [spot(3, SeededWalkerType.stoneMason)]);
  assert.equal(sphinxStatusEntry(city, 1), 18);
  city.buildings[1].distanceFromEntry = 0;
  assert.equal(sphinxStatusEntry(city, 1), 149);
});

test("sphinx percentages count the spots of earlier stages", () => {
  const rows = [spot(1, SeededWalkerType.carpenter), spot(4, SeededWalkerType.carpenter), spot(1, SeededWalkerType.stoneMason)];
  assert.deepEqual(sphinxWorkPercents(sphinxCity(2, rows)), { carpentry: 50, masonry: 100 });
});

test("obelisk shows carving with a percent line, the carpenters' text, or completion", () => {
  const state = {
    currentCity: 0,
    buildings: [null, record(BuildingType.SmallObelisk, { pyramidWorkPhase: 40 }), record(BuildingType.StonemasonsGuild),
      record(BuildingType.CarpentersGuild)],
    grids: { buildingIds: new Int16Array(10) },
    monumentAnimation: { obelisks: { small: [spot(1, SeededWalkerType.stoneMason, 7), spot(1, SeededWalkerType.carpenter, 8)] } },
    walkers: [],
  };
  assert.deepEqual(obeliskStatus(state, 1), { entry: 43, percentLine: true });
  state.monumentAnimation.obelisks.small[0].spot.walkerId = 0;
  state.monumentAnimation.obelisks.small[0].spot.workRemaining = 0;
  assert.deepEqual(obeliskStatus(state, 1), { entry: 42, percentLine: true });
  state.buildings[1].pyramidWorkPhase = 100;
  assert.deepEqual(obeliskStatus(state, 1), { entry: 44, percentLine: false });
});
