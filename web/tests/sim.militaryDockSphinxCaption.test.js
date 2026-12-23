// Tests of the academy distance outputs, the sphinx work shares and the boat evade wait counter (native AcademyQueries,
// SphinxQueries and BoatDockStates).
import { test } from "node:test";
import assert from "node:assert/strict";
import { findClosestAcademy } from "../js/sim/military/recruitment.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { sphinxWorkPercentages } from "../js/sim/sphinxWork.js";
import { SeededWalkerType } from "../js/sim/seededMonumentWork.js";
import { boatEvade, BoatOrder } from "../js/sim/warships.js";

/**
 * A building record in use.
 * @param {number} type BuildingType
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} workers employed workers
 * @returns {Object} the record
 */
function building(type, x, y, workers) {
  return { state: BuildingState.InUse, buildingType: type, x, y, numWorkers: workers };
}

test("the academy search leaves the distances of the last staffed academy checked", () => {
  const state = {
    buildingModels: { [BuildingType.MilitaryAcademy]: { laborers: 20 } },
    formations: [null, { buildingId: 1 }],
    buildings: [
      null,
      building(BuildingType.Fort, 10, 10, 0),
      building(BuildingType.MilitaryAcademy, 30, 10, 20),
      building(BuildingType.MilitaryAcademy, 14, 18, 20),
      building(BuildingType.MilitaryAcademy, 10, 10, 0),
    ],
  };
  const scratch = {};
  assert.equal(findClosestAcademy(state, 1, scratch), 3);
  assert.deepEqual(scratch, { distanceX: 4, distanceY: 8 });
});

test("the sphinx shares count the spots of each kind below the city stage", () => {
  const state = {
    city: { sphinxStage: 5 },
    monumentAnimation: {
      sphinx: [
        { tag: 2, aux: SeededWalkerType.carpenter },
        { tag: 6, aux: SeededWalkerType.carpenter },
        { tag: 4, aux: SeededWalkerType.stoneMason },
        { tag: 5, aux: SeededWalkerType.stoneMason },
        { tag: 0, aux: SeededWalkerType.stoneMason },
      ],
    },
  };
  assert.deepEqual(sphinxWorkPercentages(state), {
    carpenterPercent: 50, masonPercent: 66, carpenters: 2, carpentersDone: 1, masons: 3, masonsDone: 2,
  });
});

test("a sphinx kind without spots has a zero share and a missing registry counts nothing", () => {
  const masonsOnly = {
    city: { sphinxStage: 9 },
    monumentAnimation: { sphinx: [{ tag: 1, aux: SeededWalkerType.stoneMason }] },
  };
  assert.deepEqual(sphinxWorkPercentages(masonsOnly), {
    carpenterPercent: 0, masonPercent: 100, carpenters: 0, carpentersDone: 0, masons: 1, masonsDone: 1,
  });
  assert.deepEqual(sphinxWorkPercentages({}), {
    carpenterPercent: 0, masonPercent: 0, carpenters: 0, carpentersDone: 0, masons: 0, masonsDone: 0,
  });
});

test("the evade wait counter wraps as a signed word and keeps the boat waiting", () => {
  const walker = { shipOrder: BoatOrder.evadeWait, waitTicks: 32767 };
  assert.equal(boatEvade({}, walker, true), false);
  assert.equal(walker.waitTicks, -32768);
  assert.equal(walker.shipOrder, BoatOrder.evadeWait);
});
