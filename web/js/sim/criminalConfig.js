/**
 * The host side of the criminal spawn (native CriminalContext of game/platform/WindowsSimulation.c): the walker
 * creation, the road search around a house whose result tile becomes the walker's start, and the robber warning.
 * state.criminalConfig is read by stepCriminals (the tenth-tick check) and by the crime wave event (crimeWave).
 *
 * The scenario text kind (native scenario[4], a byte of the text record that CriminalsRobbersHaveTarget selects with
 * TextSelect(307, robber warning), which decides whether unclaimed tombs count as robber targets) is the fifth character
 * of scenarioName; the host passes that text record. The selection callback (selectText) only changes the selected text
 * and has no other effect, so the config needs none.
 */
import { createWalkerRecord } from "./walkerSpawn.js";
import { findRoadWithin } from "./walkerTypes/common.js";

/**
 * Builds the criminal config of a city.
 * @param {string} [scenarioName] text record 307 of the mission id (the record that native scenario[4] reads)
 * @returns {{scenarioName: string, robberWarning: number, roadWithin: Function, roadEntry: Function, createWalker: Function}}
 *   the config; robberWarning is filled in by the caller from the mission id
 */
export function createCriminalConfig(scenarioName = "") {
  let entry = { x: 0, y: 0 };
  return {
    scenarioName,
    robberWarning: 0,
    /** Tells whether a road lies within `radius` of the footprint; the road tile found is kept as the entry (roadX, roadY). */
    roadWithin(state, x, y, size, radius) {
      const road = findRoadWithin(state, x, y, size, radius);
      if (road) entry = road;
      return road !== null;
    },
    /** The road tile of the last successful road search. */
    roadEntry() {
      return entry;
    },
    /** Creates the criminal walker (native CreateWalker, WalkerCreate). */
    createWalker(state, owner, type, x, y, direction) {
      return createWalkerRecord(state, { type, x, y, direction, owner, maxRoamLength: 0 });
    },
  };
}
