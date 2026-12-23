// Tests for the flood prediction message (flood.js), the monthly trade statistics (calendarSteps.js) and the empire
// city records (empire.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { createFloodWorld, floodSettingsDefaults, floodPredictionNotification, FloodState } from "../js/sim/flood.js";
import { createMessageQueue, MessageId } from "../js/sim/cityMessages.js";
import { updateYearlyTradeStats } from "../js/sim/calendarSteps.js";
import { decodeEmpireCities, CITY_RECORD_BYTES, CITY_RECORD_COUNT } from "../js/sim/empire.js";

/**
 * Builds a state whose flood has ended with the given settings quality.
 * @param {number} quality settings quality
 * @param {boolean} osirisEnabled whether the Osiris god is enabled
 * @returns {Object} city state
 */
function endedFlood(quality, osirisEnabled) {
  const flood = createFloodWorld();
  flood.hasFloodplain = true;
  flood.state = FloodState.Ended;
  flood.settings = { ...floodSettingsDefaults(), quality };
  return {
    flood, city: { templeComplexPlaced: 0 }, godConfig: { godStatus: [osirisEnabled ? 1 : 0] },
    cityMessages: createMessageQueue(), eventPopup: 0, year: 1, month: 1,
  };
}

/**
 * Message id of the newest posted message.
 * @param {Object} state city state
 * @returns {number} the message id
 */
function newestMessage(state) {
  return state.cityMessages.records[state.cityMessages.newestIndex].type;
}

test("the flood prediction names the quality class and raises the event popup", () => {
  const cases = [[0, MessageId.NilometerPredictionNoInundation], [20, MessageId.NilometerPredictionPoor],
    [40, MessageId.NilometerPredictionMediocre], [60, MessageId.NilometerPredictionGood],
    [80, MessageId.NilometerPredictionExcellent], [100, MessageId.NilometerPredictionPerfect]];
  for (const [quality, message] of cases) {
    const state = endedFlood(quality, false);
    floodPredictionNotification(state);
    assert.equal(newestMessage(state), message, `quality ${quality}`);
    assert.equal(state.eventPopup, 1);
  }
});

test("the flood prediction uses the Osiris texts of the poor and mediocre classes when the god is enabled", () => {
  const poor = endedFlood(20, true);
  floodPredictionNotification(poor);
  assert.equal(newestMessage(poor), MessageId.NilometerPredictionPoorOsiris);
  const mediocre = endedFlood(40, true);
  floodPredictionNotification(mediocre);
  assert.equal(newestMessage(mediocre), MessageId.NilometerPredictionMediocreOsiris);
});

test("the flood prediction stays silent unless the flood ended on a floodplain map", () => {
  const rising = endedFlood(60, false);
  rising.flood.state = FloodState.Rising;
  floodPredictionNotification(rising);
  assert.equal(rising.cityMessages.messagesUsed, 0);
  const dry = endedFlood(60, false);
  dry.flood.hasFloodplain = false;
  floodPredictionNotification(dry);
  assert.equal(dry.cityMessages.messagesUsed, 0);
  assert.equal(dry.eventPopup, 0);
});

test("the monthly trade statistics roll the accumulators into the previous year", () => {
  const actives = new Array(36).fill(0);
  actives[8] = 5;
  actives[7] = 3;
  const state = { serviceActives: actives, city: { importsAccumulator: 11, exportsAccumulator: 22, importsCurrentYear: 1, exportsCurrentYear: 2 } };
  updateYearlyTradeStats(state);
  assert.deepEqual(
    [state.city.importsCurrentYear, state.city.importsPreviousYear, state.city.importsAccumulator],
    [5, 11, 0]);
  assert.deepEqual(
    [state.city.exportsCurrentYear, state.city.exportsPreviousYear, state.city.exportsAccumulator],
    [3, 22, 0]);
});

test("the empire city records give the used flag and the route id of every record", () => {
  const data = new Uint8Array(CITY_RECORD_BYTES * CITY_RECORD_COUNT);
  data[CITY_RECORD_BYTES * 2] = 1;
  data[CITY_RECORD_BYTES * 2 + 4] = 7;
  const cities = decodeEmpireCities(data);
  assert.equal(cities.length, CITY_RECORD_COUNT);
  const { inUse, routeId, isOpen, mapObject } = cities[2];
  assert.deepEqual([inUse, routeId, isOpen, mapObject], [1, 7, 0, 0]);
});
