/**
 * Saved-game writer: encodes the live city state into the native saved-game file (ScenarioSaveFullLive, game/scenario/ScenarioSaveLive.c
 * with the 181-chunk table of game/scenario/SavedGameSchema.c).
 *
 * The file is the stream of chunks in table order. Each chunk is encoded from the live state through the same field definitions the
 * loaders use (CityField, BuildingField, WalkerField, the formation, storage, message, event, trader and empire tables) on top of the
 * bytes the loaded file held for it, so a field the port does not model keeps its loaded bytes and a field it models is written only
 * when its live value differs from the stored one. Chunks the port has no live holder for are carried over from the loaded file
 * (see passThroughChunkNames); a chunk without loaded bytes is written as zeros.
 *
 * Steps of the native writer that are reproduced: the version word is 160 and the chunk count word is 181 (WriteChunks); the terrain
 * is written after MapTerrainShrubToTree; the empire routes are written after ClearRouteBuffers (route 0 empty, no path buffers);
 * the schema chunk is the 181 records (codec, destination word, element size, element count, no migration pointer) followed by zero
 * records; compressed chunks use CompressedChunkWrite (pkCompress.js: binary mode, 4096-byte dictionary, stored raw when the
 * stream does not fit).
 */
import { encodeFerryQueues, encodeFerryPaths } from "./savedFerry.js";
import { SAVED_CHUNK_TABLE } from "../assets/savedChunkTable.js";
import { compressedChunkBytes } from "../assets/pkCompress.js";
import { compressChunks } from "../assets/chunkCompressor.js";
import {
  CityField, BuildingField, WalkerField, CITY_RECORD_SIZE, BUILDING_RECORD_SIZE, WALKER_RECORD_SIZE, BUILDING_CAPACITY,
  WALKER_CAPACITY, writeValue, isClearedRecord, VegetationFlagAt,
} from "./cityState.js";
import { FORMATION_RECORD_SIZE, FORMATION_CAPACITY, encodeFormationRecord } from "./military/formations.js";
import {
  STORAGE_RECORD_SIZE, STORAGE_CAPACITY, STORAGE_BUILDING_ID_OFFSET, STORAGE_IN_USE_OFFSET, STORAGE_EMPTY_ALL_OFFSET,
  STORAGE_RESOURCE_STATE_OFFSET, STORAGE_ACCEPT_AMOUNT_OFFSET, STORAGE_GET_AMOUNT_OFFSET, STORAGE_RESOURCE_COUNT,
} from "./hostConfig.js";
import { EVENT_RECORD, EVENT_RECORD_SIZE, EVENT_COUNT_BYTES, EVENT_CAPACITY, widenSection } from "../assets/saveFile.js";
import {
  MessageRecordField, MESSAGE_PHRASES_AT, MESSAGE_RECORD_SIZE, MESSAGE_CAPACITY, PHRASE_COUNT,
} from "./cityMessages.js";
import { TraderRecordField, TRADER_RECORD_SIZE, TRADER_RECORD_COUNT } from "./traderRecords.js";
import {
  OBJECT, ROUTE, POINT_BYTES, POINT_CAPACITY, CITY_FIELD, OBJECT_BYTES, OBJECT_CAPACITY, ROUTE_BYTES, ROUTE_CAPACITY,
  TRADE_TABLE_BYTES, TRADE_TABLE_CAPACITY, RESOURCE_COUNT, CITY_RECORD_BYTES, CITY_RECORD_COUNT, CITY_TRADER_SLOTS,
} from "./empire.js";
import { SAVED_SPOT, SAVED_SPOT_GROUPS, createMonumentRegistry } from "./monumentRegistry.js";
import { shrubsToTrees } from "./savedGameImages.js";
import { CART_IMAGE_PENDING } from "./walkerImages.js";
import { AUXILIARY_ENCODERS } from "./savedAuxiliaryChunks.js";
import { encodeMissionRecords } from "./missionRecords.js";

/** Version word the native writer stores (version cell set before the chunks are written). */
export const SAVE_FILE_VERSION = 160;
/** Chunks of a saved game (SavedSceneChunks). */
export const SAVED_CHUNK_COUNT = SAVED_CHUNK_TABLE.length;
/** Records of the stored schema chunk (the working table has 300 records, the rest zero). */
const SCHEMA_RECORDS = 300;
/** Fields of one stored schema record: codec, destination, element size, element count, migration pointer (all 32-bit). */
const SCHEMA_RECORD = Object.freeze({ codec: 0, destination: 1, elementSize: 2, elementCount: 3, migrations: 4, words: 5 });
/** Map tiles in a grid chunk (the 228 by 228 grid). */
const GRID_TILES = 51984;

/** Stored element widths by value type. */
const ELEMENT_BYTES = Object.freeze({ u8: 1, i8: 1, i16: 2, u16: 2, i32: 4, u32: 4 });

/** Saved chunk behind each entry of a .map file's table, in file order (WindowsCustomScenario.c mapChunks; null is the name word). */
const MAP_ENTRY_CHUNKS = Object.freeze([
  null, "fileVersion", "schemaPresent", "schema", "images", "edges", "terrain", "footprints", "random", "elevation",
  "randomFirst", "randomSecond", "cameraX", "cameraY", "scenario", "meadow", "events", "empireCitySlots", "empireObjects",
  "empireRoutes", "variation", "floodplain", "resourcePrices", "fertility",
]);

/**
 * Returns the loaded bytes of a chunk by its saved name, from a parsed saved game or a parsed .map file.
 * @param {{format?: string, sections: Object<string, {data: Uint8Array}>, sectionList?: Array<{data: Uint8Array}>}|null} parsed loaded file
 * @param {string} name saved chunk name
 * @returns {Uint8Array|null} the decoded bytes, or null when the file has no such chunk
 */
export function loadedChunk(parsed, name) {
  if (!parsed) return null;
  if (parsed.format === "map") {
    const index = MAP_ENTRY_CHUNKS.indexOf(name);
    const section = index < 0 ? null : parsed.sectionList?.[index];
    // The native map loader widens older stored records to the current ones (ChunkReadMigrate), as it does for a save.
    return section ? widenSection(section, SAVED_CHUNK_TABLE.find((row) => row[0] === name)).data : null;
  }
  return parsed.sections?.[name]?.data ?? null;
}

/**
 * Copies a typed array's elements into little-endian bytes.
 * @param {ArrayLike<number>} values grid values
 * @param {Function} ArrayType typed array constructor with the stored element type
 * @returns {Uint8Array} the bytes
 */
function bytesOf(values, ArrayType) {
  const typed = new ArrayType(values);
  return new Uint8Array(typed.buffer, typed.byteOffset, typed.byteLength).slice();
}

/** Field entries of each layout, listed once. */
const layoutEntries = new WeakMap();

/**
 * Writes the changed fields of one record over the section bytes. Each live value is compared with the value stored in the
 * unmodified bytes, so two fields that alias the same bytes cannot overwrite each other with a stale value.
 * @param {DataView} view bytes being written
 * @param {number} at record start
 * @param {Object} layout named field layout (offset, type, optional count, stride and fields)
 * @param {Object} record live record
 * @param {DataView} original the unmodified bytes
 * @returns {void}
 */
function overlayRecord(view, at, layout, record, original) {
  let entries = layoutEntries.get(layout);
  if (!entries) layoutEntries.set(layout, entries = Object.entries(layout));
  for (let e = 0; e < entries.length; e += 1) {
    const name = entries[e][0];
    const spec = entries[e][1];
    if (spec.group) continue;
    const live = record[name];
    if (live === undefined || live === null) continue;
    if (spec.fields) {
      for (let i = 0; i < spec.count; i += 1) {
        if (live[i]) overlayRecord(view, at + spec.offset + i * spec.stride, spec.fields, live[i], original);
      }
    } else if (spec.count) {
      const size = ELEMENT_BYTES[spec.type];
      for (let i = 0; i < spec.count; i += 1) {
        if (live[i] !== undefined && live[i] !== readStored(original, at + i * size, spec)) writeValue(view, at + i * size, spec, live[i]);
      }
    } else if (live !== readStored(original, at, spec)) {
      writeValue(view, at, spec, live);
    }
  }
}

/**
 * Reads one stored value.
 * @param {DataView} view bytes
 * @param {number} at record start
 * @param {{offset: number, type: string}} spec field definition
 * @returns {number} the value
 */
function readStored(view, at, spec) {
  const pos = at + spec.offset;
  switch (spec.type) {
    case "u8": return view.getUint8(pos);
    case "i8": return view.getInt8(pos);
    case "i16": return view.getInt16(pos, true);
    case "u16": return view.getUint16(pos, true);
    case "i32": return view.getInt32(pos, true);
    default: return view.getUint32(pos, true);
  }
}

/**
 * Overlays a table of live records on a copy of the chunk bytes.
 * @param {Uint8Array} bytes baseline chunk bytes (modified in place)
 * @param {Array<Object|undefined>} records live records, the index is the record id
 * @param {number} stride bytes per record
 * @param {number} capacity records in the chunk
 * @param {Object} layout named field layout
 * @param {(record: Object, index: number) => Object} [prepare] optional conversion of a live record to the layout's value shape
 * @returns {Uint8Array} the same bytes
 */
function overlayTable(bytes, records, stride, capacity, layout, prepare = (record) => record) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const original = new DataView(bytes.slice().buffer);
  const count = Math.min(records.length, capacity);
  for (let index = 0; index < count; index += 1) {
    const record = records[index];
    if (!record) continue;
    const at = index * stride;
    // A slot the game cleared and filled again holds nothing of the loaded record: union members that lie partly over each
    // other (a granary stock over the services of a house) would else write their zeros over the live member.
    if (isClearedRecord(record)) {
      bytes.fill(0, at, at + stride);
      new Uint8Array(original.buffer, at, stride).fill(0);
    }
    overlayRecord(view, at, layout, prepare(record, index), original);
  }
  return bytes;
}

/** Message record layout: the stored fields and the phrase ids after them (cityMessages.js). */
const MESSAGE_LAYOUT = Object.freeze({
  ...MessageRecordField,
  phrases: { offset: MESSAGE_PHRASES_AT, type: "i16", count: PHRASE_COUNT },
});

/** Storage record layout (hostConfig.js decodeStorages). */
const STORAGE_LAYOUT = Object.freeze({
  buildingId: { offset: STORAGE_BUILDING_ID_OFFSET, type: "i16" },
  inUse: { offset: STORAGE_IN_USE_OFFSET, type: "u8" },
  emptyAll: { offset: STORAGE_EMPTY_ALL_OFFSET, type: "u8" },
  resourceState: { offset: STORAGE_RESOURCE_STATE_OFFSET, type: "u8", count: STORAGE_RESOURCE_COUNT },
  acceptAmount: { offset: STORAGE_ACCEPT_AMOUNT_OFFSET, type: "i16", count: STORAGE_RESOURCE_COUNT },
  getAmount: { offset: STORAGE_GET_AMOUNT_OFFSET, type: "i16", count: STORAGE_RESOURCE_COUNT },
});

/** Empire object fields the port decodes (empire.js decodeEmpireObjects), by the OBJECT offsets. */
const EMPIRE_OBJECT_LAYOUT = Object.freeze({
  kind: { offset: OBJECT.kind, type: "u8" },
  animationFrame: { offset: OBJECT.animationFrame, type: "u8" },
  x: { offset: OBJECT.x, type: "i16" },
  y: { offset: OBJECT.y, type: "i16" },
  imageWidth: { offset: OBJECT.imageWidth, type: "i16" },
  imageHeight: { offset: OBJECT.imageHeight, type: "i16" },
  imageId: { offset: OBJECT.imageId, type: "u16" },
  textAlign: { offset: OBJECT.textAlign, type: "u8" },
  cityType: { offset: OBJECT.cityType, type: "u8" },
  nameId: { offset: OBJECT.nameId, type: "u8" },
  routeId: { offset: OBJECT.routeId, type: "u8" },
  isOpen: { offset: OBJECT.isOpen, type: "u8" },
  costToOpen: { offset: OBJECT.costToOpen, type: "i16" },
  invasionPathId: { offset: OBJECT.invasionPathId, type: "u8" },
  invasionYears: { offset: OBJECT.invasionYears, type: "u8" },
});

/** Empire route fields the port decodes (empire.js decodeEmpireRoutes); the points are written separately. */
const EMPIRE_ROUTE_LAYOUT = Object.freeze({
  step: { offset: ROUTE.step, type: "u8" },
  kind: { offset: ROUTE.kind, type: "u8" },
  pathLength: { offset: ROUTE.pathLength, type: "i32" },
  firstObject: { offset: ROUTE.firstObject, type: "i16" },
  lastObject: { offset: ROUTE.lastObject, type: "i16" },
  pointCount: { offset: ROUTE.pointCount, type: "u8" },
});

/** Empire city record fields (empire.js decodeEmpireCities). */
const EMPIRE_CITY_LAYOUT = Object.freeze({
  inUse: { offset: CITY_FIELD.inUse, type: "u8" },
  routeId: { offset: CITY_FIELD.routeId, type: "u8" },
  isOpen: { offset: CITY_FIELD.isOpen, type: "u8" },
  kind: { offset: CITY_FIELD.kind, type: "u8" },
  buys: { offset: CITY_FIELD.buys, type: "u8", count: RESOURCE_COUNT },
  sells: { offset: CITY_FIELD.sells, type: "u8", count: RESOURCE_COUNT },
  traderEntryDelay: { offset: CITY_FIELD.traderEntryDelay, type: "i16" },
  traderBlocked: { offset: CITY_FIELD.traderBlocked, type: "i16" },
  traderWalkers: { offset: CITY_FIELD.traderWalkers, type: "i16", count: CITY_TRADER_SLOTS },
});

/** Path pointer and capacity cells of an empire route record that ClearRouteBuffers empties before the write. */
const ROUTE_PATH_CELLS = Object.freeze({
  path: { offset: ROUTE.pathBuffer, type: "u32" },
  pathLength: { offset: ROUTE.pathLength, type: "i32" },
  pathCapacity: { offset: ROUTE.pathCapacity, type: "i32" },
});

/** Index of the first population milestone flag in the chunk (its first byte is unused). */
const MILESTONE_FIRST = 1;

/** Saved vegetation rate fields (cityState.js VegetationRateField). */
const VEGETATION_FIELDS = Object.freeze(["landBase", "waterBase", "landExtra", "waterExtra"]);

/** Bytes of one name of the names chunk, the place of the player's name among them (the second) and a name byte's mask. */
const NAME_BYTES = 32;
const PLAYER_NAME_INDEX = 1;
const NAME_BYTE_MASK = 255;

/**
 * Stores the player's name, with its terminator, as the name of the game: the second name of the names chunk. The
 * original copies it there when a scenario starts (ScenarioNewGameSetup, ScenarioStartMission), at the end of every
 * load (LoadFile) and before every write of a saved game (ScenarioSaveFullLive). The bytes after the terminator keep
 * their values.
 * @param {Uint8Array} names bytes of the names chunk (changed in place)
 * @param {string} playerName the player's name of the settings
 * @returns {void}
 */
export function storePlayerName(names, playerName) {
  const at = PLAYER_NAME_INDEX * NAME_BYTES;
  const length = Math.min(playerName.length, NAME_BYTES - 1);
  for (let i = 0; i < length; i += 1) names[at + i] = playerName.charCodeAt(i) & NAME_BYTE_MASK;
  names[at + length] = 0;
}

/**
 * Builds the context an encoder works with.
 * @param {Object} source live source (see serializeLiveSaveGame)
 * @param {Array} shape chunk table row
 * @returns {Object} context with the live state, the grids, the loaded file and a baseline copier
 */
function contextFor(source, shape) {
  const [name, , size, count] = shape;
  const bytes = size * count;
  return {
    name,
    bytes,
    source,
    state: source.state ?? null,
    grids: source.grids ?? source.state?.grids ?? null,
    parsed: source.parsed ?? null,
    /** The loaded bytes of this chunk as a fresh copy of the chunk size, zeros when the file had none. */
    baseline() {
      const loaded = loadedChunk(source.parsed, name);
      const out = new Uint8Array(bytes);
      if (loaded) out.set(loaded.subarray(0, Math.min(bytes, loaded.length)));
      return out;
    },
  };
}

/**
 * Creates an encoder for a one-value chunk read from the live state.
 * @param {(ctx: Object) => (number|undefined)} read live value, undefined when the port holds none
 * @param {string} type stored type (u8, i16, i32 or u32)
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function scalar(read, type) {
  return (ctx) => {
    const value = read(ctx);
    if (value === undefined || value === null || Number.isNaN(Number(value))) return null;
    const bytes = ctx.baseline();
    writeValue(new DataView(bytes.buffer), 0, { offset: 0, type }, Math.trunc(Number(value)));
    return bytes;
  };
}

/**
 * Creates an encoder for a per-tile grid held by the live grids.
 * @param {string} property name on the grids object
 * @param {Function} ArrayType typed array constructor with the stored element type
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function grid(property, ArrayType) {
  return (ctx) => {
    const values = ctx.grids?.[property];
    return values && values.length === GRID_TILES ? bytesOf(values, ArrayType) : null;
  };
}

/**
 * Creates an encoder for a table of records held by the live state.
 * @param {(ctx: Object) => (Array|undefined)} read live records
 * @param {number} stride bytes per record
 * @param {number} capacity records in the chunk
 * @param {Object} layout named field layout
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function table(read, stride, capacity, layout, prepare) {
  return (ctx) => {
    const records = read(ctx);
    return Array.isArray(records) ? overlayTable(ctx.baseline(), records, stride, capacity, layout, prepare) : null;
  };
}

/**
 * A walker record as the file holds it. The native record holds runtime image ids only: a picture that no walker pass has
 * turned into its image id yet (the placeholders of walkerImages.js) is written as no picture, which is what a walker
 * holds before its first action.
 * @param {Object} record live walker record
 * @returns {Object} the record, or a copy without the placeholders
 */
function savedWalker(record) {
  const pendingImage = (record.imageId ?? 0) < 0;
  const pendingCart = record.cartImageId === CART_IMAGE_PENDING;
  if (!pendingImage && !pendingCart) return record;
  return { ...record, imageId: pendingImage ? 0 : record.imageId, cartImageId: pendingCart ? 0 : record.cartImageId };
}

/**
 * Encodes the empire object chunk (ChunkEmpireObjects).
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeEmpireObjects(ctx) {
  const objects = ctx.state?.empire?.objects;
  if (!Array.isArray(objects)) return null;
  const bytes = ctx.baseline();
  const live = [];
  // The records in use behind the first unused one take part in the picture refresh of a load, so they are written too.
  for (const object of [...objects, ...(ctx.state.empire.strayObjects ?? [])]) {
    live[object.index] = { ...object, isOpen: object.scenarioIsOpen ?? (object.isOpen ? 1 : 0) };
  }
  return overlayTable(bytes, live, OBJECT_BYTES, OBJECT_CAPACITY, EMPIRE_OBJECT_LAYOUT);
}

/**
 * Encodes the empire route chunk (ChunkEmpireRoutes) as the writer leaves it after ClearRouteBuffers: route 0 has no points and
 * no path length, and no route keeps a path buffer.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeEmpireRoutes(ctx) {
  const routes = ctx.state?.empire?.routes;
  if (!Array.isArray(routes)) return null;
  const bytes = ctx.baseline();
  const view = new DataView(bytes.buffer);
  const original = new DataView(bytes.slice().buffer);
  for (const route of routes) {
    const at = route.index * ROUTE_BYTES;
    if (route.index >= ROUTE_CAPACITY) continue;
    overlayRecord(view, at, EMPIRE_ROUTE_LAYOUT, route, original);
    for (let p = 0; p < Math.min(route.points.length, POINT_CAPACITY); p += 1) {
      const pointAt = at + ROUTE.points + p * POINT_BYTES;
      const stored = { x: view.getInt16(pointAt, true), y: view.getInt16(pointAt + 2, true) };
      if (stored.x !== route.points[p].x) view.setInt16(pointAt, route.points[p].x, true);
      if (stored.y !== route.points[p].y) view.setInt16(pointAt + 2, route.points[p].y, true);
    }
  }
  for (let index = 0; index < Math.min(ROUTE_CAPACITY, bytes.length / ROUTE_BYTES); index += 1) {
    const at = index * ROUTE_BYTES;
    writeValue(view, at, ROUTE_PATH_CELLS.path, 0);
    writeValue(view, at, ROUTE_PATH_CELLS.pathCapacity, 0);
  }
  writeValue(view, 0, ROUTE_PATH_CELLS.pathLength, 0);
  writeValue(view, 0, EMPIRE_ROUTE_LAYOUT.pointCount, 0);
  return bytes;
}

/**
 * Encodes a trade table chunk (ChunkTradeLimits and ChunkTradeAmounts): one row of 36 resource amounts per route.
 * @param {"limits"|"traded"} key empire property holding the rows
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function tradeTable(key) {
  return (ctx) => {
    const rows = ctx.state?.empire?.[key];
    if (!Array.isArray(rows)) return null;
    const bytes = ctx.baseline();
    const view = new DataView(bytes.buffer);
    for (let row = 0; row < Math.min(rows.length, TRADE_TABLE_CAPACITY); row += 1) {
      for (let r = 0; r < RESOURCE_COUNT; r += 1) {
        const at = row * TRADE_TABLE_BYTES + r * ELEMENT_BYTES.i32;
        if (rows[row][r] !== undefined && view.getInt32(at, true) !== rows[row][r]) view.setInt32(at, rows[row][r], true);
      }
    }
    return bytes;
  };
}

/**
 * Encodes the monument work spots of one group (the monument spot chunks), record by record in the order of the spot table.
 * @param {{count: number, spots: (registry: Object) => (Array<Object>|undefined)}} group registry group
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function monumentSpots(group) {
  return (ctx) => {
    const registry = ctx.state?.monumentAnimation;
    const spots = registry ? group.spots(registry) : null;
    if (!spots || spots.length < group.count) return null;
    const bytes = ctx.baseline();
    const view = new DataView(bytes.buffer);
    const fields = [
      ["script", SAVED_SPOT.script, "i32"], ["sequence", SAVED_SPOT.sequence, "i32"], ["frame", SAVED_SPOT.frame, "i32"],
      ["workRemaining", SAVED_SPOT.workRemaining, "i32"], ["mode", SAVED_SPOT.mode, "i16"],
      ["walkerId", SAVED_SPOT.walkerId, "i16"], ["walkerAction", SAVED_SPOT.walkerAction, "u8"],
      ["reverse", SAVED_SPOT.reverse, "u8"],
    ];
    spots.slice(0, group.count).forEach((spot, index) => {
      for (const [name, offset, type] of fields) {
        const value = spot[name];
        if (value !== undefined && readStored(view, index * SAVED_SPOT.size, { offset, type }) !== value) {
          writeValue(view, index * SAVED_SPOT.size, { offset, type }, value);
        }
      }
    });
    return bytes;
  };
}

/**
 * The monument spot chunks as the program holds its spot tables when it starts (the scene tables of the executable). A
 * loaded game overwrites them and a new game on a map leaves them, so they are what such a game holds until a monument is
 * placed.
 * @returns {Object<string, Uint8Array>} the chunk bytes by chunk name
 */
export function startSpotChunks() {
  const state = { monumentAnimation: createMonumentRegistry({}) };
  return Object.fromEntries(SAVED_SPOT_GROUPS.map((group) => {
    const shape = SAVED_CHUNK_TABLE.find((row) => row[0] === group.section);
    return [group.section, monumentSpots(group)(contextFor({ state }, shape))];
  }));
}

/**
 * Encodes the message chunk (ChunkMessages) from the message queue.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeMessages(ctx) {
  const records = ctx.state?.cityMessages?.records;
  if (!Array.isArray(records)) return null;
  const original = ctx.baseline();
  const stored = new DataView(original.buffer);
  return overlayTable(original.slice(), records, MESSAGE_RECORD_SIZE, MESSAGE_CAPACITY, MESSAGE_LAYOUT, (record, index) => {
    const at = index * MESSAGE_RECORD_SIZE;
    const storedRead = stored.getUint8(at + MessageRecordField.isRead.offset);
    return { ...record, isRead: record.isRead ? (storedRead !== 0 ? storedRead : 1) : 0 };
  });
}

/**
 * Encodes the trade boat chunk (ChunkTradeBoats) from the trader record ring.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeTradeBoats(ctx) {
  const records = ctx.state?.traderTable?.records;
  return Array.isArray(records) ? overlayTable(ctx.baseline(), records, TRADER_RECORD_SIZE, TRADER_RECORD_COUNT, TraderRecordField) : null;
}

/**
 * Encodes the scenario events chunk (ChunkEvents): the count word then the event records.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeEvents(ctx) {
  const events = ctx.state?.scenarioEvents;
  if (!Array.isArray(events)) return null;
  const bytes = ctx.baseline();
  // Follow-up events that a loss or a request appended raise the count.
  new DataView(bytes.buffer).setInt32(0, Math.min(events.length, EVENT_CAPACITY), true);
  const records = new Uint8Array(bytes.buffer, EVENT_COUNT_BYTES, EVENT_CAPACITY * EVENT_RECORD_SIZE);
  overlayTable(records, events, EVENT_RECORD_SIZE, EVENT_CAPACITY, EVENT_RECORD);
  return bytes;
}

/**
 * Encodes the population milestone flags (ChunkPopulationMilestones).
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeMilestones(ctx) {
  const flags = ctx.state?.populationMilestones;
  if (!Array.isArray(flags)) return null;
  const bytes = ctx.baseline();
  flags.forEach((flag, index) => {
    if (MILESTONE_FIRST + index < bytes.length && (bytes[MILESTONE_FIRST + index] !== 0) !== (flag !== 0)) bytes[MILESTONE_FIRST + index] = flag ? 1 : 0;
  });
  return bytes;
}

/**
 * Encodes the vegetation rates (ChunkVegetationRates): the four rates, then the found and present flags of the growth step.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeVegetation(ctx) {
  const rates = ctx.state?.vegetationRates;
  if (!rates) return null;
  const bytes = ctx.baseline();
  const view = new DataView(bytes.buffer);
  VEGETATION_FIELDS.forEach((name, index) => {
    if (rates[name] !== undefined) view.setInt32(index * ELEMENT_BYTES.i32, rates[name], true);
  });
  const { treesFound, reedsFound, vegetation } = ctx.state;
  if (treesFound !== undefined) bytes[VegetationFlagAt.treesFound] = treesFound ? 1 : 0;
  if (reedsFound !== undefined) bytes[VegetationFlagAt.reedsFound] = reedsFound ? 1 : 0;
  if (vegetation) {
    bytes[VegetationFlagAt.treesPresent] = vegetation.waterPresent ? 1 : 0;
    bytes[VegetationFlagAt.reedsPresent] = vegetation.landPresent ? 1 : 0;
  }
  return bytes;
}

/**
 * Encodes the message delay counters (ChunkMessageDelays).
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeMessageDelays(ctx) {
  const delays = ctx.state?.messageDelays;
  return delays ? bytesOf(delays, Int32Array) : null;
}

/**
 * Encodes the tutorial flag bytes (ChunkTutorialFlags).
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeTutorialFlags(ctx) {
  const flags = ctx.state?.tutorialFlags;
  if (!Array.isArray(flags) || flags.length === 0) return null;
  const bytes = ctx.baseline();
  flags.forEach((flag, index) => {
    if (index < bytes.length) bytes[index] = flag;
  });
  return bytes;
}

/**
 * Encodes the selected empire object word: the 1-based object index, or the loaded value when no city is selected.
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeSelectedEmpireObject(ctx) {
  const selected = ctx.state?.empire?.selected;
  if (selected === undefined || selected < 0) return null;
  const bytes = ctx.baseline();
  new DataView(bytes.buffer).setInt32(0, selected + 1, true);
  return bytes;
}

/**
 * Encodes the empire city record chunk (ChunkEmpireCities).
 * @param {Object} ctx encoder context
 * @returns {Uint8Array|null} chunk bytes
 */
function encodeEmpireCities(ctx) {
  const cities = ctx.state?.empire?.cities;
  return Array.isArray(cities) ? overlayTable(ctx.baseline(), cities, CITY_RECORD_BYTES, CITY_RECORD_COUNT, EMPIRE_CITY_LAYOUT) : null;
}

/**
 * Encodes the camera chunks from the view's top-left cell.
 * @param {"row"|"column"} axis cell axis
 * @returns {(ctx: Object) => (Uint8Array|null)} the encoder
 */
function cameraCell(axis) {
  return scalar((ctx) => ctx.source.cameraCell?.()?.[axis], "u32");
}

/** Encoders by chunk name: live state to chunk bytes, or null to keep the loaded bytes. */
const ENCODERS = Object.freeze({
  // The write stores the player's name as the name of the game (ScenarioSaveFullLive).
  playerNames: (ctx) => {
    const name = ctx.state?.hostSettings?.playerName;
    if (typeof name !== "string") return null;
    const bytes = ctx.baseline();
    storePlayerName(bytes, name);
    return bytes;
  },
  missionId: scalar((ctx) => ctx.state?.missionId, "u8"),
  tickCounter: scalar((ctx) => ctx.state?.tick, "u32"),
  day: scalar((ctx) => ctx.state?.day, "u32"),
  month: scalar((ctx) => ctx.state?.month, "u32"),
  year: scalar((ctx) => ctx.state?.year, "i32"),
  totalDays: scalar((ctx) => ctx.state?.totalDays, "u32"),
  currentCity: scalar((ctx) => ctx.state?.currentCity, "u32"),
  randomFirst: scalar((ctx) => ctx.state?.rng?.values?.seed1, "u32"),
  randomSecond: scalar((ctx) => ctx.state?.rng?.values?.seed2, "u32"),
  cityOrientation: scalar((ctx) => ctx.grids?.orientation, "u32"),
  cameraX: cameraCell("column"),
  cameraY: cameraCell("row"),
  difficulty: scalar((ctx) => ctx.state?.difficulty, "i32"),
  isCustomScenario: scalar((ctx) => ctx.state?.scenarioMode, "i32"),
  deadlineYear: scalar((ctx) => ctx.state?.scenario?.deadlineYear, "i32"),
  highestBuilding: scalar((ctx) => ctx.state?.highestBuildingId, "i32"),
  highestBuildingEver: scalar((ctx) => ctx.state?.highestBuildingEver, "i32"),
  nextBuildingSerial: scalar((ctx) => ctx.state?.allocation?.nextSerial, "i32"),
  locustCountdown: scalar((ctx) => ctx.state?.locustCountdown, "i32"),
  hailstormCountdown: scalar((ctx) => ctx.state?.hailstormCountdown, "i32"),
  frogsCountdown: scalar((ctx) => ctx.state?.frogsCountdown, "i32"),
  pyramidSpeedupCountdown: scalar((ctx) => ctx.state?.pyramidSpeedupCountdown, "i32"),
  sweepTotal: scalar((ctx) => ctx.state?.sweepTotal, "i32"),
  /* Entry and exit flag tiles of the last flag placement (native PlaceMarker writes entryX, entryY, entryTile and the exit ones). */
  entryX: scalar((ctx) => ctx.state?.entryFlag?.x, "i32"),
  entryY: scalar((ctx) => ctx.state?.entryFlag?.y, "i32"),
  entryTile: scalar((ctx) => ctx.state?.entryFlag?.index, "i32"),
  exitX: scalar((ctx) => ctx.state?.exitFlag?.x, "i32"),
  exitY: scalar((ctx) => ctx.state?.exitFlag?.y, "i32"),
  exitTile: scalar((ctx) => ctx.state?.exitFlag?.index, "i32"),
  sweepCountdown: scalar((ctx) => ctx.state?.sweepCountdown, "i32"),
  soldiersAvailable: scalar((ctx) => ctx.state?.soldiersAvailable, "i32"),
  mummyLimit: scalar((ctx) => ctx.state?.mummyLimit, "i32"),
  scenario: (ctx) => {
    const data = ctx.state?.scenarioMetadata?.data;
    const bytes = ctx.baseline();
    if (data?.length === bytes.length) bytes.set(data);
    return bytes;
  },
  repairAttempts: scalar((ctx) => ctx.state?.repairAttempts, "i32"),
  repairFailures: scalar((ctx) => ctx.state?.repairFailures, "i32"),
  routeSearchCount: scalar((ctx) => ctx.state?.routeSearchCount, "i32"),
  weightedRouteCount: scalar((ctx) => ctx.state?.weightedRouteCount, "i32"),
  firstTutorialActive: scalar((ctx) => ctx.state?.firstTutorialActive, "i32"),
  tutorialCounter: scalar((ctx) => ctx.state?.tutorialCounter, "i32"),
  invasionSequence: scalar((ctx) => ctx.state?.invasionCounter, "i16"),
  nextTradeBoat: scalar((ctx) => ctx.state?.traderTable?.nextIndex, "u32"),
  nextMessageSequence: scalar((ctx) => ctx.state?.cityMessages?.nextSequence, "u32"),
  messageCount: scalar((ctx) => ctx.state?.cityMessages?.messagesUsed, "u32"),
  newestMessage: scalar((ctx) => ctx.state?.cityMessages?.newestIndex, "u32"),
  empireScrollX: scalar((ctx) => ctx.state?.empire?.scroll?.x, "i32"),
  empireScrollY: scalar((ctx) => ctx.state?.empire?.scroll?.y, "i32"),
  selectedEmpireObject: encodeSelectedEmpireObject,
  images: grid("images", Uint32Array),
  edges: grid("edges", Uint8Array),
  buildingIds: grid("buildingIds", Int16Array),
  terrain: grid("terrain", Uint32Array),
  canalWater: grid("canalWater", Uint8Array),
  walkerIds: grid("walkerIds", Int16Array),
  footprints: grid("footprints", Uint8Array),
  buildingDamage: (ctx) => grid(ctx.grids?.tileDirection ? "tileDirection" : "buildingDamage", Uint8Array)(ctx),
  random: grid("random", Uint8Array),
  desirability: grid("desirability", Uint8Array),
  heat: grid("heat", Int16Array),
  serviceVisits: grid("serviceVisits", Uint32Array),
  meadow: grid("meadow", Uint8Array),
  fertility: grid("fertility", Uint8Array),
  variation: grid("variation", Uint8Array),
  walkers: table((ctx) => ctx.state?.walkers, WALKER_RECORD_SIZE, WALKER_CAPACITY, WalkerField, savedWalker),
  buildings: table((ctx) => ctx.state?.buildings, BUILDING_RECORD_SIZE, BUILDING_CAPACITY, BuildingField),
  cities: table((ctx) => ctx.state?.cities, CITY_RECORD_SIZE, 2, CityField),
  storages: table((ctx) => ctx.state?.storages, STORAGE_RECORD_SIZE, STORAGE_CAPACITY, STORAGE_LAYOUT),
  formations: (ctx) => {
    const formations = ctx.state?.formations;
    if (!Array.isArray(formations)) return null;
    const bytes = ctx.baseline();
    const view = new DataView(bytes.buffer);
    formations.slice(0, FORMATION_CAPACITY).forEach((record, index) => {
      if (record) encodeFormationRecord(view, index * FORMATION_RECORD_SIZE, record);
    });
    return bytes;
  },
  messages: encodeMessages,
  messageDelays: encodeMessageDelays,
  tradeBoats: encodeTradeBoats,
  events: encodeEvents,
  populationMilestones: encodeMilestones,
  vegetationRates: encodeVegetation,
  /* The start of the records the running mission started with (missionRecords.js); a state without them writes the loaded bytes. */
  missionRecords: (ctx) => (ctx.state?.missionRecords ? encodeMissionRecords(ctx.baseline(), ctx.state.missionRecords.started) : null),
  tutorialFlags: encodeTutorialFlags,
  ferryQueues: encodeFerryQueues,
  ferryPaths: encodeFerryPaths,
  undoCanals: (ctx) => grid("canalWater", Uint8Array)({ grids: ctx.state?.undoTimer?.saved }),
  undoBuildingDamage: (ctx) => grid("tileDirection", Uint8Array)({ grids: ctx.state?.undoTimer?.saved }),
  empireObjects: encodeEmpireObjects,
  empireRoutes: encodeEmpireRoutes,
  empireCities: encodeEmpireCities,
  tradeLimits: tradeTable("limits"),
  tradeAmounts: tradeTable("traded"),
  ...Object.fromEntries(SAVED_SPOT_GROUPS.map((group) => [group.section, monumentSpots(group)])),
  ...AUXILIARY_ENCODERS,
});

/**
 * Chunk names that this writer encodes from live state.
 * @returns {string[]} names in table order
 */
export function encodedChunkNames() {
  return SAVED_CHUNK_TABLE.map((row) => row[0]).filter((name) => ENCODERS[name] !== undefined);
}

/**
 * Chunk names that this writer carries over from the loaded file because the port holds no live state for them.
 * @returns {string[]} names in table order
 */
export function passThroughChunkNames() {
  return SAVED_CHUNK_TABLE.map((row) => row[0]).filter((name) => ENCODERS[name] === undefined);
}

/**
 * Applies the native pre-write terrain step (MapTerrainShrubToTree) to the live grids when their surface bounds are known.
 * @param {Object|null} grids live grids
 * @returns {void}
 */
function prepareGrids(grids) {
  if (grids?.terrain && grids.surfaceBounds) shrubsToTrees(grids);
}

/**
 * Builds the 181 chunks of a saved game from the live source: the decoded bytes of every chunk.
 * @param {{parsed?: Object, state?: Object, grids?: Object, cameraCell?: () => {row: number, column: number}}} source live source:
 *   the loaded file (parsed), the city state, the live grids (state.grids when absent) and the view's top-left cell
 * @returns {Array<{name: string, codec: number, elementSize: number, elementCount: number, data: Uint8Array}>} the chunks in file order
 */
export function buildSavedChunks(source) {
  prepareGrids(source.grids ?? source.state?.grids ?? null);
  const chunks = SAVED_CHUNK_TABLE.map((shape) => {
    const [name, codec, elementSize, elementCount] = shape;
    const ctx = contextFor(source, shape);
    const encoded = ENCODERS[name]?.(ctx) ?? null;
    return { name, codec, elementSize, elementCount, data: encoded ?? ctx.baseline() };
  });
  const byName = Object.fromEntries(chunks.map((chunk) => [chunk.name, chunk]));
  new DataView(byName.fileVersion.data.buffer).setUint32(0, SAVE_FILE_VERSION, true);
  new DataView(byName.schemaPresent.data.buffer).setUint32(0, SAVED_CHUNK_COUNT, true);
  byName.schema.data = buildSchemaChunk();
  return chunks;
}

/**
 * Encodes single chunks of the live source: the bytes buildSavedChunks gives them.
 * @param {{parsed?: Object, state?: Object, grids?: Object}} source live source (see buildSavedChunks)
 * @param {ReadonlyArray<string>} names saved chunk names
 * @returns {Object<string, Uint8Array>} the bytes by chunk name
 */
export function encodeChunks(source, names) {
  return Object.fromEntries(names.map((name) => {
    const ctx = contextFor(source, SAVED_CHUNK_TABLE.find((row) => row[0] === name));
    return [name, ENCODERS[name]?.(ctx) ?? ctx.baseline()];
  }));
}

/**
 * Builds the stored schema chunk: one record per chunk of the table, then zero records up to the working table size.
 * @returns {Uint8Array} the chunk bytes
 */
function buildSchemaChunk() {
  const words = new Uint32Array(SCHEMA_RECORDS * SCHEMA_RECORD.words);
  SAVED_CHUNK_TABLE.forEach(([, codec, size, count, destination], index) => {
    const at = index * SCHEMA_RECORD.words;
    words[at + SCHEMA_RECORD.codec] = codec;
    words[at + SCHEMA_RECORD.destination] = destination;
    words[at + SCHEMA_RECORD.elementSize] = size;
    words[at + SCHEMA_RECORD.elementCount] = count;
    words[at + SCHEMA_RECORD.migrations] = 0;
  });
  return new Uint8Array(words.buffer);
}

/**
 * Serializes the live game into a saved-game file in the native format.
 * @param {{parsed?: Object, state?: Object, grids?: Object, cameraCell?: () => {row: number, column: number}}} source see buildSavedChunks
 * @returns {ArrayBuffer} the file bytes
 */
export function serializeLiveSaveGame(source) {
  return joinParts(buildSavedChunks(source).map((chunk) => (chunk.codec === 0 ? chunk.data : compressedChunkBytes(chunk.data))));
}

/**
 * Serializes the live game like serializeLiveSaveGame, but only takes the picture of the state at once; the chunks are
 * compressed in a worker while the city runs on.
 * @param {{parsed?: Object, state?: Object, grids?: Object, cameraCell?: () => {row: number, column: number}}} source see buildSavedChunks
 * @returns {Promise<ArrayBuffer>} the file bytes, the same as those of serializeLiveSaveGame
 */
export async function serializeLiveSaveGameInBackground(source) {
  const chunks = buildSavedChunks(source);
  const packed = await compressChunks(chunks.filter((chunk) => chunk.codec !== 0).map((chunk) => chunk.data));
  let next = 0;
  return joinParts(chunks.map((chunk) => (chunk.codec === 0 ? chunk.data : packed[next++])));
}

/**
 * Joins the stored chunks into the file.
 * @param {Uint8Array[]} parts stored bytes of every chunk in file order
 * @returns {ArrayBuffer} the file bytes
 */
function joinParts(parts) {
  const out = new Uint8Array(parts.reduce((sum, part) => sum + part.length, 0));
  let at = 0;
  for (const part of parts) {
    out.set(part, at);
    at += part.length;
  }
  return out.buffer;
}

/**
 * Decodes the per-tile grids of a parsed saved game into the arrays the live city holds (host helper: the arrays the renderer would read).
 * @param {Object} parsed parsed saved game
 * @returns {Object} grids with images, edges, buildingIds, terrain, canalWater, walkerIds, footprints, tileDirection, random,
 *   desirability, meadow, fertility, variation, oldTypes, serviceVisits, heat, elevation and orientation
 */
export function savedGridsOf(parsed) {
  const read = (name, ArrayType) => {
    const data = loadedChunk(parsed, name);
    const out = new ArrayType(GRID_TILES);
    if (data && data.length === GRID_TILES * out.BYTES_PER_ELEMENT) new Uint8Array(out.buffer).set(data);
    return out;
  };
  const orientation = loadedChunk(parsed, "cityOrientation");
  return {
    images: read("images", Uint32Array),
    edges: read("edges", Uint8Array),
    buildingIds: read("buildingIds", Int16Array),
    terrain: read("terrain", Uint32Array),
    canalWater: read("canalWater", Uint8Array),
    walkerIds: read("walkerIds", Int16Array),
    footprints: read("footprints", Uint8Array),
    tileDirection: read("buildingDamage", Uint8Array),
    random: read("random", Uint8Array),
    desirability: new Int8Array(read("desirability", Uint8Array).buffer),
    meadow: read("meadow", Uint8Array),
    fertility: read("fertility", Uint8Array),
    variation: read("variation", Uint8Array),
    oldTypes: read("buildingTypes", Uint8Array),
    serviceVisits: read("serviceVisits", Uint32Array),
    heat: read("heat", Int16Array),
    elevation: read("elevation", Uint8Array),
    orientation: orientation ? new DataView(orientation.buffer, orientation.byteOffset, orientation.byteLength).getUint32(0, true) : 0,
  };
}
