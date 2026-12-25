/**
 * Encoders of the saved chunks that hold counters, lists and queues the simulation writes (the writer in saveGameWriter.js merges
 * them with its other encoders). Each encoder starts from the bytes the loaded file held for its chunk and writes only the
 * values the live state holds, so a value the port does not model keeps its loaded bytes.
 *
 * Writers in the native game (game/platform/WindowsSimulation.c bindings):
 *  - the 41 walker name counters and the created-walker sequence: WalkerCreate (game/walker/Create.c) and WalkerNameSet;
 *  - the ten shipyard repair queues (ChunkHistory): DynamicQueuePush and DynamicQueuePop through building.repairQueueId;
 *  - industryTotal and industryActive: the building count pass (CityRebuildBuildingCounts, cultureCoverage.js);
 *  - burningList and burningTotal: the burning ruins pass (Fire.c, fire.js updateBurningRuins);
 *  - wellList: the id list the water access pass, the meeting place search and the laborer's work search share
 *    (state.sharedIds, sharedIdList.js);
 *  - waterLiftList: the building list the house rebuild, the frog plague and the water lift rebuild share
 *    (state.buildingListIds, buildingList.js);
 *  - messageCounts: slot 1 fire count, 2 collapse count (PostDisaster in Fire.c), 4 blocked ship
 *    messages (TraderLive.c), 10 dock warning timer (TraderSpawn.c);
 *  - legionCount and highestFormationId: FormationCalculateLegionTotals and FormationCreateLive over the formations;
 *  - lastLegionId: the cell of the legion recount (state.lastLegionId, fortLegion.js updateLegionPlaces).
 */
import { WALKER_NAME_CHUNKS } from "./walkerNames.js";
import { encodeShipQueues } from "./dynamicQueue.js";
import { encodeFloodSettings, floodSettingsOf } from "./floodSettings.js";
import { SHARED_ID_ENTRIES } from "./sharedIdList.js";
import { encodeBuildingList } from "./buildingList.js";
import { BuildingState, MESSAGE_COUNT_FIRE, MESSAGE_COUNT_COLLAPSE, MESSAGE_COUNT_BLOCKED_SHIP,
  MESSAGE_COUNT_DOCK_TIMER } from "./cityState.js";

/** Words of a service count chunk (industryTotal and industryActive). */
const SERVICE_WORDS = 36;
/** Entries of the burning list chunk. */
const BURNING_LIST_ENTRIES = 500;
/** Formation ids the legion totals scan (the native loop starts at 1 and ends below 50). */
const FORMATION_SCAN_END = 50;

/**
 * Writes the changed 32-bit words of a chunk.
 * @param {Uint8Array} bytes chunk bytes (modified in place)
 * @param {Array<[number, number|undefined]>} words word index and live value (undefined keeps the stored word)
 * @returns {Uint8Array} the same bytes
 */
function writeWords(bytes, words) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  for (const [index, value] of words) {
    if (value === undefined || value === null || Number.isNaN(Number(value)) || index * 4 + 4 > bytes.length) continue;
    if (view.getInt32(index * 4, true) !== (Number(value) | 0)) view.setInt32(index * 4, Number(value) | 0, true);
  }
  return bytes;
}

/**
 * Creates the encoder of one walker name counter chunk.
 * @param {number} slot counter slot
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function nameCounter(slot) {
  return (ctx) => {
    const value = ctx.state?.walkerNames?.[slot];
    return value === undefined ? null : writeWords(ctx.baseline(), [[0, value]]);
  };
}

/**
 * Creates the encoder of a service count chunk from the live count arrays.
 * @param {"serviceTotals"|"serviceActives"} key state property holding the counts
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function serviceCounts(key) {
  return (ctx) => {
    const counts = ctx.state?.[key];
    return Array.isArray(counts) ? writeWords(ctx.baseline(), counts.slice(0, SERVICE_WORDS).map((value, index) => [index, value])) : null;
  };
}

/**
 * Encodes a chunk of 16-bit building ids: the entries the live list holds are written over the loaded bytes, so an entry
 * no pass wrote keeps its bytes.
 * @param {Object} ctx encoder context
 * @param {Array<number>|undefined} list live ids by entry index
 * @param {number} entries entries of the chunk
 * @returns {Uint8Array|null} chunk bytes, null without a live list
 */
function encodeIdList(ctx, list, entries) {
  if (!Array.isArray(list)) return null;
  const bytes = ctx.baseline();
  const view = new DataView(bytes.buffer);
  for (let index = 0; index < Math.min(list.length, entries); index += 1) {
    if (list[index] !== undefined) view.setInt16(index * 2, list[index], true);
  }
  return bytes;
}

/**
 * Encodes the message counts chunk: the fire and collapse counts, the blocked ship messages and the dock warning timer.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeMessageCounts(ctx) {
  const state = ctx.state;
  if (!state) return null;
  return writeWords(ctx.baseline(), [
    [MESSAGE_COUNT_FIRE, state.disaster?.fireCount], [MESSAGE_COUNT_COLLAPSE, state.disaster?.collapseCount],
    [MESSAGE_COUNT_BLOCKED_SHIP, state.blockedShipMessages], [MESSAGE_COUNT_DOCK_TIMER, state.dockWarningTimer],
  ]);
}

/**
 * Finds the legion totals of the formations (FormationCalculateLegionTotals): the in-use legions and the highest of them.
 * @param {Array<Object|undefined>} formations decoded formation records by id
 * @returns {{count: number, highest: number}} legion count and highest legion id in use
 */
function legionTotals(formations) {
  const totals = { count: 0, highest: 0 };
  for (let id = 1; id < Math.min(formations.length, FORMATION_SCAN_END); id += 1) {
    const formation = formations[id];
    if (!formation || formation.state !== BuildingState.InUse) continue;
    if (formation.isLegion !== 0) {
      totals.highest = id;
      totals.count += 1;
    }
  }
  return totals;
}

/**
 * Creates the encoder of one formation total chunk. The highest formation id only grows (FormationCreateLive), so it is the larger of the
 * stored value and the highest id in use.
 * @param {"count"|"highest"} key total to write
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function formationTotal(key) {
  return (ctx) => {
    const formations = ctx.state?.formations;
    if (!Array.isArray(formations) || formations.length === 0) return null;
    const bytes = ctx.baseline();
    const totals = legionTotals(formations);
    const stored = new DataView(bytes.buffer).getInt32(0, true);
    return writeWords(bytes, [[0, key === "highest" ? Math.max(stored, totals.highest) : totals[key]]]);
  };
}

/**
 * Encodes the id of the last legion (ChunkLastLegionId): the cell that the legion recount writes
 * (FormationCalculateLegionTotals). A new fort does not change it before the next recount, and a city that has not
 * recounted since its load keeps the loaded value.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeLastLegionId(ctx) {
  const last = ctx.state?.lastLegionId;
  return last === undefined ? null : writeWords(ctx.baseline(), [[0, last]]);
}

/**
 * Creates the encoder of one soldier total chunk (ChunkFormationTotal0..3), from state.formationTotals of the formation recount.
 * @param {number} index total 0 to 3
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function formationTotalWord(index) {
  return (ctx) => {
    const total = ctx.state?.formationTotals?.[index];
    return total === undefined ? null : writeWords(ctx.baseline(), [[0, total]]);
  };
}

/**
 * Encodes the building type grid (ChunkBuildingTypes): the type of the building each cleared tile belonged to (MapClearBuildingRect).
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeBuildingTypes(ctx) {
  const types = ctx.state?.rubbleTypes;
  if (!(types instanceof Map)) return null;
  const bytes = ctx.baseline();
  for (const [index, type] of types) if (index < bytes.length) bytes[index] = type;
  return bytes;
}

/** Encoders of the counter, list and queue chunks, by chunk name. */
export const AUXILIARY_ENCODERS = Object.freeze({
  ...Object.fromEntries(WALKER_NAME_CHUNKS.map((name, slot) => [name, nameCounter(slot)])),
  walkerSequence: (ctx) => (ctx.state?.walkerSequence === undefined ? null : writeWords(ctx.baseline(), [[0, ctx.state.walkerSequence]])),
  routeWalkerIds: (ctx) => {
    const owners = ctx.state?.routeOwners;
    if (!owners) return null;
    const bytes = ctx.baseline();
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    owners.forEach((owner, slot) => view.setInt16(slot * 2, owner, true));
    return bytes;
  },
  routeSteps: (ctx) => (ctx.state?.routeBytes ? ctx.state.routeBytes.slice(0, ctx.baseline().length) : null),
  cityBookmarks: (ctx) => {
    const words = ctx.state?.cityBookmarks;
    if (!words) return null;
    const bytes = ctx.baseline();
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    words.forEach((word, index) => view.setInt32(index * 4, word, true));
    return bytes;
  },
  history: (ctx) => (ctx.state?.shipQueues ? encodeShipQueues(ctx.baseline(), ctx.state.shipQueues) : null),
  industryTotal: serviceCounts("serviceTotals"),
  industryActive: serviceCounts("serviceActives"),
  burningList: (ctx) => encodeIdList(ctx, ctx.state?.burning?.list, BURNING_LIST_ENTRIES),
  wellList: (ctx) => encodeIdList(ctx, ctx.state?.sharedIds, SHARED_ID_ENTRIES),
  waterLiftList: (ctx) => (ctx.state?.buildingListIds ? encodeBuildingList(ctx.state, ctx.baseline()) : null),
  burningScratch: (ctx) => (ctx.state?.burning?.scratch === undefined ? null : writeWords(ctx.baseline(), [[0, ctx.state.burning.scratch]])),
  burningTotal: (ctx) => (ctx.state?.burning ? writeWords(ctx.baseline(), [[0, ctx.state.burning.total]]) : null),
  messageCounts: encodeMessageCounts,
  buildingTypes: encodeBuildingTypes,
  menuFlags: (ctx) => {
    const flags = ctx.state?.menuFlags;
    if (!Array.isArray(flags)) return null;
    const bytes = ctx.baseline();
    flags.forEach((flag, index) => { if (index < bytes.length) bytes[index] = flag ? 1 : 0; });
    return bytes;
  },
  floodplain: (ctx) => (floodSettingsOf(ctx.state ?? {}) ? encodeFloodSettings(ctx.baseline(), floodSettingsOf(ctx.state)) : null),
  formationTotal0: formationTotalWord(0),
  formationTotal1: formationTotalWord(1),
  formationTotal2: formationTotalWord(2),
  formationTotal3: formationTotalWord(3),
  soldierStrengthTicks: (ctx) => (ctx.state?.soldierStrengthTicks === undefined ? null : writeWords(ctx.baseline(), [[0, ctx.state.soldierStrengthTicks]])),
  legionCount: formationTotal("count"),
  lastLegionId: encodeLastLegionId,
  highestFormationId: formationTotal("highest"),
});
