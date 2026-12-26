/**
 * The records a mission hands to the next one (native MissionRecordsState, game/scenario/MissionRecords.h; the store and the
 * apply are in missionStart.js). They belong to the running program, not to a city: the records of the finished mission,
 * the records the running mission started with, and the flag that the legion message of the tutorials was posted. A game
 * file holds only the start of the started records: the savings, then the id and the experience of the first legion.
 *
 * A record is the savings and one legion per kind (infantry, archers, others): { legionId, experience, soldiers }.
 */

/** Number of legion records carried and the values of an empty one (MissionLegionNone, experience -1, no soldiers). */
export const LEGION_KINDS = 3;
export const NO_LEGION = Object.freeze({ legionId: 255, experience: -1, soldiers: 0 });
/** First file version that stores the records; the read of an older file resets them instead (SavedGameStateRead). */
const RECORDS_VERSION = 154;
/** Places of the saved values in the chunk and its length (the first twelve bytes of the started record). */
const SavedRecord = Object.freeze({ savings: 0, legionId: 4, experience: 8 });
const SAVED_RECORD_BYTES = 12;

/**
 * Creates the records of a program that has just started: nothing was stored yet, so every value is zero.
 * @returns {{finished: Object, started: Object, legionsMessagePosted: number}} the records
 */
export function createMissionRecords() {
  /** One record with no savings and three zeroed legions. */
  const empty = () => ({ savings: 0, legions: Array.from({ length: LEGION_KINDS }, () => ({ legionId: 0, experience: 0, soldiers: 0 })) });
  return { finished: empty(), started: empty(), legionsMessagePosted: 0 };
}

/**
 * Returns the records of the running program, created on first use.
 * @param {{missionRecords?: Object}} holder the application context
 * @returns {{finished: Object, started: Object, legionsMessagePosted: number}} the records
 */
export function missionRecordsOf(holder) {
  return (holder.missionRecords ??= createMissionRecords());
}

/**
 * Resets the records when the player leaves for the menu or an older file is read (MissionRecordsReset): the started
 * savings and the legions of both records. The savings of the finished mission stay.
 * @param {{missionRecords?: Object}} holder the application context
 * @returns {void}
 */
export function resetMissionRecords(holder) {
  const records = missionRecordsOf(holder);
  records.started.savings = 0;
  for (const record of [records.started, records.finished]) {
    for (const legion of record.legions) Object.assign(legion, NO_LEGION);
  }
}

/**
 * Lets a city read the records of the program: the legions a new fort takes (state.carriedLegions, the started ones), the
 * legions of the finished mission (state.finishedLegions) and the flag of the legion message.
 * @param {Object} state city state
 * @param {{finished: Object, started: Object, legionsMessagePosted: number}} records the records of the program
 * @returns {void}
 */
export function bindMissionRecords(state, records) {
  state.missionRecords = records;
  state.carriedLegions = records.started.legions;
  state.finishedLegions = records.finished.legions;
  Object.defineProperty(state, "tutorialLegionsMessagePosted", {
    get: () => records.legionsMessagePosted,
    set: (value) => { records.legionsMessagePosted = value; },
    configurable: true, enumerable: true,
  });
}

/**
 * Takes the records of a game file that was just read (SavedGameStateRead): the chunk brings the savings and the first
 * legion's id and experience of the started record; everything else stays what the program has. An older file has no such
 * chunk and resets the records. The city is then bound to the records.
 * @param {{missionRecords?: Object}} holder the application context
 * @param {Object} state city state
 * @param {{version?: number|null, sections?: Object<string, {data: Uint8Array}>}} parsed the game file as read
 * @returns {void}
 */
export function loadMissionRecords(holder, state, parsed) {
  const records = missionRecordsOf(holder);
  const data = parsed.sections?.missionRecords?.data;
  if (Number.isInteger(parsed.version) && parsed.version < RECORDS_VERSION) {
    resetMissionRecords(holder);
  } else if (data && data.length >= SAVED_RECORD_BYTES) {
    const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
    const first = records.started.legions[0];
    records.started.savings = view.getInt32(SavedRecord.savings, true);
    first.legionId = view.getUint8(SavedRecord.legionId);
    first.experience = view.getInt32(SavedRecord.experience, true);
  }
  bindMissionRecords(state, records);
}

/**
 * Writes the saved part of the started record into the chunk bytes.
 * @param {Uint8Array} bytes baseline chunk bytes, updated in place
 * @param {{savings: number, legions: Array<{legionId: number, experience: number}>}} started the started record
 * @returns {Uint8Array} the bytes
 */
export function encodeMissionRecords(bytes, started) {
  if (bytes.length < SAVED_RECORD_BYTES) return bytes;
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  view.setInt32(SavedRecord.savings, started.savings | 0, true);
  view.setUint8(SavedRecord.legionId, started.legions[0].legionId & 255);
  view.setInt32(SavedRecord.experience, started.legions[0].experience | 0, true);
  return bytes;
}
