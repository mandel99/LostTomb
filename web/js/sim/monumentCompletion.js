/**
 * Monument completion check (native MonumentCheckCompletionLive, game/monuments/CompletionLive.c), run once per tick in the
 * monument step. It walks the building records in id order and posts the completion message of the first monument that has
 * reached full progress and has not announced it yet: the record's shown flag is set, the event popup is raised and the
 * monument message (message id MonumentComplete, text phrases taken from the monument kind) is published. At most one message
 * is posted per call. A monument that is not finished skips the rest of its part records.
 *
 * Progress owners: pyramids use the block count of the root and the complex temple piece search (pyramidTempleWork.js), the
 * sun temple and the mausoleum use their progress reports, Abu Simbel and the Caesareum use seededProgressPercent, the library,
 * the lighthouse and the four royal tombs use the percent rules of game/monuments/BaseProgress.c below.
 *
 * A completed royal tomb redraws every tomb record (CityRefreshTombOverlay) and requests the surface refresh through
 * state.surfaceRefresh when the state has it. The percent of the tombs, the library and Abu Simbel is a
 * double-precision product, as in the native process: its float unit rounds every step to 53 bits (see x87Product.js).
 * The unused message phrase slots (the native array leaves slots after the third uninitialised) stay missing.
 */
import { BuildingState } from "./cityState.js";
import { royalTombUpdateMap } from "./royalTombImages.js";
import { isRoyalTombType } from "./royalTombProgress.js";
import { BuildingType } from "./buildMenu.js";
import { MessageId, PHRASE_COUNT, PHRASE_MISSING, publish } from "./cityMessages.js";
import { PyramidStyle, pyramidHasComplexTemple } from "./pyramidPlacement.js";
import { MASTABA_PART_COUNTS, PYRAMID_PART_COUNTS } from "./pyramidPlacementData.js";
import { pyramidMissingTemplePiece } from "./pyramidTempleWork.js";
import { sunTempleProgress } from "./sunTempleProgress.js";
import { mausoleumProgress, mausoleumPartKind, MAUSOLEUM_DONE } from "./mausoleumProgress.js";
import { MAUSOLEUM_PART_COUNT } from "./mausoleumParts.js";
import { seededProgressPercent } from "./seededMonumentWork.js";
import { ROYAL_TOMB_PART_COUNTS } from "./royalTombProgress.js";

/** Highest building record id the check walks (exclusive; native loop bound of the building table). */
const BUILDING_LIMIT = 4000;
/** Percent at which a monument counts as finished. */
const COMPLETE_PERCENT = 100;
/** Obelisk work phase that marks a finished obelisk (pyramidWorkPhase). */
const OBELISK_DONE_PHASE = 100;
/** Sphinx stage that marks a finished sphinx. */
const SPHINX_DONE_STAGE = 16;
/** Library stage of a finished library, and the scale of one stage in percent (native libraryProgressStep). */
const LIBRARY_DONE_STAGE = 21;
const LIBRARY_STAGE_STEP = 0.047619047619047616;
/** Lighthouse stage of a finished lighthouse. */
const LIGHTHOUSE_DONE_STAGE = 9;
/** Royal tomb percent: the parts counted per tomb size, and the stage total of one part (four stages). */
const TOMB_PROGRESS_PARTS = Object.freeze([9, 10, 21, 31]);
const TOMB_PART_STAGES = 4;
/** Percent above which a royal tomb counts as full (native completedThreshold). */
const TOMB_FULL_THRESHOLD = 99.900000000000006;
/** Smallest serial a small royal tomb may have to announce itself (-1 is the kept serial of a completed tomb). */
const SMALL_TOMB_MIN_SERIAL = -1;

/** Text phrase of the message body per monument kind (the title is the phrase before it). */
export const MonumentCompletionPhrase = Object.freeze({
  pyramidByStyle: Object.freeze([555, 557, 553, 551, 559]),
  sphinx: 561,
  obelisk: 563,
  sunTemple: 565,
  library: 567,
  abuSimbel: 569,
  caesareum: 571,
  lighthouse: 573,
  mausoleum: 575,
  smallTomb: 577,
  mediumTomb: 579,
  largeTomb: 581,
  grandTomb: 583,
});

/**
 * Percent of a royal tomb (native RoyalTombProgress): the sum of the stages of the first parts of the tomb scaled so that
 * every part at the last stage gives 100; a value above the full threshold counts as 100.
 * @param {Array<Object>} buildings building records
 * @param {number} id id of any part of the tomb
 * @param {number} sizeIndex 0 small, 1 medium, 2 large, 3 grand
 * @returns {number} the percent, 0 to 100
 */
export function royalTombPercent(buildings, id, sizeIndex) {
  const root = id - (buildings[id].subtype ?? 0);
  const count = TOMB_PROGRESS_PARTS[sizeIndex];
  let sum = 0;
  for (let part = root; part < root + count; part += 1) sum += buildings[part]?.royalTombProgress ?? 0;
  const value = (100 / (count * TOMB_PART_STAGES)) * sum;
  return value > TOMB_FULL_THRESHOLD ? 100 : Math.trunc(value);
}

/**
 * Percent of a library (native LibraryProgress): its stage scaled over the 21 stages, 100 at the last stage.
 * @param {Array<Object>} buildings building records
 * @param {number} id id of any part of the library
 * @returns {number} the percent
 */
export function libraryPercent(buildings, id) {
  const stage = buildings[id - (buildings[id].subtype ?? 0)].monumentStage ?? 0;
  return stage === LIBRARY_DONE_STAGE ? COMPLETE_PERCENT : Math.trunc(stage * LIBRARY_STAGE_STEP * 100);
}

/**
 * Percent of a lighthouse (native LighthouseProgress): ten percent per stage from five, 100 at the last stage.
 * @param {Array<Object>} buildings building records
 * @param {number} id id of any part of the lighthouse
 * @returns {number} the percent
 */
export function lighthousePercent(buildings, id) {
  const stage = buildings[id - (buildings[id].subtype ?? 0)].monumentStage ?? 0;
  return stage === LIGHTHOUSE_DONE_STAGE ? COMPLETE_PERCENT : (stage * 5 + 5) * 2;
}

/**
 * Rows of the complex monuments the check handles after the pyramid, the obelisk and the sphinx: the progress, the record
 * property of the shown flag, the number of further records to skip (part count minus one), the phrase and the royal tomb
 * index (-1 when the monument is no royal tomb).
 */
export const COMPLEX_ROWS = Object.freeze({
  [BuildingType.SunTemple]: { progress: (b, id, state) => sunTempleProgress(b, id, state).percent, flag: "complexCompletionShown", skip: 99, phrase: MonumentCompletionPhrase.sunTemple, tomb: -1 },
  [BuildingType.Mausoleum]: { progress: (b, id, state) => mausoleumProgress(b, id, state).percent, flag: "mausoleumCompletionShown", skip: 115, phrase: MonumentCompletionPhrase.mausoleum, tomb: -1 },
  [BuildingType.AlexandriaLibrary]: { progress: libraryPercent, flag: "complexCompletionShown", skip: 24, phrase: MonumentCompletionPhrase.library, tomb: -1 },
  [BuildingType.Caesareum]: { progress: (b, id) => seededProgressPercent(b[id - (b[id].subtype ?? 0)]), flag: "complexCompletionShown", skip: 8, phrase: MonumentCompletionPhrase.caesareum, tomb: -1 },
  [BuildingType.Lighthouse]: { progress: lighthousePercent, flag: "complexCompletionShown", skip: 1, phrase: MonumentCompletionPhrase.lighthouse, tomb: -1 },
  [BuildingType.AbuSimbel]: { progress: (b, id) => seededProgressPercent(b[id - (b[id].subtype ?? 0)]), flag: "abuSimbelCompletionShown", skip: 15, phrase: MonumentCompletionPhrase.abuSimbel, tomb: -1 },
  [BuildingType.SmallRoyalTomb]: { progress: (b, id) => royalTombPercent(b, id, 0), flag: "royalTombCompletionShown", skip: ROYAL_TOMB_PART_COUNTS[BuildingType.SmallRoyalTomb] - 1, phrase: MonumentCompletionPhrase.smallTomb, tomb: 0 },
  [BuildingType.MediumRoyalTomb]: { progress: (b, id) => royalTombPercent(b, id, 1), flag: "royalTombCompletionShown", skip: ROYAL_TOMB_PART_COUNTS[BuildingType.MediumRoyalTomb] - 1, phrase: MonumentCompletionPhrase.mediumTomb, tomb: 1 },
  [BuildingType.LargeRoyalTomb]: { progress: (b, id) => royalTombPercent(b, id, 2), flag: "royalTombCompletionShown", skip: ROYAL_TOMB_PART_COUNTS[BuildingType.LargeRoyalTomb] - 1, phrase: MonumentCompletionPhrase.largeTomb, tomb: 2 },
  [BuildingType.GrandRoyalTomb]: { progress: (b, id) => royalTombPercent(b, id, 3), flag: "royalTombCompletionShown", skip: ROYAL_TOMB_PART_COUNTS[BuildingType.GrandRoyalTomb] - 1, phrase: MonumentCompletionPhrase.grandTomb, tomb: 3 },
});

/**
 * Tells whether a pyramid is complete (native PyramidIsComplete): no blocks remain on its root, and a complex temple, when
 * the style and size have one, has no missing piece left.
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {number} id id of a pyramid part record
 * @returns {boolean} true when the pyramid is finished
 */
export function pyramidIsComplete(state, id) {
  const part = state.buildings[id];
  if (part.buildingType !== BuildingType.Pyramid) return false;
  const main = state.buildings[id - (part.subtype ?? 0)];
  if (main.monumentRemainingBlocks >= 1) return false;
  if (!pyramidHasComplexTemple(state.pyramidStyle ?? 0, main.pyramidSizeVariant)) return true;
  return pyramidMissingTemplePiece(state, main).tile === 0;
}

/**
 * Posts the monument completion message (native CityMessagePost of the monument message): raises the event popup and
 * publishes the message with the body phrase and the title phrase before it. The native phrase block has fifteen slots of
 * which the check writes the first three; the other twelve are stack bytes it never sets, and every monument message in
 * the original's saved games holds zeros there, so they are zeros here.
 * @param {Object} state city state with cityMessages
 * @param {number} bodyPhrase phrase id of the message body, or -1 for none
 * @returns {void}
 */
function postCompletion(state, bodyPhrase) {
  const phrases = new Array(PHRASE_COUNT).fill(0);
  phrases[0] = bodyPhrase;
  phrases[1] = bodyPhrase < 0 ? PHRASE_MISSING : bodyPhrase - 1;
  phrases[2] = PHRASE_MISSING;
  state.eventPopup = 1;
  if (state.cityMessages) publish(state, MessageId.MonumentComplete, { argument0: 4294967295, argument1: 0, phrases });
}

/**
 * The monument completion check (native MonumentCheckCompletionLive): finds the first finished monument that has not shown
 * its message and posts it. At most one message per call.
 * @param {Object} state city state with buildings, city, pyramidStyle and cityMessages
 * @returns {boolean} true when a message was posted
 */
export function checkMonumentCompletion(state) {
  const buildings = state.buildings;
  const limit = Math.min(BUILDING_LIMIT, buildings.length);
  for (let id = 1; id < limit; id += 1) {
    const b = buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    switch (b.buildingType) {
      case BuildingType.Pyramid: {
        if (pyramidIsComplete(state, id) && !b.pyramidCompletionShown) {
          const style = (state.pyramidStyle ?? 0) - 1;
          const phrase = style >= 0 && style < MonumentCompletionPhrase.pyramidByStyle.length
            ? MonumentCompletionPhrase.pyramidByStyle[style] : PHRASE_MISSING;
          b.pyramidCompletionShown = 1;
          postCompletion(state, phrase);
          return true;
        }
        const counts = state.pyramidStyle === PyramidStyle.mastaba ? MASTABA_PART_COUNTS : PYRAMID_PART_COUNTS;
        id += (counts[b.pyramidSizeVariant] ?? 1) - 1;
        continue;
      }
      case BuildingType.SmallObelisk:
      case BuildingType.LargeObelisk:
        if (b.pyramidWorkPhase === OBELISK_DONE_PHASE && !b.pyramidCompletionShown) {
          b.pyramidCompletionShown = 1;
          postCompletion(state, MonumentCompletionPhrase.obelisk);
          return true;
        }
        continue;
      case BuildingType.Sphinx: {
        const city = state.city;
        if (city && city.sphinxStage >= SPHINX_DONE_STAGE && !city.sphinxCompletionShown) {
          city.sphinxCompletionShown = 1;
          postCompletion(state, MonumentCompletionPhrase.sphinx);
          return true;
        }
        continue;
      }
      default: {
        const row = COMPLEX_ROWS[b.buildingType];
        if (!row) continue;
        const progress = row.progress(buildings, id, state);
        if (progress >= COMPLETE_PERCENT && (row.tomb !== 0 || b.serialNumber >= SMALL_TOMB_MIN_SERIAL) && !b[row.flag]) {
          if (row.tomb >= 0) {
            // Native CityRefreshTombOverlay: every royal tomb redraws its parts, then MapRefreshAllTiles.
            const top = state.highestBuildingId ?? state.buildings.length - 1;
            for (let tombId = 1; tombId <= top; tombId++) {
              if (isRoyalTombType(state.buildings[tombId]?.buildingType)) royalTombUpdateMap(state, tombId);
            }
            state.surfaceRefresh?.(state);
          }
          b[row.flag] = 1;
          postCompletion(state, row.phrase);
          return true;
        }
        id += row.skip;
      }
    }
  }
  return false;
}

/** Parts of the library, and the stage value of a part that was kept from an earlier mission (native LibraryParts, KeptFromEarlierMission). */
const LIBRARY_PART_TOTAL = 25;
const KEPT_SERIAL = -1;
/** Flag of a finished monument in complexProgressFlags (native WorkComplete) and the root marks of the lighthouse and mausoleum. */
const WORK_COMPLETE_FLAG = 1;
const LIGHTHOUSE_ROOT_MARK = 3;
const MAUSOLEUM_ROOT_MARK = 3;
/** Mausoleum part kinds below this are block parts whose stage is a subtile mask; the others start at the foundation stage. */
const MAUSOLEUM_BLOCK_KINDS = 4;
const MAUSOLEUM_FOUNDATION_STAGE = 2;
/** Flag byte that the reset of the mausoleum parts writes in every part. */
const MAUSOLEUM_RESET_FLAGS = 255;

/**
 * Completes a library at once (native LibrarySetCompleted): every part gets the finished stage, the root mark, the shown flag
 * and the kept serial.
 * @param {Array<Object>} buildings building records by id
 * @param {number} main record id of the first part
 * @returns {number[]} the record ids of the library, to redraw
 */
export function completeLibrary(buildings, main) {
  const ids = [];
  for (let id = main; id < main + LIBRARY_PART_TOTAL; id += 1) {
    const part = buildings[id];
    part.monumentStage = LIBRARY_DONE_STAGE;
    part.monumentIsRoot = 1;
    part.complexCompletionShown = 1;
    part.serialNumber = KEPT_SERIAL;
    ids.push(id);
  }
  return ids;
}

/**
 * Completes a lighthouse at once (native LighthouseCompleteInstant): the part gets the finished stage and flag.
 * @param {Array<Object>} buildings building records by id
 * @param {number} id record id of the lighthouse part
 * @returns {number[]} the record ids changed, to redraw
 */
export function completeLighthouse(buildings, id) {
  const part = buildings[id];
  part.monumentStage = LIGHTHOUSE_DONE_STAGE;
  part.complexProgressFlags = WORK_COMPLETE_FLAG;
  part.monumentIsRoot = LIGHTHOUSE_ROOT_MARK;
  part.complexCompletionShown = 1;
  part.serialNumber = KEPT_SERIAL;
  return [id];
}

/**
 * Completes a mausoleum at once (native CityUndoResetMausoleumParts): every part gets its finished stage (a block part the
 * full mask, the others the foundation stage), the flags, the root mark, the shown flag and the serial -1.
 * @param {Array<Object>} buildings building records by id
 * @param {number} id record id of any part of the mausoleum
 * @returns {number[]} the record ids of the mausoleum, to redraw
 */
export function completeMausoleum(buildings, id) {
  const first = id - buildings[id].subtype;
  const ids = [];
  for (let index = 0; index < MAUSOLEUM_PART_COUNT; index += 1) {
    const part = buildings[first + index];
    part.monumentStage = mausoleumPartKind(index) < MAUSOLEUM_BLOCK_KINDS ? MAUSOLEUM_DONE : MAUSOLEUM_FOUNDATION_STAGE;
    part.complexProgressFlags = MAUSOLEUM_RESET_FLAGS;
    part.monumentIsRoot = MAUSOLEUM_ROOT_MARK;
    part.mausoleumCompletionShown = 1;
    part.serialNumber = -1;
    ids.push(first + index);
  }
  return ids;
}
