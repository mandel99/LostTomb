/**
 * Readers for the game's chunked files: scenario maps (.map) and saved games (.sav).
 * A file is a stream of chunks; each chunk is described by a (codec, elementSize, elementCount) record.
 * The record table is itself stored as a chunk, so the reader learns the layout from the file.
 * Sections keep their stored bytes and compression state so a future writer can round-trip them.
 */
import { explode } from "./pkExplode.js";
import { BinaryReader, decodeCString } from "./binaryReader.js";
import { implode } from "./pkImplode.js";
import { SAVED_CHUNK_TABLE } from "./savedChunkTable.js";

/** Chunk codec values from the C ChunkDescriptor: plain bytes or a compressed chunk with a 4-byte prefix. */
const ChunkCodec = Object.freeze({ Plain: 0, Compressed: 1 });
/** Prefix value marking a compressed-codec chunk that is stored uncompressed. */
const UNCOMPRESSED_PREFIX = 2147483648;
/** Prefix value of a chunk that is all zeros and has no payload. */
const ZERO_PREFIX = 0;
/** Bytes of one stored record: codec, destination, elementSize, elementCount, migrations. */
const RECORD_SIZE = 20;
/** Records in the stored schema table. */
const SCHEMA_RECORD_LIMIT = 300;
/** Map grids are 228 by 228 cells (the 51984-element tile arrays). */
const GRID_SIDE = 228;
/** Magic at the start of a .map file. */
const MAP_MAGIC = "MAPS";

/** Saved-game chunk names in file order (from the C SavedChunk enum). */
export const SAVED_CHUNK_NAMES = Object.freeze([
  "missionId", "campaign", "previousCampaignLink", "campaignLink", "fileVersion", "schemaPresent",
  "schema", "images", "edges", "buildingIds", "terrain", "canalWater",
  "walkerIds", "footprints", "buildingDamage", "random", "desirability", "elevation",
  "heat", "undoCanals", "undoBuildingDamage", "walkers", "routeWalkerIds", "routeSteps",
  "formations", "highestFormationId", "lastLegionId", "legionCount", "cities", "cityHeader",
  "playerNames", "currentCity", "buildings", "cityOrientation", "tickCounter", "day",
  "month", "year", "totalDays", "highestBuildingEver", "locustCountdown", "randomFirst",
  "randomSecond", "cameraX", "cameraY", "graphMode", "hailstormCountdown", "empireScrollX",
  "empireScrollY", "selectedEmpireObject", "empireCities", "industryTotal", "industryActive", "resourcePrices",
  "citizenNames", "homelessNames", "laborerNames", "patricianNames", "hunterNames", "marketNames",
  "deliveryBoyNames", "tradeShipNames", "tradeCaravanNames", "entertainerNames", "musicianNames", "dancerNames",
  "osirisPriestNames", "raPriestNames", "ptahPriestNames", "sethPriestNames", "bastPriestNames", "teacherNames",
  "healthWorkerNames", "embalmerNames", "firemanNames", "scenario", "deadlineYear", "messages",
  "nextMessageSequence", "messageCount", "newestMessage", "populationMilestones", "messageCounts", "messageDelays",
  "burningTotal", "burningScratch", "walkerSequence", "startingFavor", "personalSavings", "missionRunCount",
  "unusedEmpireRecords", "isCustomScenario", "citySounds", "highestBuilding", "tradeBoats", "nextTradeBoat",
  "burningList", "wellList", "waterLiftList", "firstTutorialActive", "tutorialCounter", "firstEnemyExtraNames",
  "secondEnemyExtraNames", "thirdEnemyExtraNames", "fourthEnemyExtraNames", "frogsCountdown", "pyramidSpeedupCountdown", "sweepTotal",
  "formationTotal3", "formationTotal2", "formationTotal1", "formationTotal0", "soldierStrengthTicks", "storages",
  "tradeLimits", "tradeAmounts", "soldiersAvailable", "nextBuildingSerial", "unusedRouteCountFirst", "weightedRouteCount",
  "routeSearchCount", "unusedRouteCountSecond", "entryX", "entryY", "exitX", "exitY",
  "invasionSequence", "repairAttempts", "repairFailures", "mapName", "cityBookmarks", "sweepCountdown",
  "entryTile", "exitTile", "unusedSettings", "meadow", "events", "ferryQueues",
  "ferryPaths", "unusedNames", "history", "empireCitySlots", "empireObjects", "empireRoutes",
  "variation", "vegetationRates", "sphinxSpots", "floodplain", "serviceVisits", "sunTempleSpots",
  "architectNames", "constableNames", "taxCollectorNames", "magistrateNames", "ferryBoatNames", "towerSentryNames",
  "enemyType7Names", "enemyType6Names", "enemyType5Names", "enemyType4Names", "enemyType0Names", "enemyType2Names",
  "enemyType1Names", "enemyType3Names", "enemyShipNames", "bedouinNames", "tutorialFlags", "menuFlags",
  "buildingTypes", "gameIsReplay", "fertility", "smallObeliskSpots", "largeObeliskSpots", "mummyLimit",
  "difficulty", "missionRecords", "librarySpots", "caesareumSpots", "lighthouseSpots", "abuSimbelSpots",
  "royalTombSpots",
]);


/**
 * Chunk layout of a .map file: header words (magic, version, chunk count), then the record table.
 * Only the first chunks are fixed; the rest are described by the stored records.
 */
const MAP_LAYOUT = Object.freeze({
  format: "map",
  prefix: [
    { codec: ChunkCodec.Plain, elementSize: 4, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 4, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 4, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: RECORD_SIZE, elementCount: SCHEMA_RECORD_LIMIT },
  ],
  countIndex: 2,
  schemaIndex: 3,
  names: [
    "magic", "version", "chunkCount", "schema",
    ...Array.from({ length: 10 }, (_, i) => `section${String(i + 4).padStart(2, "0")}`),
    "scenario", "section15", "events", "empireCitySlots", "section18", "section19", "section20",
    "floodplain", "enemyTable", "grassGrowth",
  ],
});

/**
 * Chunk layout of a saved game (.sav): the first chunks are the one-byte saved-game ids,
 * then the file version, the chunk count and the record table.
 */
const SAVE_LAYOUT = Object.freeze({
  format: "save",
  prefix: [
    { codec: ChunkCodec.Plain, elementSize: 1, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 1, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 1, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 1, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 4, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: 4, elementCount: 1 },
    { codec: ChunkCodec.Plain, elementSize: RECORD_SIZE, elementCount: SCHEMA_RECORD_LIMIT },
  ],
  countIndex: 5,
  schemaIndex: 6,
  names: SAVED_CHUNK_NAMES,
});

/** Reads a little-endian u32 at the start of a section's data. */
function firstU32(data) {
  return new DataView(data.buffer, data.byteOffset, data.byteLength).getUint32(0, true);
}

/** Parses one stored record of the schema table from the schema chunk data. */
function parseRecord(data, offset) {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  return {
    codec: view.getUint32(offset, true),
    elementSize: view.getInt32(offset + 8, true),
    elementCount: view.getInt32(offset + 12, true),
  };
}

/** Reads the chunks of one file in order, following the layout's header and record table. */
function readChunkStream(buffer, layout) {
  const reader = new BinaryReader(buffer);
  const sections = [];
  let schemaRecords = [];
  let chunkCount = Infinity;

  /** Reads one chunk according to its record and returns its section. */
  const readSection = (record, index) => {
    const byteCount = record.elementSize * record.elementCount;
    const name = layout.names[index] ?? `section${String(index).padStart(2, "0")}`;
    const base = { name, index, codec: record.codec, elementSize: record.elementSize, elementCount: record.elementCount };
    if (record.codec === ChunkCodec.Plain) {
      const data = reader.bytesView(byteCount);
      return { ...base, prefix: null, compressed: false, stored: data, data };
    }
    const prefix = reader.u32();
    if (prefix === UNCOMPRESSED_PREFIX) {
      const data = reader.bytesView(byteCount);
      return { ...base, prefix, compressed: false, stored: data, data };
    }
    if (prefix === ZERO_PREFIX) {
      return { ...base, prefix, compressed: false, stored: new Uint8Array(0), data: new Uint8Array(byteCount) };
    }
    const stored = reader.bytesView(prefix);
    const data = explode(stored, byteCount);
    if (data.length !== byteCount) {
      throw new RangeError(`chunk ${name} decompressed to ${data.length} of ${byteCount} bytes`);
    }
    return { ...base, prefix, compressed: true, stored, data };
  };

  for (let index = 0; index < chunkCount; index += 1) {
    const record = index < layout.prefix.length ? layout.prefix[index] : schemaRecords[index];
    if (!record) throw new RangeError(`chunk ${index} has no record in the schema`);
    const section = readSection(record, index);
    sections.push(section);
    if (index === layout.countIndex) chunkCount = firstU32(section.data);
    if (index === layout.schemaIndex) {
      const count = Math.min(SCHEMA_RECORD_LIMIT, Math.floor(section.data.length / RECORD_SIZE));
      schemaRecords = Array.from({ length: count }, (_, i) => parseRecord(section.data, i * RECORD_SIZE));
    }
  }
  return { sections, chunkCount, schemaRecords, consumedBytes: reader.pos, trailingBytes: reader.remaining };
}

/** Stored sizes of the two chunks whose old records do not simply grow (native messageMigrations and eventMigrations). */
const OLD_MESSAGE = Object.freeze({ size: 44, newSize: 48 });
const OLD_EVENTS = Object.freeze({ size: 15628, newSize: 18628, count: 150, countBytes: 4, record: 104, newRecord: 124, listState: 10 });

/**
 * Moves the message records of a file before version 136 to the current record (native CityMessageUpgradeRecord): the
 * second parameter grows from a word to a double word and moves before the year.
 * @param {Uint8Array} data stored records
 * @param {number} count current record count; records past the stored ones are zero
 * @returns {Uint8Array} the current records
 */
function upgradeMessageRecords(data, count) {
  const upgraded = new Uint8Array(OLD_MESSAGE.newSize * count);
  const records = Math.min(count, Math.floor(data.length / OLD_MESSAGE.size));
  for (let record = 0; record < records; record += 1) {
    const old = data.subarray(record * OLD_MESSAGE.size, (record + 1) * OLD_MESSAGE.size);
    const at = record * OLD_MESSAGE.newSize;
    upgraded.set(old.subarray(0, 4), at);
    upgraded.set(old.subarray(6, 8), at + 4);
    upgraded.set(old.subarray(4, 6), at + 8);
    upgraded.set(old.subarray(8), at + 10);
  }
  return upgraded;
}

/**
 * Moves the event table of a file before version 130 to the current one (native EventManagerUpgradeRecord): each of the 150
 * events keeps its bytes in a longer record whose new fields are zero, and the list state follows the longer table.
 * @param {Uint8Array} data stored event table
 * @returns {Uint8Array} the current event table
 */
function upgradeEventTable(data) {
  const { count, countBytes, record, newRecord, listState } = OLD_EVENTS;
  const upgraded = new Uint8Array(OLD_EVENTS.newSize);
  upgraded.set(data.subarray(0, countBytes));
  for (let event = 0; event < count; event += 1) {
    const from = countBytes + event * record;
    upgraded.set(data.subarray(from, from + record), countBytes + event * newRecord);
  }
  const from = countBytes + count * record;
  upgraded.set(data.subarray(from, from + listState), countBytes + count * newRecord);
  return upgraded;
}

/**
 * Widens a chunk stored with an older record size to the current record size, as ChunkReadMigrate does when the stored
 * descriptor differs from the current one: every record keeps its stored bytes and gets zeros after them, missing records are
 * zero; the messages and events of old files are rebuilt instead. The stored section stays in `original` so a writer that wants the file's own bytes can still reach them.
 * @param {Object} section section read from the stream
 * @param {readonly [string, number, number, number, number]|undefined} row current chunk table row of the section
 * @returns {Object} the widened section, or the same section when its shape is current or is not widened by the native loader
 */
export function widenSection(section, row) {
  if (!row || (section.elementSize === row[2] && section.elementCount === row[3])) return section;
  if (section.codec !== row[1] || section.elementSize > row[2]) return section;
  const resized = (data) => ({ ...section, original: section, data, elementSize: row[2], elementCount: row[3] });
  if (row[0] === "messages" && section.elementSize === OLD_MESSAGE.size) return resized(upgradeMessageRecords(section.data, row[3]));
  if (row[0] === "events" && section.elementSize === OLD_EVENTS.size) return resized(upgradeEventTable(section.data));
  const widened = new Uint8Array(row[2] * row[3]);
  const records = Math.min(row[3], section.elementCount);
  for (let record = 0; record < records; record += 1) {
    widened.set(section.data.subarray(record * section.elementSize, (record + 1) * section.elementSize), record * row[2]);
  }
  return resized(widened);
}

/** Builds the named section map and header fields from a chunk stream. */
function toScenario(stream, layout) {
  if (layout.format === "save") {
    stream.sections = stream.sections.map((section) => widenSection(section, SAVED_CHUNK_TABLE[section.index]));
  }
  const byName = {};
  for (const section of stream.sections) byName[section.name] = section;
  return {
    format: layout.format,
    chunkCount: stream.chunkCount,
    schema: stream.schemaRecords,
    sections: byName,
    sectionList: stream.sections,
    consumedBytes: stream.consumedBytes,
    trailingBytes: stream.trailingBytes,
  };
}

/**
 * Parses a .map scenario file into named sections, each with decompressed data and its stored form.
 * Header fields: magic, version (in `version`), chunkCount and the record `schema`.
 */
export function parseScenarioFile(arrayBuffer) {
  const magic = new TextDecoder("latin1").decode(new Uint8Array(arrayBuffer, 0, 4));
  if (magic !== MAP_MAGIC) throw new RangeError(`not a map file (magic ${JSON.stringify(magic)})`);
  const scenario = toScenario(readChunkStream(arrayBuffer, MAP_LAYOUT), MAP_LAYOUT);
  return {
    ...scenario,
    magic,
    version: firstU32(scenario.sections.version.data),
    gridSide: GRID_SIDE,
  };
}

/**
 * Parses a saved game (.sav) into named sections, each with decompressed data and its stored form.
 * Header fields: version, chunkCount, the record `schema` and `mapName` when the save stores one.
 */
export function parseSaveGame(arrayBuffer) {
  const scenario = toScenario(readChunkStream(arrayBuffer, SAVE_LAYOUT), SAVE_LAYOUT);
  const fileVersion = scenario.sections.fileVersion;
  return {
    ...scenario,
    version: fileVersion ? firstU32(fileVersion.data) : null,
    mapName: scenario.sections.mapName ? decodeCString(scenario.sections.mapName.data) : null,
    gridSide: GRID_SIDE,
  };
}

/** First file version that stores the monument era; older files get the first era (native ScenarioStateRead and SavedGameStateRead upgrade). */
const FIRST_ERA_VERSION = 157;
const OLD_FILE_ERA = 1;

/** Byte offsets of scenario metadata fields (the C ScenarioMetadata struct; checked against its static asserts). */
export const META = Object.freeze({
  startYear: 0,
  empireSlot: 4,
  godStatus: 10,
  initialFunds: 32,
  mapWidth: 44,
  mapHeight: 48,
  mapGridStart: 52,
  mapGridBorder: 56,
  title: 60,
  titleBytes: 64,
  description: 124,
  descriptionBytes: 512,
  briefImage: 646,
  kingdomFixed: 648,
  kingdomSuppliesGrain: 740,
  /* Signed 16-bit fishing points of the fishing boats (the native fishingPointX/fishingPointY arrays, 8 slots). */
  fishingPointX: 668,
  fishingPointY: 684,
  fishingSlots: 8,
  invasionX: 744,
  invasionY: 776,
  /* Signed 16-bit point slots: land 0..7, sea 8..15 (the native InvasionLaunchContext pointX/pointY arrays). */
  invasionSlots: 16,
  /* Earthquake point of the scenario (ScenarioMetadata earthquakeX and earthquakeY, signed 16-bit). */
  earthquakeX: 904,
  earthquakeY: 906,
  riverEntryX: 948,
  riverEntryY: 950,
  riverExitX: 952,
  riverExitY: 954,
  shortEntryX: 652,
  shortEntryY: 660,
  wideEntryX: 1000,
  wideEntryY: 1016,
  ratingGoals: 844,
  houseGoal: 860,
  houseLevel: 864,
  ratingGoalEnabled: 868,
  survivalMode: 880,
  survivalYears: 884,
  deadlineMode: 888,
  deadlineYears: 892,
  populationGoalEnabled: 896,
  populationGoal: 900,
  /* Money the kingdom pays once to a city in debt (ScenarioMetadata bailoutAmount). */
  bailoutAmount: 956,
  ratingMilestoneYears: 960,
  milestoneSlots: 3,
  /* Image ids of the painted native huts, meeting place and crops (ScenarioMetadata hutImage, meetingImage, cropsImage). */
  nativeHutImage: 972,
  nativeMeetingImage: 976,
  nativeCropsImage: 980,
  climate: 984,
  monumentEra: 996,
  /* Byte that turns on the boats of the river (native ScenarioMetadata scenarioFlag). */
  riverTraffic: 985,
  openPlay: 997,
  allowedBuildings: 1032,
  allowedBuildingSlots: 100,
  templeComplexes: 1240,
  goalDefinitionIds: 1288,
  currentPharaoh: 1584,
  playerTitle: 1588,
  requirementSlots: 3,
});

/** Rating goal slots in stored order (the C MapSelection names). */
const GOAL = Object.freeze({ culture: 0, prosperity: 1, monument: 2, kingdom: 3 });
/** Number of rating goals stored in the scenario metadata. */
const RATING_GOAL_COUNT = 4;

/** Byte size and field offsets of one ScenarioEvent record in the events section. */
const EVENT_SIZE = 124;
const EVENT = Object.freeze({
  id: 0, type: 2, onCompleted: 36, onRefusal: 38, flags: 40, onTooLate: 82, onDefeat: 84, subtype: 96, chainMarked: 110,
});
/** Event count field at the start of the events section, then the records. */
export const EVENT_COUNT_BYTES = 4;
/** Maximum events in a scenario. */
export const EVENT_CAPACITY = 150;
/** Event types and flags used by the invasion and rating rules. */
const EVENT_TYPE = Object.freeze({ request: 1, invasion: 2, giftFromPharaoh: 23 });
const EVENT_FLAG = Object.freeze({ chainOnly: 1, byFavour: 16 });
/** Chain depth limit of the linked-event walk. */
const CHAIN_DEPTH_LIMIT = 7;
/** Maximum subtype that a request event may have to continue a defeat chain. */
const MAX_REQUEST_SUBTYPE = 2;

/** Decodes the event records (up to the stored count) from the events section. */
function decodeEvents(section) {
  const { data } = section;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const count = Math.max(0, Math.min(EVENT_CAPACITY, view.getInt32(0, true)));
  return Array.from({ length: count }, (_, index) => {
    const base = EVENT_COUNT_BYTES + index * EVENT_SIZE;
    return {
      id: view.getInt16(base + EVENT.id, true),
      type: view.getUint8(base + EVENT.type),
      onCompleted: view.getInt16(base + EVENT.onCompleted, true),
      onRefusal: view.getInt16(base + EVENT.onRefusal, true),
      onTooLate: view.getInt16(base + EVENT.onTooLate, true),
      onDefeat: view.getInt16(base + EVENT.onDefeat, true),
      flags: view.getUint32(base + EVENT.flags, true),
      subtype: view.getUint8(base + EVENT.subtype),
      chainMarked: 0,
    };
  });
}

/** Returns the event a link points to when that event is a chain-only event, or null (C LinkedEvent). */
function linkedEvent(events, source, linkedId) {
  if (linkedId < 0 || linkedId >= events.length || linkedId >= EVENT_CAPACITY) return null;
  const target = events[linkedId];
  if ((target.flags & EVENT_FLAG.chainOnly) === 0 || target.id === source.id) return null;
  return target;
}

/** Marks every chain-only event reachable from an event (C MapSelectionMarkLinkedEvents). */
function markLinkedEvents(events, start, startDepth) {
  if (!start || startDepth >= CHAIN_DEPTH_LIMIT) return;
  let event = start;
  let depth = startDepth + 1;
  do {
    event.chainMarked = 1;
    let target = linkedEvent(events, event, event.onCompleted);
    if (target) markLinkedEvents(events, target, depth);
    const { type } = event;
    if (type === EVENT_TYPE.request || type === EVENT_TYPE.giftFromPharaoh) {
      target = linkedEvent(events, event, event.onRefusal);
      if (target) markLinkedEvents(events, target, depth);
      target = linkedEvent(events, event, event.onTooLate);
      if (target) markLinkedEvents(events, target, depth);
    }
    if (type !== EVENT_TYPE.request || event.subtype === 0 || event.subtype > MAX_REQUEST_SUBTYPE) return;
    target = linkedEvent(events, event, event.onDefeat);
    if (!target) return;
    event = target;
    depth += 1;
  } while (depth < CHAIN_DEPTH_LIMIT + 1);
}

/** Counts invasion events that no favour chain reaches (C MapSelectionCountInvasions). */
function countInvasionEvents(events) {
  for (const event of events) event.chainMarked = 0;
  events.forEach((event) => {
    if ((event.flags & EVENT_FLAG.byFavour) !== 0) markLinkedEvents(events, event, 1);
  });
  return events.filter((event) => event.type === EVENT_TYPE.invasion && event.chainMarked === 0).length;
}

/** Counts request events 1..count-1 (the C rating scan skips record 0). */
function countRequestEvents(events) {
  let count = 0;
  for (let index = 1; index < events.length; index += 1) {
    if (events[index].type === EVENT_TYPE.request) count += 1;
  }
  return count;
}

/** Named field layout of one full ScenarioEvent record (C ScenarioEvent; 124 bytes). */
export const EVENT_RECORD = Object.freeze({
  id: { offset: 0, type: "i16" },
  type: { offset: 2, type: "u8" },
  month: { offset: 3, type: "u8" },
  itemRuntimeValue: { offset: 4, type: "i16" },
  itemValue: { offset: 6, type: "i16" },
  itemMin: { offset: 8, type: "i16" },
  itemMax: { offset: 10, type: "i16" },
  amountRuntimeValue: { offset: 12, type: "i16" },
  amountValue: { offset: 14, type: "i16" },
  amountMin: { offset: 16, type: "i16" },
  amountMax: { offset: 18, type: "i16" },
  yearRuntimeValue: { offset: 20, type: "i16" },
  yearValue: { offset: 22, type: "i16" },
  yearMin: { offset: 24, type: "i16" },
  yearMax: { offset: 26, type: "i16" },
  routeRuntimeValue: { offset: 28, type: "i16" },
  routeValue: { offset: 30, type: "i16" },
  routeMin: { offset: 32, type: "i16" },
  routeMax: { offset: 34, type: "i16" },
  onCompleted: { offset: 36, type: "i16" },
  onRefusal: { offset: 38, type: "i16" },
  flags: { offset: 40, type: "u32" },
  monthsInitial: { offset: 44, type: "i16" },
  monthsLeft: { offset: 46, type: "i16" },
  state: { offset: 48, type: "i16" },
  isActive: { offset: 50, type: "u8" },
  canComplyShown: { offset: 51, type: "u8" },
  parentId: { offset: 52, type: "i16" },
  phraseVariant: { offset: 54, type: "u8" },
  invasionShipCount: { offset: 54, type: "u8" },
  parentPhraseVariant: { offset: 55, type: "u8" },
  attackTarget: { offset: 56, type: "i16" },
  earthquakeDuration: { offset: 58, type: "i16" },
  earthquakeDelay: { offset: 60, type: "i16" },
  earthquakeTicks: { offset: 62, type: "i16" },
  earthquakeLocations: { offset: 64, type: "i16", count: 8 },
  /* ScenarioInvasionData, the army record of an invasion event; it shares its bytes with the earthquake data. */
  invasionFirstFormationId: { offset: 58, type: "i16" },
  invasionHomeX: { offset: 60, type: "i16" },
  invasionHomeY: { offset: 62, type: "i16" },
  invasionLayout: { offset: 64, type: "i16" },
  invasionDestinationX: { offset: 66, type: "i16" },
  invasionDestinationY: { offset: 68, type: "i16" },
  invasionDestinationBuildingId: { offset: 70, type: "i16" },
  invasionFormationCount: { offset: 72, type: "i16" },
  invasionIgnoreSoldiers: { offset: 74, type: "i16" },
  earthquakeStep: { offset: 80, type: "i16" },
  onTooLate: { offset: 82, type: "i16" },
  onDefeat: { offset: 84, type: "i16" },
  senderFaction: { offset: 86, type: "u8" },
  invasionWarningsShown: { offset: 87, type: "u8" },
  invasionValue: { offset: 88, type: "i16" },
  invasionFixed: { offset: 90, type: "i16" },
  invasionMin: { offset: 92, type: "i16" },
  invasionMax: { offset: 94, type: "i16" },
  subtype: { offset: 96, type: "u8" },
  monthsMargin: { offset: 97, type: "u8" },
  coin: { offset: 98, type: "u8" },
  parentCity: { offset: 99, type: "u8" },
  parentPhrase: { offset: 100, type: "i16" },
  parentItem: { offset: 102, type: "i16" },
  parentAmount: { offset: 104, type: "i16" },
  reason: { offset: 106, type: "u8", count: 4 },
  chainMarked: { offset: 110, type: "u8" },
  /* The rest of the record (C reserved): bytes the game does not read on their own. A follow-up copies its whole template
     (the native memcpy of EventScheduleFollowup), so they travel with the record. */
  reserved: { offset: 111, type: "u8", count: 13 },
});
/** Byte size of one ScenarioEvent record. */
export const EVENT_RECORD_SIZE = 124;

/**
 * Decodes one named field of a ScenarioEvent record.
 * @param {DataView} view view over the events section
 * @param {number} base byte offset of the record
 * @param {{offset: number, type: string, count?: number}} field layout entry
 * @returns {number|number[]} the value, or an array for a count field
 */
function readEventField(view, base, field) {
  const read = (at) => {
    if (field.type === "u8") return view.getUint8(at);
    if (field.type === "u32") return view.getUint32(at, true);
    return view.getInt16(at, true);
  };
  if (!field.count) return read(base + field.offset);
  const step = field.type === "u8" ? 1 : 2;
  return Array.from({ length: field.count }, (_, i) => read(base + field.offset + i * step));
}

/**
 * Decodes every ScenarioEvent record (all named fields) from the events section of a parsed .map or .sav.
 * The event table count is read from the section head; records are capped at the scenario capacity.
 * @param {{data: Uint8Array}} section events section
 * @returns {Object[]} records keyed by the EVENT_RECORD field names (index = event id slot)
 */
export function decodeScenarioEvents(section) {
  const { data } = section;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const count = Math.max(0, Math.min(EVENT_CAPACITY, view.getInt32(0, true)));
  return Array.from({ length: count }, (_, index) => {
    const base = EVENT_COUNT_BYTES + index * EVENT_RECORD_SIZE;
    const record = {};
    for (const [name, field] of Object.entries(EVENT_RECORD)) record[name] = readEventField(view, base, field);
    return record;
  });
}

/** Returns the scenario invasion count from the events section of a parsed .map or .sav. */
export function scenarioInvasionCount(parsed) {
  const section = parsed.sections.events;
  if (!section) return 0;
  return countInvasionEvents(decodeEvents(section));
}

/**
 * Decodes the scenario fields of the map-selection screen from a parsed .map or .sav (or a pak mission).
 * Goals are { enabled, value }; ratingGoals keep the stored order (see GOAL).
 */
export function scenarioInfo(parsed) {
  const section = parsed.sections.scenario;
  if (!section) throw new RangeError("scenario metadata section is missing");
  const { data } = section;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const i32 = (offset) => view.getInt32(offset, true);
  const i16 = (offset) => view.getInt16(offset, true);
  const u8 = (offset) => view.getUint8(offset);
  const u16 = (offset) => view.getUint16(offset, true);
  const goal = (slot) => ({
    enabled: u8(META.ratingGoalEnabled + slot) !== 0,
    value: i32(META.ratingGoals + slot * 4),
  });
  /* All eight fishing slots, raw: a slot with x <= 0 is unused (WaterFindNearestWaypoint). */
  const fishingPoints = [];
  for (let i = 0; i < META.fishingSlots; i += 1) {
    fishingPoints.push({ x: i16(META.fishingPointX + i * 2), y: i16(META.fishingPointY + i * 2) });
  }
  const invasionPoints = [];
  for (let i = 0; i < META.invasionSlots; i += 1) {
    const x = i16(META.invasionX + i * 2);
    const y = i16(META.invasionY + i * 2);
    if (x >= 0 && y >= 0) invasionPoints.push({ x, y });
  }
  // Every permission slot (indexed like the build menu's allowed-building slots), and the granted ones.
  const allowedBuildingSlots = Array.from({ length: META.allowedBuildingSlots }, (_, i) => u16(META.allowedBuildings + i * 2));
  const allowedBuildings = allowedBuildingSlots.filter((id) => id !== 0);
  const events = parsed.sections.events ? decodeEvents(parsed.sections.events) : [];
  const invasionCount = countInvasionEvents(events);
  const ratingGoals = Array.from({ length: RATING_GOAL_COUNT }, (_, i) => i32(META.ratingGoals + i * 4));
  const godStatus = Array.from({ length: 5 }, (_, i) => i16(META.godStatus + i * 2));
  const population = { enabled: i32(META.populationGoalEnabled) !== 0, value: i32(META.populationGoal) };
  return {
    startYear: i16(META.startYear),
    empireSlot: i16(META.empireSlot),
    climate: u8(META.climate),
    // 1 marks an open-play map; maps from the editor store 255 when it is off (ScenarioSettingsWindow).
    openPlay: u8(META.openPlay) === 1,
    // The raw byte, which the soldier image passes test for nonzero (native alternateImages and openPlay cells).
    openPlayByte: u8(META.openPlay),
    mapWidth: i32(META.mapWidth),
    mapHeight: i32(META.mapHeight),
    // Grid offset of the map's first tile; map coordinates are relative to it.
    gridStart: i32(META.mapGridStart),
    // Tiles between the end of a map row and the next row in the grid scans (ScenarioMetadata mapGridBorder).
    gridBorder: i32(META.mapGridBorder),
    // River entry and exit tiles of the ships (signed WORD pairs; -1 means none).
    // The river of the map carries boats and flotsam (native scenarioFlag, read by FloodSpawnEffectsLive).
    riverTraffic: u8(META.riverTraffic) !== 0,
    riverEntry: { x: i16(META.riverEntryX), y: i16(META.riverEntryY) },
    // Earthquake point the recurring earthquake events start from (ScenarioMetadata earthquakeX and earthquakeY).
    earthquakeEntry: { x: i16(META.earthquakeX), y: i16(META.earthquakeY) },
    riverExit: { x: i16(META.riverExitX), y: i16(META.riverExitY) },
    /** Image ids the map saved for its painted native settlements (nativeSettlements.js). */
    nativeImages: { hut: i32(META.nativeHutImage), meeting: i32(META.nativeMeetingImage), crops: i32(META.nativeCropsImage) },
    // Scenario entry points of the construction checks: four short (int16) and four wide (int32) pairs.
    scenarioEntries: {
      primaryX: [0, 1, 2, 3].map((i) => i16(META.shortEntryX + i * 2)),
      primaryY: [0, 1, 2, 3].map((i) => i16(META.shortEntryY + i * 2)),
      secondaryX: [0, 1, 2, 3].map((i) => i32(META.wideEntryX + i * 4)),
      secondaryY: [0, 1, 2, 3].map((i) => i32(META.wideEntryY + i * 4)),
    },
    initialFunds: i32(META.initialFunds),
    scenarioImageId: i16(META.briefImage),
    title: decodeCString(data.subarray(META.title, META.title + META.titleBytes)),
    briefDescription: decodeCString(data.subarray(META.description, META.description + META.descriptionBytes)),
    goals: {
      culture: goal(GOAL.culture),
      prosperity: goal(GOAL.prosperity),
      monument: goal(GOAL.monument),
      kingdom: goal(GOAL.kingdom),
    },
    population,
    houses: { count: i32(META.houseGoal), level: i32(META.houseLevel) },
    kingdomFixed: i16(META.kingdomFixed),
    kingdomSuppliesGrain: i32(META.kingdomSuppliesGrain),
    milestoneYears: Array.from({ length: META.milestoneSlots }, (_, i) => i32(META.ratingMilestoneYears + i * 4)),
    deadline: { enabled: i32(META.deadlineMode) !== 0, years: i32(META.deadlineYears) },
    survival: { enabled: i32(META.survivalMode) !== 0, years: i32(META.survivalYears) },
    requirements: Array.from({ length: META.requirementSlots }, (_, i) => i16(META.goalDefinitionIds + i * 2)),
    /* Monument era byte (native monumentEra, the animation set): selects the monument sprite libraries of the scene. */
    monumentEra: parsed.version !== null && parsed.version !== undefined && parsed.version < FIRST_ERA_VERSION ? OLD_FILE_ERA : u8(META.monumentEra),
    winCriteria: {
      ratingGoals,
      population,
      survival: { mode: i32(META.survivalMode), years: i32(META.survivalYears) },
      deadline: { mode: i32(META.deadlineMode), years: i32(META.deadlineYears) },
    },
    godStatus,
    /* Temple complex flag per god (ScenarioMetadata templeComplexes). */
    complexesAllowed: Array.from({ length: 5 }, (_, i) => i16(META.templeComplexes + i * 2)),
    /* Title of the player after the family name (ScenarioMetadata playerTitle, 0 for none). */
    playerTitle: i32(META.playerTitle),
    /* Entry of the reigning Pharaoh in the text group of the Pharaoh names (ScenarioMetadata currentPharaoh). */
    currentPharaoh: i32(META.currentPharaoh),
    requestEventCount: countRequestEvents(events),
    allowedBuildings,
    allowedBuildingSlots,
    invasionPoints,
    invasionCount,
    fishingPoints,
  };
}

/** Rating thresholds of the map-selection rating score (C MapSelectionRating). */
const RATING = Object.freeze({
  populationTiers: [500, 2001, 4001, 8001],
  populationBonus: [20, 50, 80, 100],
  invasionTiers: [0, 3, 5, 11],
  invasionBonus: [40, 60, 80, 100],
  eventTiers: [5, 11, 21, 31],
  eventBonus: [40, 60, 80, 100],
  quietEventBonus: 20,
  godTiers: [0, 3, 6, 9],
  godBonus: [20, 50, 80, 100],
});

/** Returns the bonus of the first tier that a value stays under, or the top bonus (ported threshold ladder). */
function tierBonus(value, bounds, bonuses) {
  for (let i = 0; i < bounds.length; i += 1) {
    if (value < bounds[i]) return bonuses[i];
  }
  return bonuses[bonuses.length - 1];
}

/**
 * Computes the map-selection rating from scenarioInfo output (C MapSelectionRating).
 * The result feeds the rating level shown on the selection screen.
 */
export function scenarioRating(info) {
  const [culture, prosperity, monument, kingdom] = info.winCriteria.ratingGoals;
  let rating = (kingdom + (prosperity + monument * 10 + culture) * 2) | 0;
  if (info.population.enabled && info.population.value > RATING.populationTiers[0]) {
    rating = (rating + tierBonus(info.population.value, RATING.populationTiers.slice(1), RATING.populationBonus)) | 0;
  }
  if (info.invasionCount > 0) {
    rating = (rating + tierBonus(info.invasionCount, RATING.invasionTiers.slice(1), RATING.invasionBonus)) | 0;
  }
  if (info.requestEventCount > RATING.eventTiers[0]) {
    rating = (rating + tierBonus(info.requestEventCount, RATING.eventTiers.slice(1), RATING.eventBonus)) | 0;
  } else {
    rating = (rating + RATING.quietEventBonus) | 0;
  }
  let godWeight = 0;
  for (const status of info.godStatus) {
    if (status === 1) godWeight += 1;
    else if (status === 2) godWeight += 2;
  }
  if (godWeight > 0) {
    if (godWeight < RATING.godTiers[1]) return (rating + RATING.godBonus[0]) | 0;
    if (godWeight < RATING.godTiers[2]) return (rating + RATING.godBonus[1]) | 0;
    if (godWeight < RATING.godTiers[3]) return (rating + RATING.godBonus[2]) | 0;
    rating = (rating + RATING.godBonus[3]) | 0;
  }
  return rating;
}

/** Encodes a u32 as four little-endian bytes. */
function u32Bytes(value) {
  const out = new Uint8Array(4);
  new DataView(out.buffer).setUint32(0, value >>> 0, true);
  return out;
}

/** Concatenates byte arrays. */
function concatBytes(parts) {
  const total = parts.reduce((sum, part) => sum + part.length, 0);
  const out = new Uint8Array(total);
  let offset = 0;
  for (const part of parts) {
    out.set(part, offset);
    offset += part.length;
  }
  return out;
}

/** Returns the stored form of one section: raw bytes, a zero prefix, or a prefix and recompressed payload. */
function serializeSection(parsedSection) {
  const section = parsedSection.original ?? parsedSection;
  if (section.codec === ChunkCodec.Plain) return section.data;
  if (section.prefix === ZERO_PREFIX) return u32Bytes(ZERO_PREFIX);
  if (section.prefix === UNCOMPRESSED_PREFIX) return concatBytes([u32Bytes(UNCOMPRESSED_PREFIX), section.data]);
  const payload = implode(section.data);
  return concatBytes([u32Bytes(payload.length), payload]);
}

/**
 * Rebuilds a saved game (.sav) from the sections of a parsed save, unchanged (the live game is not read). Parsing the
 * result gives the same decoded sections; compressed payloads may differ from the original bytes. The game itself saves
 * through serializeLiveSaveGame (sim/saveGameWriter.js).
 */
export function serializeSaveGame(parsed) {
  return concatBytes(parsed.sectionList.map(serializeSection)).buffer;
}

/**
 * First little-endian dword of a parsed save section (the entry and exit flag tiles).
 * @param {{sections?: object}|null|undefined} parsed parsed save
 * @param {string} name section name
 * @returns {number|undefined} the dword, or undefined when the section is missing
 */
export function sectionDword(parsed, name) {
  const bytes = parsed?.sections?.[name]?.data;
  return bytes && bytes.byteLength >= 4 ? new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).getUint32(0, true) : undefined;
}
