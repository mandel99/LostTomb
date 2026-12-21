// Tests for the royal tomb page (royalTombInfoReport and royalTombStatus in js/ui/buildingInfo/pages/monumentsPage.js),
// translated from InfoMonumentsDrawRoyalTomb and MonumentTombWorkText.
import { test } from "node:test";
import assert from "node:assert/strict";
import { royalTombInfoReport, royalTombStatus } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** In-use building record of the current city. */
const record = (buildingType, extra = {}) => ({ buildingType, state: BuildingState.InUse, player: 0, ...extra });

/** City with the listed buildings first, then a small tomb of nine chambers at the given chamber stage. */
function city(stage, extra, mainExtra = {}) {
  const buildings = [null, ...extra.map((type) => record(type))];
  const main = buildings.length;
  for (let part = 0; part < 9; part++) {
    buildings.push(record(BuildingType.SmallRoyalTomb, { subtype: part, royalTombProgress: stage, distanceFromEntry: 2, ...(part ? {} : mainExtra) }));
  }
  return { state: { currentCity: 0, buildings, walkers: [], activeBuildings: [], grids: { citizenRouting: new Int8Array(10) } }, main };
}

test("the tomb percent follows the chamber stages and the lamps come from the main part", () => {
  const { state, main } = city(2, [], { royalTombStock: 7 });
  assert.deepEqual(royalTombInfoReport(state, main), { stonemasons: 0, laborers: 0, artisans: 0, percent: 50, lamps: 7 });
});

test("a tomb without lamps is refused, without a work camp asks for one", () => {
  let { state, main } = city(1, []);
  assert.equal(royalTombStatus(state, main, royalTombInfoReport(state, main)).entry, 13);
  ({ state, main } = city(1, [BuildingType.WorkCamp]));
  state.activeBuildings[BuildingType.WorkCamp] = 1;
  assert.equal(royalTombStatus(state, main, royalTombInfoReport(state, main)).entry, 143);
});

test("a kept tomb is ready and a stocked one asks for artisans", () => {
  let { state, main } = city(4, [], { serialNumber: -1 });
  assert.deepEqual(royalTombStatus(state, main, royalTombInfoReport(state, main)), { entry: 146, belowAmount: true });
  ({ state, main } = city(2, [BuildingType.WorkCamp], { royalTombStock: 3 }));
  state.activeBuildings[BuildingType.WorkCamp] = 1;
  assert.equal(royalTombStatus(state, main, royalTombInfoReport(state, main)).entry, 105);
});
