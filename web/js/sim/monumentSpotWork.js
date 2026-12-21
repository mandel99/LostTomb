/**
 * Work-spot step shared by the sun temple, the library and the lighthouse (native game/monuments/MonumentWorkSpots.c,
 * WalkerWorkTick and CheckStageDone for the non-caesareum kinds). A spot binding is {spot, tag, aux, initialWorkRemaining}
 * (monumentRegistry.js): tag is the monument stage that owns the spot and aux the walker type that works it.
 */
import { monumentSpotStart } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";

/**
 * Advances the monument when no spot of the current stage has work left (native CheckStageDone).
 * @param {Array<{spot: Object, tag: number}>} bindings spot bindings of the monument group
 * @param {number} stage current stage of the monument
 * @param {() => void} advance advances the stage (native AdvanceStage of the kind)
 * @returns {boolean} true when the stage advanced
 */
export function checkSpotStageDone(bindings, stage, advance) {
  if (bindings.some((entry) => entry.tag === stage && entry.spot.workRemaining > 0)) return false;
  advance();
  return true;
}

/**
 * One work step of a walker at a spot monument (native WalkerWorkTick). The walker keeps the spot it holds; a held spot of
 * another stage ends the work. Without a held spot it takes the first free spot of the stage bound to its walker type that
 * has work left, and ends its work when there is none. The spot counts one step down; the last step may advance the stage.
 * @param {Object} state city state with walkers, monumentAnimation (scripts) and crtRandom
 * @param {Object} walker walker record (isGhost is set, actionState takes the done action when the work ends)
 * @param {{bindings: Array<Object>, stage: number, advance: () => void, doneAction: number, heldFrom?: number,
 *   afterStageDone?: () => void}} work the monument group, its current stage, the stage advance and the action the walker
 *   takes when it is done; heldFrom is the first binding index of the held-spot search (the Caesareum starts it at its
 *   stage), afterStageDone runs after the last step of a spot has been checked for the stage end
 * @returns {void}
 */
export function spotWorkTick(state, walker, work) {
  walker.isGhost = 1;
  const { bindings, stage } = work;
  let entry = null;
  const held = bindings.slice(work.heldFrom ?? 0).find((candidate) => candidate.spot.walkerId === walker.id);
  if (held) {
    if (held.tag !== stage) {
      walker.actionState = work.doneAction;
      return;
    }
    entry = held;
  } else {
    entry = bindings.find((candidate) => candidate.spot.walkerId === 0 && candidate.tag === stage
      && candidate.aux === walker.type && candidate.spot.workRemaining > 0) ?? null;
    if (!entry) {
      walker.actionState = work.doneAction;
      return;
    }
  }
  const spot = entry.spot;
  if (spot.walkerId === 0) {
    spot.walkerId = walker.id;
    spot.walkerAction = walker.actionState;
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    monumentSpotStart(spot, 0, state.monumentAnimation?.scripts ?? [], state.crtRandom);
  }
  spot.workRemaining -= 1;
  if (spot.workRemaining >= 1) return;
  checkSpotStageDone(bindings, stage, work.advance);
  work.afterStageDone?.();
  walker.actionState = work.doneAction;
}
