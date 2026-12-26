/**
 * Sphinx construction on the native walker machines: the job finder shared by the carpenter and the stonemason, the
 * work step, the stage check and the stage advance. There is no web-only walker or delivery: carpenters and stonemasons
 * are the ordinary walkers of their guilds (monumentBuilders.js) and call these functions where the native walkers call
 * their sphinx hooks.
 * Original owners: game/monuments/LaborerJobs.c (SphinxFindWorkForWalker), game/monuments/SphinxWork.c
 * (SphinxAdvanceStage, SphinxCheckStageDone, SphinxWalkerWorkTick), game/rendering/MonumentSpotAnimation.c
 * (SphinxResetWorkSpots) and game/assets/SpriteLibraries.c (SphinxLoadStageLibraries).
 *
 * The stage is the city's sphinxStage (1 when placed, 0 when none, at most 16). A spot binding of the registry
 * (monumentRegistry.js) holds stage in tag, walker type in aux and the initial work in initialWorkRemaining.
 *
 * Open: the stage libraries (sphinxStageLibraries) are returned, but the renderer has no consumer that swaps the sphinx
 * pictures for them; the sphinx is not placeable in the web yet (no sphinx part table), so only a saved sphinx reaches
 * these functions; the completion message at stage 16 is posted by monumentCompletion.js.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { monumentSpotStart, MonumentSpotMode } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";
import { SeededWalkerType } from "./seededMonumentWork.js";
import { loadSpriteLibrarySlot } from "./spriteSlots.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Parts of the sphinxes. */
const SPHINX_PARTS = typeGroup((type) => type === BuildingType.Sphinx);

/** Number of work spots of the sphinx (native SphinxWorkSpotCount). */
export const SPHINX_WORK_SPOT_COUNT = 22;
/** Last stage of the sphinx (native SphinxAdvanceStage bound). */
export const SPHINX_LAST_STAGE = 16;

/** Libraries of the sphinx stages 0 to 16 for the three picture slots (native sphinxStageLibraryNames). */
export const SPHINX_STAGE_LIBRARIES = Object.freeze([
  ["SPHINX1A", "SPHINX1B", "SPHINX1C"], ["SPHINX1A", "SPHINX1B", "SPHINX1C"],
  ["SPHINX2A", "SPHINX1B", "SPHINX1C"], ["SPHINX2A", "SPHINX2B", "SPHINX1C"],
  ["SPHINX2A", "SPHINX2B", "SPHINX2C"], ["SPHINX3A", "SPHINX2B", "SPHINX2C"],
  ["SPHINX3A", "SPHINX3B", "SPHINX2C"], ["SPHINX3A", "SPHINX3B", "SPHINX3C"],
  ["SPHINX4A", "SPHINX3B", "SPHINX3C"], ["SPHINX4A", "SPHINX4B", "SPHINX3C"],
  ["SPHINX4A", "SPHINX4B", "SPHINX4C"], ["SPHINX5A", "SPHINX4B", "SPHINX4C"],
  ["SPHINX5A", "SPHINX5B", "SPHINX4C"], ["SPHINX5A", "SPHINX5B", "SPHINX5C"],
  ["SPHINX6A", "SPHINX5B", "SPHINX5C"], ["SPHINX6A", "SPHINX6B", "SPHINX5C"],
  ["SPHINX6A", "SPHINX6B", "SPHINX6C"],
].map((row) => Object.freeze(row)));
/** Fixed fourth sphinx library (native sphinxFixedLibraryName). */
export const SPHINX_FIXED_LIBRARY = "SPHINX1D";

/**
 * Carpenter and mason shares of the sphinx and their spot counts (native SphinxGetWorkPercentages). A spot is done when
 * its stage is below the city's stage; every spot that is not a carpenter's counts as a mason's. The native table holds
 * 22 spots. A share with no spots of its kind is 0 (the native division by zero has no defined result).
 * @param {Object} state city state with city.sphinxStage and monumentAnimation.sphinx
 * @returns {{carpenterPercent: number, masonPercent: number, carpenters: number, carpentersDone: number,
 *   masons: number, masonsDone: number}} the shares and counts
 */
export function sphinxWorkPercentages(state) {
  const stage = state.city?.sphinxStage ?? 0;
  const rows = (state.monumentAnimation?.sphinx ?? []).slice(0, SPHINX_WORK_SPOT_COUNT);
  const carpenters = rows.filter((spot) => spot.aux === SeededWalkerType.carpenter);
  const masons = rows.filter((spot) => spot.aux !== SeededWalkerType.carpenter);
  const carpentersDone = carpenters.filter((spot) => spot.tag < stage).length;
  const masonsDone = masons.filter((spot) => spot.tag < stage).length;
  const share = (done, count) => (count === 0 ? 0 : Math.trunc((done * 100) / count));
  return {
    carpenterPercent: share(carpentersDone, carpenters.length),
    masonPercent: share(masonsDone, masons.length),
    carpenters: carpenters.length,
    carpentersDone,
    masons: masons.length,
    masonsDone,
  };
}

/**
 * Libraries a sphinx stage loads into its four picture slots (native SphinxLoadStageLibraries: slots 5, 6, 7 and 8).
 * @param {number} stage sphinx stage, 0 to 16
 * @returns {string[]} the four library names, slot 5 first
 */
export function sphinxStageLibraries(stage) {
  return [...SPHINX_STAGE_LIBRARIES[stage], SPHINX_FIXED_LIBRARY];
}

/** First sprite library slot of the sphinx pictures (native SphinxLoadStageLibraries loads slots 5 to 8). */
const SPHINX_FIRST_SLOT = 5;

/**
 * Loads the libraries of a sphinx stage into their slots (native SphinxLoadStageLibraries).
 * @param {Object} context game context with runtimeImages and imageTags
 * @param {number} stage sphinx stage, 0 to 16
 * @returns {void}
 */
export function loadSphinxStageLibraries(context, stage) {
  sphinxStageLibraries(stage).forEach((name, index) => loadSpriteLibrarySlot(context, SPHINX_FIRST_SLOT + index, name));
}

/**
 * Spot bindings of the sphinx in the registry.
 * @param {Object} state city state with monumentAnimation
 * @returns {Array<{spot: Object, tag: number, aux: number, initialWorkRemaining: number}>} the bindings, empty without a registry
 */
function sphinxBindings(state) {
  return state.monumentAnimation?.sphinx ?? [];
}

/**
 * Resets the sphinx work spots (native SphinxResetWorkSpots): no walker, the start sequence idle, the initial work.
 * @param {Object} state city state with monumentAnimation and crtRandom
 * @returns {void}
 */
export function sphinxResetWorkSpots(state) {
  const registry = state.monumentAnimation;
  if (!registry) return;
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  for (const binding of sphinxBindings(state).slice(0, SPHINX_WORK_SPOT_COUNT)) {
    binding.spot.walkerId = 0;
    monumentSpotStart(binding.spot, MonumentSpotMode.idle, registry.scripts ?? [], state.crtRandom);
    binding.spot.workRemaining = binding.initialWorkRemaining;
  }
}

/**
 * The sphinx job finder of the carpenter and the stonemason (native SphinxFindWorkForWalker): when a spot of the current
 * stage is free for the walker type and has work left, the first sphinx record in use is the target and the walker goes to
 * its road access. The spot is not claimed here.
 * @param {Object} state city state with buildings, city.sphinxStage and monumentAnimation
 * @param {Object} walker walker record
 * @returns {number} the sphinx record id, or 0 when there is no job
 */
export function sphinxFindWork(state, walker) {
  const stage = state.city?.sphinxStage ?? 0;
  const bindings = sphinxBindings(state);
  let free = false;
  for (let index = 0; index < SPHINX_WORK_SPOT_COUNT && index < bindings.length; index++) {
    const entry = bindings[index];
    if (entry.spot.walkerId === 0 && entry.tag === stage && entry.aux === walker.type && entry.spot.workRemaining > 0) {
      free = true;
      break;
    }
  }
  if (!free) return 0;
  const buildings = state.buildings;
  for (const id of buildingIdsOf(state, SPHINX_PARTS)) {
    const record = buildings[id];
    if (record && record.state === BuildingState.InUse && record.buildingType === BuildingType.Sphinx) {
      walker.destinationX = record.roadAccessX;
      walker.destinationY = record.roadAccessY;
      walker.destinationGridOffset = record.gridOffset;
      walker.routeProgress = 0;
      return id;
    }
  }
  return 0;
}

/**
 * Advances the sphinx one stage (native SphinxAdvanceStage): only while the stage is above 0 and below 16, and loads the
 * libraries of the new stage into the picture slots.
 * @param {Object} state city state with city.sphinxStage and, for the pictures, spriteSlotContext
 * @returns {void}
 */
export function sphinxAdvanceStage(state) {
  const stage = state.city.sphinxStage;
  if (stage === 0 || stage >= SPHINX_LAST_STAGE) return;
  state.city.sphinxStage = stage + 1;
  if (state.spriteSlotContext) loadSphinxStageLibraries(state.spriteSlotContext, stage + 1);
}

/**
 * Advances the sphinx when no spot of the current stage has work left (native SphinxCheckStageDone).
 * @param {Object} state city state with city.sphinxStage and monumentAnimation
 * @returns {void}
 */
export function sphinxCheckStageDone(state) {
  const stage = state.city.sphinxStage;
  const bindings = sphinxBindings(state);
  for (let index = 0; index < SPHINX_WORK_SPOT_COUNT && index < bindings.length; index++) {
    if (bindings[index].tag === stage && bindings[index].spot.workRemaining > 0) return;
  }
  sphinxAdvanceStage(state);
}

/**
 * Work step of a walker at the sphinx (native SphinxWalkerWorkTick): the walker holds one spot of the current stage and
 * counts its work down; when the stage has no work left the sphinx advances. A walker holding a spot of another stage, or
 * finding none, takes the next action at once.
 * @param {Object} state city state with city.sphinxStage, monumentAnimation and crtRandom
 * @param {Object} walker carpenter or stonemason record
 * @param {number} nextAction action state the walker takes when released
 * @returns {void}
 */
export function sphinxWalkerWorkTick(state, walker, nextAction) {
  const stage = state.city.sphinxStage;
  const bindings = sphinxBindings(state);
  const count = Math.min(SPHINX_WORK_SPOT_COUNT, bindings.length);
  walker.isGhost = 1;
  let entry = null;
  for (let index = 0; index < count; index++) {
    if (bindings[index].spot.walkerId === walker.id) {
      if (bindings[index].tag !== stage) {
        walker.actionState = nextAction;
        return;
      }
      entry = bindings[index];
      break;
    }
  }
  if (!entry) {
    for (let index = 0; index < count; index++) {
      const candidate = bindings[index];
      if (candidate.spot.walkerId === 0 && candidate.tag === stage && candidate.aux === walker.type
        && candidate.spot.workRemaining > 0) {
        entry = candidate;
        break;
      }
    }
    if (!entry) {
      walker.actionState = nextAction;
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
  sphinxCheckStageDone(state);
  walker.actionState = nextAction;
}
