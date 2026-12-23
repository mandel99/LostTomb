// Tests for the farm port (js/sim/farms.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateFarms } from "../js/sim/industrySpawn.js";
import { farmGrow, farmHarvestLoads, warnFoodStorage, isFloodplainFarm, FARM_MAX_PROGRESS } from "../js/sim/farms.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * Builds a state with one farm at id 1 and optional overrides.
 * @param {Object} farm building fields overriding the defaults
 * @param {Object} overrides state fields
 * @returns {Object} city state
 */
function makeState(farm = {}, overrides = {}) {
  return {
    day: 0,
    buildings: [undefined, {
      state: 1, buildingType: BuildingType.GrainFarm, x: 0, y: 0, gridOffset: 0, subtype: 0, housesCovered: 1,
      farmProgress: 0, industryCurseDays: 0, numWorkers: 0, assignedWalkerCount: 0, farmLaborDays: 0,
      farmLaborerId: 0, storedAmount: 0, secondaryResourceModel: 0, secondaryInputStock: 0, resourceId: 1, ...farm,
    }],
    walkers: [undefined],
    grids: { terrain: [0], footprint: [0] },
    cropHarvestEnabled: [true, true, true, true, true, true, true, true, true, true],
    flood: { state: 6 },
    ...overrides,
  };
}

test("a farm grows by its capacity and is capped at the maximum progress", () => {
  const state = makeState({ farmProgress: FARM_MAX_PROGRESS - 10 }, {
    farmHooks: { farmCapacity: () => 25 },
  });
  assert.equal(farmGrow(state, 1), 1);
  assert.equal(state.buildings[1].farmProgress, FARM_MAX_PROGRESS);
});

test("a non-farm building does not grow", () => {
  const state = makeState({ buildingType: BuildingType.Granary });
  assert.equal(farmGrow(state, 1), 0);
});

test("a farm under an industry curse counts the curse down without growing", () => {
  const state = makeState({ industryCurseDays: 2, farmProgress: 7 }, { farmHooks: { farmCapacity: () => 99 } });
  assert.equal(farmGrow(state, 1), 1);
  assert.equal(state.buildings[1].industryCurseDays, 1);
  assert.equal(state.buildings[1].farmProgress, 7);
});

test("a normal farm harvests on day 0 with loads of growth times 8 and costs 80 fertility without water", () => {
  let fertility = null;
  const state = makeState({}, {
    farmHooks: {
      growthPercentage: () => 10,
      reduceFertility: (_s, _id, cost) => { fertility = cost; },
    },
  });
  assert.equal(farmHarvestLoads(state, 1), 80);
  assert.equal(fertility, 80);
});

test("a farm does not harvest on other days", () => {
  const state = makeState({}, { farmHooks: { growthPercentage: () => 10 } });
  state.day = 3;
  assert.equal(farmHarvestLoads(state, 1), 0);
});

test("a floodplain farm harvests only while the flood is imminent and doubles under Osiris", () => {
  const state = makeState({}, { farmHooks: { growthPercentage: () => 1, isOnFloodplain: () => true } });
  assert.equal(farmHarvestLoads(state, 1), 0, "no harvest outside the imminent flood");
  state.flood.state = 1;
  (state.city ??= {}).osirisDoubleFarmYield = true;
  assert.equal(farmHarvestLoads(state, 1), 16);
  assert.equal(state.osirisDoubleYieldUsed, true);
});

test("updateFarms sends a cart with the loads of a floodplain farm with road access on day 7 while the flood is imminent", () => {
  const state = makeState({ x: 10, y: 10 }, { farmHooks: { growthPercentage: () => 2, isOnFloodplain: () => true } });
  /* A road tile beside the farm gives the road access that the walker generation checks live (flag 64 is the road). */
  state.grids = { terrain: new Uint32Array(228 * 228), footprint: new Uint8Array(228 * 228) };
  for (let tile = 0; tile < 228 * 228; tile += 1) if (tile % 228 === 9) state.grids.terrain[tile] = 64;
  state.walkers = [undefined, ...Array.from({ length: 4 }, () => ({ state: 0 }))];
  state.day = 7;
  state.flood.state = 1;
  const deliveries = updateFarms(state);
  assert.deepEqual(deliveries, [{ buildingId: 1, loads: 16 }]);
  const farm = state.buildings[1];
  assert.equal(state.walkers[farm.walkerId].carriedAmount, 16);
  assert.equal(state.walkers[farm.walkerId].waitTicks, 30);
  assert.equal(state.walkers[farm.shipwrightBoatId].carriedAmount, 100, "a grain farm also sends a straw cart");
  assert.equal(state.walkers[farm.shipwrightBoatId].resourceId, 9);
});

test("updateFarms asks no farm without road access or with a delivery cart out", () => {
  const state = makeState({}, { farmHooks: { growthPercentage: () => 2, isOnFloodplain: () => true } });
  state.day = 7;
  state.flood.state = 1;
  assert.deepEqual(updateFarms(state), []);
});

test("the food warning reports a gap of over 50 and a gap of over 3200 with the larger message", () => {
  const shown = [];
  const hooks = {
    isOnFloodplain: () => true,
    expectedProduce: () => 500,
    growthPercentage: () => 0,
    showWarning: (_s, message) => shown.push(message),
  };
  warnFoodStorage(makeState({}, { farmHooks: hooks }));
  assert.deepEqual(shown, [205], "500 * 8 = 4000 is above the 3200 gap");
  shown.length = 0;
  hooks.expectedProduce = () => 0;
  warnFoodStorage(makeState({}, { farmHooks: hooks }));
  assert.deepEqual(shown, [204], "the 800 floor is above the 50 gap");
});

test("a grain farm is a floodplain farm only on floodplain tiles", () => {
  const state = makeState({}, { farmHooks: { isOnFloodplain: () => false } });
  assert.equal(isFloodplainFarm(state, 1), false);
});
