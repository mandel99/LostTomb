/**
 * Monument sites: the stone a monument still needs, the completion check (one completed monument per tick) and the
 * pyramid speedup flag. A site is {buildingId, kind, stoneNeeded, stoneDelivered, complete}; the list is
 * state.monumentSites and completed sites are also recorded in state.completedMonuments (building ids).
 * Original owners: game/platform/WindowsSimulation.c (MonumentsStep, TickStepMonuments, and the pyramid step
 * TickStepPyramids), game/monuments/* (MonumentCheckCompletionLive), game/scenario/SavedGameStateRead.c
 * (pyramidSpeedupActive is set while the speedup countdown is above zero).
 * The laborers and sled pullers that deliver the stone are pyramidStoneSleds.js and laborerWalkers.js; the completion
 * message of the finished monuments is checked by monumentCompletion.js. The pyramid
 * tick of the speedup (TickStepPyramids) is stepPyramids in simulationTick.js.
 */

/** Kinds of monument site, one per construction family in game/monuments (names are internal to the web port). */
export const MonumentKind = Object.freeze({
  pyramid: "pyramid",
  mastaba: "mastaba",
  obelisk: "obelisk",
  sphinx: "sphinx",
  sunTemple: "sunTemple",
  mausoleum: "mausoleum",
  templeComplex: "templeComplex",
  lighthouse: "lighthouse",
  royalTomb: "royalTomb",
  abuSimbel: "abuSimbel",
  caesareum: "caesareum",
  library: "library",
});

/**
 * Creates a monument site with no stone delivered yet.
 * @param {number} buildingId building id of the monument
 * @param {string} kind a MonumentKind value
 * @param {number} stoneNeeded stone the monument needs to be finished (must be positive)
 * @returns {{buildingId: number, kind: string, stoneNeeded: number, stoneDelivered: number, complete: boolean}} the site
 */
export function createMonumentSite(buildingId, kind, stoneNeeded) {
  if (!(stoneNeeded > 0)) throw new RangeError("stoneNeeded must be positive");
  return { buildingId, kind, stoneNeeded, stoneDelivered: 0, complete: false };
}

/**
 * Adds stone to a site, never more than the site still needs.
 * @param {{stoneNeeded: number, stoneDelivered: number, complete: boolean}} site monument site
 * @param {number} amount stone offered
 * @returns {number} the stone accepted
 */
export function deliverStone(site, amount) {
  if (site.complete || !(amount > 0)) return 0;
  const accepted = Math.min(amount, site.stoneNeeded - site.stoneDelivered);
  site.stoneDelivered += accepted;
  return accepted;
}

/**
 * Tells whether a site has all its stone but is not yet marked complete.
 * @param {{stoneNeeded: number, stoneDelivered: number, complete: boolean}} site monument site
 * @returns {boolean} true when the completion check should finish the site
 */
export function monumentIsReady(site) {
  return !site.complete && site.stoneDelivered >= site.stoneNeeded;
}

/**
 * Monument tick (TickStepMonuments): finishes at most one ready site, in list order, and records it.
 * @param {Object} state city state with monumentSites
 * @returns {Object|null} the site completed this tick, or null
 */
export function stepMonuments(state) {
  const sites = state.monumentSites ?? [];
  const site = sites.find(monumentIsReady);
  if (!site) return null;
  site.complete = true;
  state.completedMonuments ??= [];
  state.completedMonuments.push(site.buildingId);
  return site;
}

/**
 * Countdown of the pyramid speedup (CityTickPhase CountDown on pyramidCountdown): one step down while above zero;
 * reaching zero clears the speedup flag.
 * @param {Object} state city state with pyramidSpeedupCountdown and pyramidSpeedupActive
 * @returns {void}
 */
export function advancePyramidSpeedupCountdown(state) {
  const countdown = state.pyramidSpeedupCountdown ?? 0;
  if (countdown > 0 && countdown - 1 === 0) state.pyramidSpeedupActive = 0;
  if (countdown > 0) state.pyramidSpeedupCountdown = countdown - 1;
}
