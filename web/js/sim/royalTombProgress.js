/**
 * Royal tomb stage progression: the stage of each tomb part, the walker row choice of the tomb laborers, the stage
 * advance that opens the neighbour parts, and the completion of a finished tomb. Ported from game/monuments/Stages.c
 * (RoyalTombPartCheckStageDone, RoyalTombWorkTableTick, RoyalTombPartAdvanceStage, RoyalTombSetCompleted) and the
 * stage constants of that file. The main part of a tomb is the part at index subtype 0; each part keeps its stage in
 * royalTombProgress and its remaining work per stage in royalTombRemainingWork[stage - 1].
 *
 * Not ported here: the part geometry of each tomb (the startup projection data of StartupGeometry.c is not in the
 * source), the work spot bindings and their animation (monumentAnimation.js), and the image updates, which the
 * functions return as the list of record ids to redraw instead of calling a callback.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { storageRootOf } from "./storage.js";
import { yardPartTotal } from "./warehouseSearch.js";

/** Goods a yard must hold over its eight bays to be a source when stock is required (native FullLoad of StorageFindSource). */
const SOURCE_FULL_LOAD = 400;

/** Stage values of the royal tomb progression (native TombNeighbours, TombOpensNeighbours, TombDone and friends). */
export const RoyalTombStage = Object.freeze({
  neighbours: 6,
  opensNeighbours: 3,
  done: 4,
  stockFull: 400,
  progressComplete: 100,
  spotsPerTable: 3,
});

/** Chamber kind of the ground part, which keeps its stage when a tomb is completed (native TombChamberGround). */
export const TOMB_CHAMBER_GROUND = 17;

/** Serial written on the parts of a completed tomb: all-ones 16-bit value, which is -1 as a signed field. */
export const TOMB_KEPT_SERIAL = -1;

/** Part count of each royal tomb size (native SmallTombParts, MediumTombParts, LargeTombParts, GrandTombParts). */
export const ROYAL_TOMB_PART_COUNTS = Object.freeze({
  [BuildingType.SmallRoyalTomb]: 167,
  [BuildingType.MediumRoyalTomb]: 158,
  [BuildingType.LargeRoyalTomb]: 437,
  [BuildingType.GrandRoyalTomb]: 513,
});

/**
 * Tells whether a building type is a royal tomb.
 * @param {number} type BuildingType value
 * @returns {boolean} true for the four royal tomb sizes
 */
export function isRoyalTombType(type) {
  return ROYAL_TOMB_PART_COUNTS[type] !== undefined;
}

/**
 * Tells whether the work of one stage of a part is finished (native RoyalTombPartCheckStageDone): the part advances
 * when no row of its chamber table still has work for its stage.
 * @param {number[] | null} rowStages stage of each row of the part's chamber table, or null when the kind has no table
 * @param {number} stage current royalTombProgress of the part
 * @param {number[]} remainingWork royalTombRemainingWork of the part (three counts)
 * @returns {boolean} true when the stage is finished and the part may advance
 */
export function royalTombStageFinished(rowStages, stage, remainingWork) {
  if (rowStages === null) return true;
  return !(rowStages.includes(stage) && remainingWork[stage - 1] > 0);
}

/**
 * Chooses the row a tomb laborer works on (native RoyalTombWorkTableTick): the laborer keeps its own row while the
 * stage holds, otherwise it takes a free row of its type that still has work for the stage. A laborer with no
 * usable row moves on.
 * @param {Array<{stage: number, walkerType: number, walkerId: number}>} rows the table rows of this chamber kind
 * @param {number} walkerId id of the laborer
 * @param {number} walkerType type of the laborer
 * @param {number} stage royalTombProgress of the part being worked
 * @param {number[]} remainingWork royalTombRemainingWork of the part
 * @returns {{index: number, action: "work" | "attach" | "next"}} the row, and what the laborer does with it
 */
export function royalTombWorkerRow(rows, walkerId, walkerType, stage, remainingWork) {
  const own = rows.findIndex((row) => row.walkerId === walkerId);
  if (own >= 0) return { index: own, action: rows[own].stage !== stage ? "next" : "work" };
  const free = rows.findIndex((row) => row.walkerId === 0 && row.stage === stage &&
    row.walkerType === walkerType && remainingWork[stage - 1] >= 1);
  if (free >= 0) return { index: free, action: "attach" };
  return { index: -1, action: "next" };
}

/**
 * Takes one unit of work off the current stage of a part (native RoyalTombWorkTableTick after the attach).
 * @param {number[]} remainingWork royalTombRemainingWork of the part, changed in place
 * @param {number} stage royalTombProgress of the part
 * @returns {boolean} true when the stage has no work left
 */
export function royalTombTakeWork(remainingWork, stage) {
  remainingWork[stage - 1] -= 1;
  return remainingWork[stage - 1] <= 0;
}

/**
 * Advances a tomb part by one stage (native RoyalTombPartAdvanceStage). A stage that opens the neighbours marks the
 * listed parts as open for workers; the completing stage closes the part for workers. When the part can take no
 * workers and the city has reached its goals, the tomb's progress decides whether the whole monument is complete.
 * @param {Array<Object>} buildings building records by id
 * @param {number} building id of the part that advanced
 * @param {number} partCount number of parts of the tomb (its size class)
 * @param {{victoryGoalsReached: () => boolean, progressOf: (main: number) => number}} hooks city checks: the goal
 *   test, and the completion percent of the tomb whose main part is given
 * @returns {{main: number, updated: number[], completed: boolean}} the main part id, the record ids to redraw, and
 *   whether the tomb completed
 */
export function advanceRoyalTombPart(buildings, building, partCount, hooks) {
  const record = buildings[building];
  const main = building - record.subtype;
  const updated = [];
  if (record.royalTombProgress < RoyalTombStage.done) {
    record.royalTombProgress++;
    if (record.royalTombProgress === RoyalTombStage.opensNeighbours) {
      for (let i = 0; i < RoyalTombStage.neighbours; i++) {
        const offset = record.royalTombNeighbourOffsets[i];
        if (offset > -1) {
          const neighbour = buildings[main + offset];
          neighbour.royalTombProgress++;
          neighbour.tombCanTakeWorkers = 1;
        }
      }
    }
    if (record.royalTombProgress === RoyalTombStage.done) record.tombCanTakeWorkers = 0;
    for (let i = 0; i < partCount; i++) updated.push(main + i);
  }
  if (record.tombCanTakeWorkers !== 0 || !hooks.victoryGoalsReached()) {
    return { main, updated, completed: false };
  }
  const mainRecord = buildings[main];
  if (!isRoyalTombType(mainRecord.buildingType)) return { main, updated, completed: false };
  if (hooks.progressOf(main) !== RoyalTombStage.progressComplete) return { main, updated, completed: false };
  mainRecord.monumentStage = 1;
  updated.push(main);
  return { main, updated, completed: true };
}

/**
 * Completes a royal tomb at once (native RoyalTombSetCompleted): the main part gets the full stock and stage 1, and
 * every part past the ground gets the finished stage, the kept serial and the completion flag.
 * @param {Array<Object>} buildings building records by id
 * @param {number} main id of the main part
 * @param {number} partCount number of parts of the tomb
 * @returns {number[]} the record ids of the tomb, to redraw
 */
export function completeRoyalTomb(buildings, main, partCount) {
  const root = buildings[main];
  root.royalTombStock = RoyalTombStage.stockFull;
  root.monumentStage = 1;
  const ids = [];
  for (let id = main; id < main + partCount; id++) {
    const part = buildings[id];
    if (part.royalTombChamberKind !== TOMB_CHAMBER_GROUND) part.royalTombProgress = RoyalTombStage.done;
    part.serialNumber = TOMB_KEPT_SERIAL;
    part.royalTombCompletionShown = 1;
    ids.push(id);
  }
  return ids;
}

/** Work points one tomb load adds to the main part's stock (native LoadAmount in DeliverToTomb). */
export const TOMB_LOAD_AMOUNT = 400;

/** Work points a laborer spends from the stock to take a work spot (native SpotCost). */
export const TOMB_SPOT_COST = 100;

/** Stock below which the main part sends a laborer to fetch another load (native FetchLimit). */
export const TOMB_FETCH_LIMIT = 400;

/**
 * Tells whether a tomb's main part wants another load of goods (native RoyalTombCheckWorkForWalker fetch test): the
 * part is the main part, nothing is already on its way, and its stock is below the fetch limit.
 * @param {Array<Object>} buildings building records by id
 * @param {number} main id of the main part
 * @returns {boolean} true when a laborer should fetch goods for this tomb
 */
export function tombWantsGoods(buildings, main) {
  const root = buildings[main];
  return root.subtype === 0 && !root.royalTombFetchPending && (root.royalTombStock ?? 0) < TOMB_FETCH_LIMIT;
}

/**
 * Delivers one load of tomb goods to the part a laborer hauled to (native DeliverToTomb): the laborer's busy flag on
 * the site is cleared, the load is added to the main part's stock, and the tomb's part ids are returned for redraw.
 * @param {Array<Object>} buildings building records by id
 * @param {number} site id of the part the laborer delivers to (any part of the tomb)
 * @returns {{main: number, updated: number[]} | null} the main part and the record ids to redraw, or null when the
 *   site is not a royal tomb part
 */
export function deliverTombGoods(buildings, site) {
  const part = buildings[site];
  if (!part || !isRoyalTombType(part.buildingType)) return null;
  const main = site - part.subtype;
  part.royalTombBusy = 0;
  buildings[main].royalTombStock = (buildings[main].royalTombStock ?? 0) + TOMB_LOAD_AMOUNT;
  buildings[main].royalTombFetchPending = 0;
  const count = ROYAL_TOMB_PART_COUNTS[part.buildingType];
  const updated = [];
  for (let i = 0; i < count; i++) updated.push(main + i);
  return { main, updated };
}

/**
 * Takes the spot cost from a tomb's stock for one laborer taking a work spot (native RoyalTombCheckWorkForWalker).
 * @param {Array<Object>} buildings building records by id
 * @param {number} main id of the main part
 * @returns {boolean} true when the stock covered the cost and was reduced, false when the stock is short
 */
export function spendTombSpot(buildings, main) {
  const root = buildings[main];
  if ((root.royalTombStock ?? 0) < TOMB_SPOT_COST) return false;
  root.royalTombStock -= TOMB_SPOT_COST;
  return true;
}

/**
 * Finishes one unit of tomb work on a part (native RoyalTombWorkTableTick tail): the stage's remaining work is counted
 * down, and when it reaches zero the part advances (native RoyalTombPartCheckStageDone, through advanceRoyalTombPart).
 * Parts at stage 0 have no work and are left alone.
 * @param {Array<Object>} buildings building records by id
 * @param {number} building id of the part worked on
 * @param {number} partCount number of parts of the tomb
 * @param {{victoryGoalsReached: () => boolean, progressOf: (main: number) => number}} hooks city checks for
 *   advanceRoyalTombPart
 * @returns {ReturnType<typeof advanceRoyalTombPart> | null} the advance result when the stage finished, else null
 */
export function royalTombWorkUnit(buildings, building, partCount, hooks) {
  const record = buildings[building];
  const stage = record.royalTombProgress;
  if (stage < 1 || stage > RoyalTombStage.done) return null;
  if (!royalTombTakeWork(record.royalTombRemainingWork, stage)) return null;
  return advanceRoyalTombPart(buildings, building, partCount, hooks);
}

/**
 * Finds the storage yard a tomb laborer fetches goods from (native StorageFindSource with requireStock set, for the
 * tomb goods resource): the nearest in-use storage yard root whose eight bays hold a full load (400) of the resource. Distance is
 * the Manhattan distance from the tomb's main part; the native road-network test does not apply to tombs.
 * @param {{buildings: Array<Object>, storages?: Array<Object>}} state city state with buildings and storages
 * @param {number} tomb id of the tomb's main part
 * @param {number} resource resource id to fetch
 * @returns {number} root id of the chosen yard, or 0 when no yard holds the resource
 */
export function findTombGoodsSource(state, tomb, resource) {
  const home = state.buildings[tomb];
  let best = 0;
  let bestDistance = Infinity;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const yard = state.buildings[id];
    if (!yard || yard.state !== BuildingState.InUse || yard.buildingType !== BuildingType.StorageYard) continue;
    if (storageRootOf(state, id) !== id) continue;
    if (yardPartTotal(state, id, resource) < SOURCE_FULL_LOAD) continue;
    const distance = Math.abs(yard.x - home.x) + Math.abs(yard.y - home.y);
    if (distance < bestDistance) {
      best = id;
      bestDistance = distance;
    }
  }
  return best;
}
