/**
 * The host side of the criminal spawn (native CriminalContext of game/platform/WindowsSimulation.c): the walker
 * creation, the road search around a house whose result tile becomes the walker's start, and the robber warning.
 * state.criminalConfig is read by stepCriminals (the tenth-tick check) and by the crime wave event (crimeWave).
 *
 * Not ported: the scenario text kind (native scenario[4], a byte of the currently selected text record, which decides
 * whether unclaimed tombs count as robber targets) - without a verified source it is left empty, so only stocked
 * resources give robbers a target - and the text selection callback (selectText), which only changes the selected text.
 */
import { createWalkerRecord } from "./walkerSpawn.js";
import { findRoadWithin } from "./walkerTypes/common.js";

/**
 * Builds the criminal config of a city.
 * @returns {{scenarioName: string, robberWarning: number, roadWithin: Function, roadEntry: Function, createWalker: Function}}
 *   the config; robberWarning is filled in by the caller from the mission id
 */
export function createCriminalConfig() {
  let entry = { x: 0, y: 0 };
  return {
    scenarioName: "",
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
