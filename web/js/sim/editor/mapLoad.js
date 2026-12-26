/**
 * The steps the map editor runs on a map it read from a file: the native map loader with the editor mode on
 * (ScenarioLoadMap, game/scenario/ScenarioLoadMap.c), in the native order.
 *
 *  1. prepareEditorMap, once the map grids are loaded: the frame state of the match tables of the surface pictures is
 *     cleared (the table part of the grid reset the loader runs first, MapGridsClearAll), the invasion points outside the
 *     map are unset, the walker table is cleared and gets the reserved flags (WalkerReservedInitialize), a river with an entry and an exit gets its twenty
 *     boats and pieces of flotsam (the river half of FloodSpawnEffectsLive, which the editor runs whatever the river flag
 *     of the scenario says), then the map is reset like the map of a new game (MapLoadResetLive; mapStart.js).
 *  2. The screen builds the native settlements, draws the map and builds the routing grids.
 *  3. finishEditorMap: the vegetation pass of MapLoadResetLive, placed after the routing grids as in mapStart.js.
 *
 * The editor gets no fish, no herds and no seagulls: FloodSpawnWalkers, HerdsInitializeLive and the bird half of
 * FloodSpawnEffectsLive return at once in it. A new map (EditorMapReset) runs none of these steps: it only clears the walker
 * table and creates the reserved flags again, and it leaves the match tables as they are.
 */
import { dropOutsideInvasionPoints } from "../loadRepairs.js";
import { resetLoadedMap } from "../mapStart.js";
import { releaseRiverBoats } from "../mapStartWalkers.js";
import { resetMatchTables } from "../surfaceMatchTables.js";
import { stepVegetationGrowth } from "../vegetationGrowth.js";
import { createReservedFlags } from "../walkerTypes/mapFlags.js";

/** Coordinate of a river point that is not set. */
const NO_POINT = -1;

/**
 * Runs the first steps of the map loader on a map file the editor read (see the file header).
 * @param {Object} state city state of the editor after attachHostConfig, with the map grids
 * @param {number} [mapVersion] version word of the map file
 * @returns {void}
 */
export function prepareEditorMap(state, mapVersion) {
  resetMatchTables();
  dropOutsideInvasionPoints(state);
  createReservedFlags(state);
  const { riverEntryX = NO_POINT, riverEntryY = NO_POINT, riverExitX = NO_POINT, riverExitY = NO_POINT } = state.city ?? {};
  if (![riverEntryX, riverEntryY, riverExitX, riverExitY].includes(NO_POINT)) releaseRiverBoats(state, riverEntryX, riverEntryY);
  resetLoadedMap(state, mapVersion);
}

/**
 * Runs the last step of the map loader once the map is drawn and the routing grids stand: the vegetation pass.
 * @param {Object} state city state of the editor with the routing grids
 * @returns {void}
 */
export function finishEditorMap(state) {
  stepVegetationGrowth(state);
}
