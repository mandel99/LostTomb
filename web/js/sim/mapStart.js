/**
 * The steps of a new game on a scenario map that run on the loaded map, in the native order (the final steps of
 * ScenarioLoadMap, game/scenario/ScenarioLoadMap.c; MapLoadResetLive, game/scenario/MapLoadResetLive.c; the tail of
 * ScenarioInitCustom, game/scenario/ScenarioInitCustom.c). newGame.js builds the chunks of such a game and the city screen
 * loads them like a saved game; a new map then gets these steps where a loaded game gets the repairs of a load
 * (SavedGameInitialize), which the original does not run for a new map.
 *
 *  1. prepareMapStart, once the map grids are loaded: the invasion points, the fish of the fishing points, the herds, then
 *     the part of MapLoadResetLive that works on the city (the shrubs, the growth grid, the scenario events, the festival
 *     square, the warship wharves, the known goods).
 *  2. The screen draws the map, builds the native settlements and the routing grids.
 *  3. finishMapStart: the vegetation pass of MapLoadResetLive and the river effects of ScenarioInitCustom (the seagulls and the
 *     river boats).
 *
 * The vegetation pass is the tick step with every tile fully grown: it draws no random value and, with no gatherer at work,
 * searches no route, so its place among the steps does not change what it leaves (the present flags of trees and reeds).
 */
import { resetScenarioEvent } from "./events.js";
import { stepVegetationGrowth } from "./vegetationGrowth.js";
import { initializeHerds, spawnFishingPointFish, spawnRiverEffects } from "./mapStartWalkers.js";
import { dropOutsideInvasionPoints } from "./loadRepairs.js";
import { countActiveWarshipWharves } from "./constructionRequirements.js";
import { shrubsToTrees } from "./savedGameImages.js";
import { attachSurfaceBounds } from "./surfaceBounds.js";
import { revalidateWaterImages } from "./waterRevalidation.js";

/** Growth value of a fully grown tile; MapLoadResetLive fills the growth grid with it. */
const FULLY_GROWN = 255;
/** Maps older than this version get their floodplain, fertility and deep water computed again. */
const WATER_REVALIDATION_VERSION = 145;
/** Place of a festival square that is not built. */
const NO_SQUARE = -1;

/**
 * Applies the part of MapLoadResetLive that works on the loaded city: the shrubs of the map become trees, a map of an older
 * version gets its floodplain, fertility and deep water computed again, every tile of the
 * growth grid is fully grown, the scenario events are reset with the game generator and the earthquake point of the
 * scenario, no festival square is placed, the warship wharves are counted and the player has seen no food and no goods yet.
 * @param {Object} state city state with grids, scenarioEvents, rng, city and buildings
 * @param {number} [mapVersion] version word of the map file
 * @returns {void}
 */
export function resetLoadedMap(state, mapVersion) {
  const grids = state.grids;
  if (grids?.terrain) {
    attachSurfaceBounds(grids, state);
    shrubsToTrees(grids);
    if (mapVersion < WATER_REVALIDATION_VERSION) revalidateWaterImages(state);
  }
  grids?.variation?.fill(FULLY_GROWN);
  if (state.rng) {
    for (const event of state.scenarioEvents ?? []) resetScenarioEvent(event, state.rng, state.earthquakeEntry ?? null);
  }
  const city = state.city;
  city.festivalSquarePlaced = 0;
  city.festivalSquareX = NO_SQUARE;
  city.festivalSquareY = NO_SQUARE;
  state.warshipWharfCount = countActiveWarshipWharves(state);
  city.foodKnown?.fill(0);
  city.resourceKnown?.fill(0);
}

/**
 * Runs the first steps of a new game on a map once its grids are loaded (see the file header): the invasion points outside
 * the map, the fish, the herds and the reset of the loaded map.
 * @param {Object} state city state after attachHostConfig, with the map grids
 * @param {number} [mapVersion] version word of the map file
 * @returns {void}
 */
export function prepareMapStart(state, mapVersion) {
  dropOutsideInvasionPoints(state);
  spawnFishingPointFish(state);
  initializeHerds(state);
  resetLoadedMap(state, mapVersion);
}

/**
 * Runs the last steps of a new game on a map once the map is drawn and the routing grids stand (see the file header): the
 * vegetation pass, then the seagulls of the fishing points and the boats of a river with traffic.
 * @param {Object} state city state with the routing grids
 * @param {{riverTraffic: boolean}} scenario the river flag of the scenario
 * @returns {void}
 */
export function finishMapStart(state, { riverTraffic }) {
  stepVegetationGrowth(state);
  spawnRiverEffects(state, riverTraffic);
}
