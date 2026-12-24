/** Empty scenario sections for the tests of the editor windows. */
import { createEditorScenario } from "../js/sim/editor/scenario/scenarioState.js";

/** Section sizes of a saved scenario. */
const SECTION_BYTES = Object.freeze({
  scenario: 1592, events: 18628, empireObjects: 19600, empireRoutes: 16200, tradeLimits: 2880, resourcePrices: 288, floodplain: 36,
});

/**
 * Zero-filled sections of a scenario.
 * @returns {Object} sections by name
 */
export function emptySections() {
  return Object.fromEntries(Object.entries(SECTION_BYTES).map(([name, bytes]) => [name, { data: new Uint8Array(bytes) }]));
}

/**
 * Editor scenario over empty sections.
 * @param {Object} [state] city state
 * @returns {{sections: Object, scenario: Object}} the sections and their scenario
 */
export function emptyScenario(state = {}) {
  const sections = emptySections();
  return { sections, scenario: createEditorScenario(sections, state) };
}

/**
 * Adds a placed city to the scenario.
 * @param {Object} scenario editor scenario
 * @param {number} index object slot
 * @param {Object} fields city fields; sold and bought may be shorter than the slots
 * @returns {Object} the city
 */
export function addCity(scenario, index, { sold = [], bought = [], ...fields }) {
  const city = scenario.empire.objects[index];
  Object.assign(city, { kind: 1, inUse: 2, imageWidth: 40, imageHeight: 40 }, fields);
  sold.forEach((resource, slot) => { city.sold[slot] = resource; });
  bought.forEach((resource, slot) => { city.bought[slot] = resource; });
  return city;
}
