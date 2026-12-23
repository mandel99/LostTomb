// Tests for the disease port (js/sim/disease.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  findPlagueHouse, changeHealth, spreadPlague, plagueSpread, decreasePlagueDistance, postDiseaseMessages, updateHouseHealth, DiseaseMessage,
} from "../js/sim/disease.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * Builds a populated house record.
 * @param {number} x tile x
 * @param {number} y tile y
 * @param {Object} fields overriding fields
 * @returns {Object} building record
 */
function house(x, y, fields = {}) {
  return {
    state: 1, buildingType: BuildingType.HouseCrudeHut, x, y, gridOffset: y * 228 + x, houseSize: 1,
    housePopulation: 10, subtype: 0, houseDiseaseState: 0, housePlagueRisk: 0, houseMalariaRisk: 0,
    housePlagueDistance: 0, houseDiseaseCountdown: 0, waterDistance: 0, marshDistance: 0, ...fields,
  };
}

/**
 * Builds a disease state on a 40 by 40 map with the houses at the given positions.
 * @param {Array<Object>} houses house records, placed at their coordinates (ids from 1)
 * @param {Object} overrides state fields
 * @returns {Object} city state
 */
function makeState(houses, overrides = {}) {
  const buildings = [undefined, ...houses];
  const buildingIds = new Array(228 * 40).fill(0);
  houses.forEach((b, i) => { buildingIds[b.gridOffset] = i + 1; });
  return {
    buildings, highestBuildingId: houses.length, mapWidth: 40, mapHeight: 40, mapOrigin: 0,
    grids: { buildingIds, random: [] },
    city: { healthRating: 50 }, month: 3, difficulty: 1,
    rng: { advance: () => ({ seed1: 0, random1_15Bit: 0 }) },
    houseModels: [{ diseaseRisk: 10, malariaRisk: 20 }],
    ...overrides,
  };
}

test("the plague house is the populated house with the highest plague risk", () => {
  const buildings = [undefined, house(1, 1, { housePlagueRisk: 30 }), house(2, 2, { housePlagueRisk: 70 }),
    house(3, 3, { housePlagueRisk: 90, housePopulation: 0 })];
  assert.equal(findPlagueHouse(buildings, 3), 2);
});

test("health changes clamp to 0..100", () => {
  assert.equal(changeHealth(95, 10), 100);
  assert.equal(changeHealth(5, -10), 0);
  assert.equal(changeHealth(50, 5), 55);
});

test("a plague radius at health 50 is two tiles, and three in autumn", () => {
  const source = house(10, 10);
  const near = house(11, 11);
  const far = house(14, 10);
  const infected = [];
  const state = makeState([source, near, far], { diseaseHooks: { infectHouse: (_s, id) => infected.push(id) } });
  spreadPlague(state, 1);
  assert.equal(near.housePlagueDistance, 1);
  assert.equal(far.housePlagueDistance, 0, "four tiles away is outside a radius of two");
  assert.deepEqual(infected, [1]);
  assert.equal(state.diseasePending, true);
  assert.equal(state.diseaseHouse, 1);
});

test("the plague spreads to houses within two tiles that have no disease yet", () => {
  const source = house(10, 10);
  const close = house(11, 10);
  const sick = house(9, 10, { houseDiseaseState: 1 });
  const infected = [];
  const state = makeState([source, close, sick], { diseaseHooks: { infectHouse: (_s, id) => infected.push(id) } });
  plagueSpread(state, 10, 10);
  assert.deepEqual(infected.sort(), [1, 2].sort());
});

test("a countdown that ends infects the house and the messages are posted once", () => {
  const h = house(5, 5, { housePlagueDistance: 1 });
  const infected = [];
  const posted = [];
  const state = makeState([h], {
    plaguePending: true, plagueHouse: 1,
    diseaseHooks: {
      infectHouse: (_s, id) => infected.push(id),
      publishMessage: (_s, message) => posted.push(message),
    },
  });
  decreasePlagueDistance(state);
  postDiseaseMessages(state);
  assert.equal(h.housePlagueDistance, 0);
  assert.deepEqual(infected, [1]);
  assert.deepEqual(posted, [DiseaseMessage.Plague]);
  decreasePlagueDistance(state);
  postDiseaseMessages(state);
  assert.deepEqual(posted, [DiseaseMessage.Plague], "the flag is cleared after posting");
});

test("a house's plague risk rises by its disease risk and the health shortfall", () => {
  const h = house(5, 5);
  const state = makeState([h], { city: { healthRating: 0 } });
  updateHouseHealth(state, 1, false);
  assert.equal(h.housePlagueRisk, 10 + 100);
});

test("the malaria risk uses the stored distances at normal difficulty", () => {
  const h = house(5, 5, { waterDistance: 1, marshDistance: 55 });
  const state = makeState([h], { city: { healthRating: 0 } });
  updateHouseHealth(state, 1, false);
  // 20 - 0 + (55 - 55) * 2 - 1 + 16 = 35
  assert.equal(h.houseMalariaRisk, 35);
});
