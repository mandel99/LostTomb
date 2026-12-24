/**
 * Formation (company) records of a saved game: the legions of the player, the enemy companies of an invasion and
 * the herds of animals. The native record is FormationRecord (game/military/FormationRecord.h) and the save stores
 * ChunkFormations as an array of them (game/scenario/SavedGameSchema.c, 50 records, index 0 unused).
 * The field order below is the native declaration order; byte positions are derived from it with the natural
 * alignment of each type, so the decoder carries names and types only. Fields that share storage in the native
 * union are listed with `shares`, which reuses the position of the named field.
 */
import { BuildingState } from "../cityState.js";

/** Stored size of one formation record in bytes (sizeof(FormationRecord) in the saved-game schema). */
export const FORMATION_RECORD_SIZE = 144;
/** Formation table entries in a saved game (ChunkFormations element count). */
export const FORMATION_CAPACITY = 50;
/** Walkers carried by one formation (LegionWalkerCount). */
export const LEGION_WALKER_COUNT = 16;

/** Byte width and alignment of each stored type. */
const TYPE_SIZE = Object.freeze({ u8: 1, i16: 2, u16: 2, i32: 4 });
const DATA_VIEW_GETTERS = Object.freeze({ u8: "getUint8", i16: "getInt16", u16: "getUint16", i32: "getInt32" });

/**
 * Native field list of FormationRecord. `count` makes an array field; `shares` names the field whose storage it reuses.
 * @type {ReadonlyArray<{name: string, type: string, count?: number, shares?: string}>}
 */
export const FORMATION_FIELDS = Object.freeze([
  { name: "state", type: "u8" },
  { name: "owner", type: "u8" },
  { name: "legionId", type: "u8" },
  { name: "isAtFort", type: "u8" },
  { name: "walkerType", type: "i16" },
  { name: "buildingId", type: "i16" },
  { name: "memberIds", type: "i16", count: LEGION_WALKER_COUNT },
  { name: "memberCount", type: "u8" },
  { name: "maximumWalkers", type: "u8" },
  { name: "layout", type: "i16" },
  { name: "morale", type: "i16" },
  { name: "x", type: "i16" },
  { name: "y", type: "i16" },
  { name: "orderX", type: "i16" },
  { name: "orderY", type: "i16" },
  { name: "homeX", type: "i16" },
  { name: "homeY", type: "i16" },
  { name: "destinationX", type: "i16" },
  { name: "destinationY", type: "i16" },
  { name: "destinationBuildingId", type: "i16" },
  { name: "standardWalkerId", type: "i16" },
  { name: "isLegion", type: "u8" },
  { name: "reserved", type: "u8" },
  { name: "attackType", type: "i16" },
  { name: "recruitType", type: "i16" },
  { name: "hasMilitaryTraining", type: "i16" },
  { name: "damageTotal", type: "i16" },
  { name: "hitPointsTotal", type: "i16" },
  { name: "waitTicks", type: "i16" },
  { name: "alertTicks", type: "u16", shares: "waitTicks" },
  { name: "recentFight", type: "i16" },
  { name: "durationAdvance", type: "i16" },
  { name: "durationRegroup", type: "i16" },
  { name: "herdMoveTicks", type: "i16", shares: "durationRegroup" },
  { name: "durationHalt", type: "i16" },
  { name: "enemyLegionIndex", type: "i16" },
  { name: "allMembersInPlace", type: "i16" },
  { name: "missileFired", type: "i16" },
  { name: "missileAttackTimeout", type: "i16" },
  { name: "missileAttackFormationId", type: "i16" },
  { name: "previousLayout", type: "i16" },
  { name: "cursedBySeth", type: "i16" },
  { name: "monthsLowMorale", type: "u8" },
  { name: "empireService", type: "u8" },
  { name: "ticksWithoutTarget", type: "u8" },
  { name: "herdKind", type: "u8" },
  { name: "enemyType", type: "u8" },
  { name: "direction", type: "u8" },
  { name: "previousX", type: "i16" },
  { name: "previousY", type: "i16" },
  { name: "directionDelay", type: "u8" },
  { name: "orientation", type: "u8" },
  { name: "monthsFromHome", type: "u8" },
  { name: "monthsVeryLowMorale", type: "u8" },
  { name: "herdAction", type: "u8" },
  { name: "herdSpawnTicks", type: "u8" },
  { name: "herdMoveDirection", type: "u8" },
  { name: "layoutToggled", type: "u8" },
  { name: "invasionEventId", type: "i16" },
  { name: "strength", type: "i16" },
  { name: "resumeLayout", type: "i16" },
  { name: "moveOrderActive", type: "i16" },
  { name: "moveOrderTicks", type: "i16" },
  { name: "requestEventId", type: "i16" },
  { name: "shipWalkerId", type: "i32" },
  { name: "invasionSequence", type: "i16" },
  { name: "reserved2", type: "u8", count: 2 },
  { name: "targetFormationId", type: "i32" },
]);

/**
 * Lays out the fields in native order with natural alignment.
 * @param {ReadonlyArray<{name: string, type: string, count?: number, shares?: string}>} fields native field list
 * @returns {{fields: Object<string, {at: number, type: string, count: number}>, size: number}} positions and total size
 */
function layoutFields(fields) {
  const positions = {};
  let cursor = 0;
  let maxAlign = 1;
  for (const field of fields) {
    const width = TYPE_SIZE[field.type];
    maxAlign = Math.max(maxAlign, width);
    if (field.shares) {
      positions[field.name] = { at: positions[field.shares].at, type: field.type, count: field.count ?? 0 };
      continue;
    }
    cursor = Math.ceil(cursor / width) * width;
    positions[field.name] = { at: cursor, type: field.type, count: field.count ?? 0 };
    cursor += width * (field.count ?? 1);
  }
  return { fields: positions, size: Math.ceil(cursor / maxAlign) * maxAlign };
}

const LAYOUT = layoutFields(FORMATION_FIELDS);

/** Size check: the derived layout must match the stored record size. */
if (LAYOUT.size !== FORMATION_RECORD_SIZE) {
  throw new Error(`formation record layout is ${LAYOUT.size} bytes, expected ${FORMATION_RECORD_SIZE}`);
}

/**
 * Reads one named scalar of a record.
 * @param {DataView} view section view
 * @param {number} base record start in the view
 * @param {{at: number, type: string}} spec derived position of the field
 * @param {number} index element index for array fields
 * @returns {number} the stored value
 */
function readScalar(view, base, spec, index) {
  const pos = base + spec.at + index * TYPE_SIZE[spec.type];
  return view[DATA_VIEW_GETTERS[spec.type]](pos, true);
}

/**
 * Decodes one formation record into named fields.
 * @param {DataView} view section view
 * @param {number} base byte position of the record in the view
 * @returns {Object<string, number|number[]>} named fields in native order
 */
export function decodeFormationRecord(view, base) {
  const out = {};
  for (const field of FORMATION_FIELDS) {
    const spec = LAYOUT.fields[field.name];
    if (field.count) {
      out[field.name] = Array.from({ length: field.count }, (_, i) => readScalar(view, base, spec, i));
    } else {
      out[field.name] = readScalar(view, base, spec, 0);
    }
  }
  return out;
}

/** Values that differ between the signed and the unsigned reading of a stored 16-bit word. */
const WORD_VALUES = 65536;
const SIGNED_WORD_END = 32768;

/**
 * Reads a 16-bit value as a stored type does.
 * @param {number|undefined} value any integer, undefined while the field is unset
 * @param {string} type stored type, i16 or u16
 * @returns {number|undefined} the value as the type reads it
 */
function wordAs(value, type) {
  if (value === undefined) return undefined;
  const word = ((value % WORD_VALUES) + WORD_VALUES) % WORD_VALUES;
  return type === "i16" && word >= SIGNED_WORD_END ? word - WORD_VALUES : word;
}

/** Accessors of the fields that share the storage of another field, by field name. */
const SHARED_FIELDS = Object.freeze(Object.fromEntries(FORMATION_FIELDS.filter((field) => field.shares).map((field) => {
  const owner = field.shares;
  const ownerType = FORMATION_FIELDS.find((other) => other.name === owner).type;
  return [field.name, {
    /** @returns {number|undefined} the value of the shared word */
    get() { return wordAs(this[owner], field.type); },
    /** @param {number} value new value of the shared word */
    set(value) { this[owner] = wordAs(value, ownerType); },
    enumerable: true, configurable: true,
  }];
})));

/**
 * Links the fields of a formation record that share storage (the native union members): both names read and write one value,
 * so the save writer finds the value the game wrote through either name.
 * @param {Object} record formation record (the sharing fields become accessors)
 * @returns {Object} the same record
 */
export function linkSharedFields(record) {
  return Object.defineProperties(record, SHARED_FIELDS);
}

/**
 * Decodes the formations section of a saved game into an index-addressed table (index 0 unused, like the native array).
 * @param {{data: Uint8Array}|undefined} section the parsed formations section
 * @returns {Object[]} decoded records with an `id` field; empty when the section is missing
 */
export function decodeFormations(section) {
  if (!section) return [];
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  const count = Math.min(FORMATION_CAPACITY, Math.floor(view.byteLength / FORMATION_RECORD_SIZE));
  return Array.from({ length: count }, (_, i) => linkSharedFields({ id: i, ...decodeFormationRecord(view, i * FORMATION_RECORD_SIZE) }));
}

/**
 * Tells whether a formation record is in use (its state is BuildingStateInUse).
 * @param {{state: number}} formation decoded record
 * @returns {boolean} true for an active formation
 */
export function isFormationInUse(formation) {
  return formation.state === BuildingState.InUse;
}

/**
 * Tells whether a formation is an enemy company: an in-use record that is neither a player legion nor a herd.
 * @param {{state: number, isLegion: number, herdKind: number}} formation decoded record
 * @returns {boolean} true for an invading company
 */
export function isEnemyCompany(formation) {
  return isFormationInUse(formation) && formation.isLegion === 0 && formation.herdKind === 0;
}

/**
 * Tells whether a formation is a company of the player: an in-use legion (not an invading company and not a herd).
 * @param {{state: number, isLegion: number, herdKind: number}} formation decoded record
 * @returns {boolean} true for a legion of the player
 */
export function isPlayerCompany(formation) {
  return isFormationInUse(formation) && formation.isLegion !== 0 && formation.herdKind === 0;
}

/** Setter names of a DataView by stored type (the writing counterpart of DATA_VIEW_GETTERS). */
const DATA_VIEW_SETTERS = Object.freeze({ u8: "setUint8", i16: "setInt16", u16: "setUint16", i32: "setInt32" });

/**
 * Writes the changed fields of one formation record back into the section bytes (the inverse of decodeFormationRecord).
 * A field is written only when it differs from the stored value, so fields that share storage keep the one that changed.
 * @param {DataView} view section view
 * @param {number} base byte position of the record in the view
 * @param {Object<string, number|number[]>} record decoded record with the live values
 * @returns {void}
 */
export function encodeFormationRecord(view, base, record) {
  for (const field of FORMATION_FIELDS) {
    const spec = LAYOUT.fields[field.name];
    const live = record[field.name];
    if (live === undefined) continue;
    const count = field.count ?? 1;
    for (let index = 0; index < count; index += 1) {
      const value = field.count ? live[index] : live;
      if (value === undefined || readScalar(view, base, spec, index) === value) continue;
      view[DATA_VIEW_SETTERS[spec.type]](base + spec.at + index * TYPE_SIZE[spec.type], value, true);
    }
  }
}
