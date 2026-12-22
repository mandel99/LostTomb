/**
 * The worker-active test of the mausoleum and the sun temple parts (native ComplexWorker with its wrappers
 * MausoleumMonumentWorkerActive and SunTempleMonumentWorkerActive, game/monuments/ComplexProgress.c). A part whose
 * worker is gone or does something else is released (monumentWorkerId cleared).
 */
import { BuildingType } from "./buildMenu.js";
import { WalkerState } from "./cityState.js";
import { SledWalkerType } from "./sledWalkers.js";

/** Walker type ids (walker/WalkerTypeIds.h: Laborer, Carpenter, StoneMason). */
const LABORER_TYPE = SledWalkerType.laborer;
const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;

/** Action states read by the test (walker/WalkerActionIds.h). */
const Action = Object.freeze({
  onFerry: 6,
  waitingForFerry: 7,
  /* Carpenter and stonemason: going to the site, working; stonemason: waiting. */
  goingToSite: 9,
  carpenterWorking: 10,
  stonemasonWaiting: 10,
  stonemasonWorking: 11,
  laborerGoingToStorage: 15,
  laborerAtStorage: 16,
  laborerHaulingToSunTemple: 23,
  laborerWorkingSunTemple: 25,
  laborerHaulingToMausoleum: 26,
  laborerWorkingMausoleum: 28,
});

/**
 * Tells whether the walker that holds a mausoleum part still does the work (native MausoleumMonumentWorkerActive): a
 * carpenter or stonemason on its way, waiting or working, a laborer fetching, hauling or working. A held part whose walker is
 * gone or does something else is released.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId mausoleum part id
 * @returns {boolean} true while an active walker holds the part
 */
export function mausoleumWorkerActive(state, buildingId) {
  return complexWorkerActive(state, buildingId, true);
}

/**
 * Tells whether the walker that holds a sun temple part still does the work (native SunTempleMonumentWorkerActive): the
 * same test as the mausoleum with the sun temple laborer actions, for any part type. A held part whose walker is gone or
 * does something else is released.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId sun temple part id
 * @returns {boolean} true while an active walker holds the part
 */
export function sunTempleWorkerActive(state, buildingId) {
  return complexWorkerActive(state, buildingId, false);
}

/**
 * Shared worker test of the mausoleum and the sun temple (native ComplexWorker of ComplexProgress.c).
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId part id
 * @param {boolean} mausoleum true for the mausoleum test (the part must be a mausoleum part), false for the sun temple
 * @returns {boolean} true while an active walker holds the part
 */
function complexWorkerActive(state, buildingId, mausoleum) {
  const part = state.buildings[buildingId];
  if (!part) return false;
  if (mausoleum && part.buildingType !== BuildingType.Mausoleum) return false;
  if (!part.monumentWorkerId) return false;
  const first = mausoleum ? Action.laborerHaulingToMausoleum : Action.laborerHaulingToSunTemple;
  const last = mausoleum ? Action.laborerWorkingMausoleum : Action.laborerWorkingSunTemple;
  const walker = state.walkers[part.monumentWorkerId];
  if (walker && walker.state !== WalkerState.Unused) {
    let action = walker.actionState;
    if (action === Action.onFerry || action === Action.waitingForFerry) action = walker.actionStateBeforeWait;
    if (walker.type === CARPENTER_TYPE && (action === Action.goingToSite || action === Action.carpenterWorking)) return true;
    if (walker.type === STONEMASON_TYPE
      && (action === Action.goingToSite || action === Action.stonemasonWaiting || action === Action.stonemasonWorking)) return true;
    if (walker.type === LABORER_TYPE
      && (action === Action.laborerGoingToStorage || action === Action.laborerAtStorage
        || (action >= first && action <= last))) return true;
  }
  part.monumentWorkerId = 0;
  return false;
}
