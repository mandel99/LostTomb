/**
 * New game from a scenario map (.map): the saved game a custom mission starts with. The native start (ScenarioStartMission, custom
 * branch -> ScenarioNewGameSetup, game/scenario/ScenarioNewGameSetup.c; ScenarioPlayerCustomInit, ScenarioWalkerNameInit,
 * ScenarioRuntimeStateReset, ScenarioInitCustom, EmpireObjectsInitCities) clears every table, sets the player record, draws the walker
 * name counters, reads the map's chunks and derives the entry, funds, years and trade tables from the scenario data.
 *
 * The setup does not touch every cell: the monument spot tables, the repair queues of the shipyards, the vegetation rates and
 * the bytes behind the map name are what the program holds, from its start or from the game before. The mission cells of the
 * settings (mission, campaign and its links) are put back after the setup, so a custom game carries the ones of the last
 * campaign game.
 *
 * newGameFromMap builds the 181 chunks of that state as a parsed saved game, so the loaders of the city state read it like a save and
 * the writer (saveGameWriter.js) saves it as a loadable game.
 *
 * Not reproduced (host state or steps with no saved chunk in this port):
 *  - the empire scroll position and its clamp, the player name chunk copy, the city header record, the build menu and sidebar refresh;
 *  - the sound city records (host clock), the walkers of the start and the steps on the loaded map (mapStart.js, run once the
 *    map grids are loaded), the tutorial ready cells of ScenarioStartMission and MissionRecordsApply (the finished record lives
 *    outside the saved chunks);
 *  - the C runtime rand seed: the caller supplies it (options.crtRandom), as the native seeds it from the host.
 */
import { SAVED_CHUNK_TABLE } from "../assets/savedChunkTable.js";
import { loadedChunk, SAVE_FILE_VERSION, startSpotChunks, storePlayerName } from "./saveGameWriter.js";
import { CityField, CITY_RECORD_SIZE, VEGETATION_RATE_START, VegetationRateField, writeValue } from "./cityState.js";
import { createProgramShipQueues, encodeShipQueues } from "./dynamicQueue.js";
import { drawWalkerNames, WALKER_NAME_CHUNKS } from "./walkerNames.js";
import { createCrtRandom } from "./random.js";
import { upgradeMapChunks } from "./mapUpgrade.js";
import { MESSAGE_RECORD_SIZE, MESSAGE_PHRASES_AT, MESSAGE_CAPACITY, MessageRecordField } from "./cityMessages.js";
import { FLOOD_SETTINGS_FIELDS } from "./floodSettings.js";
import { EVENT_CAPACITY, EVENT_COUNT_BYTES, EVENT_RECORD, EVENT_RECORD_SIZE } from "../assets/saveFile.js";

/** The player record the new game uses (currentPlayer is 1; record 0 stays zero). */
const PLAYER_INDEX = 1;
/** Saved chunk word of each value type the setup writes. */
const WORD_BYTES = 4;
/** Percent of the funds by difficulty (native DifficultyPercentages). */
export const DIFFICULTY_PERCENTAGES = Object.freeze([200, 100, 100, 100, 75]);
/** Starting kingdom favor by difficulty. */
export const STARTING_FAVOR = Object.freeze([70, 60, 50, 50, 40]);
/** Salary by clamped rank. */
export const SALARY_BY_RANK = Object.freeze([0, 2, 5, 8, 12, 20, 30, 40, 60, 80, 100]);
/** Highest rank the salary table holds (ScenarioStartMission clamps the rank to it). */
export const MAX_RANK = 10;
/** Starting values of the player record (ScenarioPlayerCustomInit). */
const START_HEALTH = 50;
const START_HAPPINESS = 60;
const START_WAGE_RATE = 30;
const START_TAX_RATE = 9;
const START_FOOD_STATE = 3;
const START_GOD_MOOD = 50;
const GOD_COUNT = 5;
/** Resource id of grain (the starting caravan import). */
const RESOURCE_GRAIN = 1;
/** Start value of a countdown the setup sets to "none". */
const NONE = -1;
/** Map grid row stride (native 228 cells per row). */
const GRID_STRIDE = 228;
/** Marker of an unset map point in the scenario data. */
const UNSET_POINT = 65535;
/** Years added to the start year when the scenario has neither a survival nor a deadline goal. */
const OPEN_ENDED_YEARS = 1000000;
/** Trade amount codes of an empire city and the limit each stands for (EmpireObjectsInitCities). */
const TRADE_AMOUNT_LIMITS = Object.freeze({ 1: 15, 2: 25, 3: 40 });
/** Amounts at or above this code are not a trade amount (EmpireObjectTradeAmount). */
const TRADE_AMOUNT_CODE_END = 41;
/** Empire resources, objects, cities and routes (EmpireQueries.h). */
const EMPIRE_RESOURCES = 36;
const EMPIRE_OBJECTS = 200;
const EMPIRE_CITIES = 61;
const EMPIRE_ROUTE_LAST_ROW = 19;
/** Empire object kind of a city and city types that trade (EmpireCityType: ours 0, pharaoh trade 1, egyptian trade 3, foreign trade 5). */
const OBJECT_KIND_CITY = 1;
const CITY_TYPE_OURS = 0;
const TRADING_CITY_TYPES = Object.freeze([0, 1, 3, 5]);
/** Route kind of a sea route (EmpireRouteSea). */
const ROUTE_KIND_SEA = 2;
/** Sold and bought resource slots of an empire object. */
const SOLD_SLOTS = 14;
const BOUGHT_SLOTS = 8;
/** Initial values of an empire city record (EmpireObjectsInitCities). */
const CITY_UNREAD_DEFAULT = 10;
const CITY_TRADER_ENTRY_DELAY = 4;
/** Trade amount code a city without any amount takes for every resource (EditorCityNormalizePermissions). */
const UNSET_CITY_AMOUNT_CODE = 2;
/** The mark that starts the extension of a file name, and the extension the map loader puts back on the map name. */
const EXTENSION_MARK = ".".charCodeAt(0);
const MAP_EXTENSION = "map";
/** Mask of one stored byte. */
const BYTE = 255;
/** Chunks whose cells the setup leaves as the program holds them (the caller passes the ones of the game before). */
export const PROGRAM_CHUNKS = Object.freeze([
  "sphinxSpots", "smallObeliskSpots", "largeObeliskSpots", "sunTempleSpots", "librarySpots", "caesareumSpots", "lighthouseSpots",
  "abuSimbelSpots", "royalTombSpots", "vegetationRates", "mapName",
  "undoBuildingDamage", "graphMode", "selectedEmpireObject", "industryTotal", "industryActive", "messages", "walkerSequence",
  "highestBuilding", "burningList", "wellList", "tradeLimits", "weightedRouteCount", "routeSearchCount", "invasionSequence",
  "serviceVisits", "missionRunCount",
]);

/** Player record fields the setup writes that CityField does not name (scenario/PlayerRecord.h CityRecord). */
const PlayerStart = Object.freeze({
  unusedOwnerFlag: { offset: 3, type: "u8" },
  unusedFoodState: { offset: 32, type: "i32" },
  caravanImportResource: { offset: 17092, type: "i32" },
  caravanBackupImportResource: { offset: 17096, type: "i32" },
  raTradeBonusMonths: { offset: 18820, type: "i16" },
  raTradePenaltyMonths: { offset: 18822, type: "i16" },
  raTradeMinorPenaltyMonths: { offset: 18824, type: "i16" },
  raExportsBonusMonths: { offset: 17868, type: "i32" },
  raNoTradeMonths: { offset: 18356, type: "i32" },
  treasuryCopy: { offset: 11452, type: "i32" },
  entryX: { offset: 10104, type: "i16" },
  entryY: { offset: 10106, type: "i16" },
  entryGridOffset: { offset: 10108, type: "i32" },
  landExitX: { offset: 10112, type: "i16" },
  landExitY: { offset: 10114, type: "i16" },
  landExitGridOffset: { offset: 10116, type: "i32" },
  difficulty: { offset: 18344, type: "i32" },
  tutorialActiveA: { offset: 18208, type: "i32" },
  tutorialActiveB: { offset: 18212, type: "i32" },
});

/** Scenario data fields the setup reads or writes (ScenarioMetadata). */
export const ScenarioStart = Object.freeze({
  startYear: { offset: 0, type: "i16" },
  environment: { offset: 4, type: "i16" },
  initialFunds: { offset: 32, type: "i32" },
  mapWidth: { offset: 44, type: "i32" },
  mapHeight: { offset: 48, type: "i32" },
  mapGridStart: { offset: 52, type: "i32" },
  initialRank: { offset: 650, type: "i16" },
  landEntryX: { offset: 908, type: "u16" },
  landEntryY: { offset: 910, type: "u16" },
  landExitX: { offset: 912, type: "u16" },
  landExitY: { offset: 914, type: "u16" },
  survivalMode: { offset: 880, type: "i32" },
  survivalYears: { offset: 884, type: "i32" },
  deadlineMode: { offset: 888, type: "i32" },
  deadlineYears: { offset: 892, type: "i32" },
});

/** Empire object fields (EmpireObjectRecord). */
const EmpireObjectStart = Object.freeze({
  kind: { offset: 0, type: "u8" },
  inUse: { offset: 1, type: "u8" },
  cityType: { offset: 24, type: "u8" },
  nameId: { offset: 25, type: "u8" },
  routeId: { offset: 26, type: "u8" },
  isOpen: { offset: 27, type: "u8" },
  costToOpen: { offset: 28, type: "i16" },
  soldResources: { offset: 30, type: "u8" },
  boughtResources: { offset: 52, type: "u8" },
  tradeAmounts: { offset: 62, type: "u8" },
});
/** Empire city record fields (EmpireCityRecord). */
const EmpireCityStart = Object.freeze({
  inUse: { offset: 0, type: "u8" },
  kind: { offset: 2, type: "u8" },
  nameId: { offset: 3, type: "u8" },
  routeId: { offset: 4, type: "u8" },
  isOpen: { offset: 5, type: "u8" },
  buys: { offset: 6, type: "u8" },
  sells: { offset: 42, type: "u8" },
  costToOpen: { offset: 78, type: "i16" },
  unreadDefault: { offset: 80, type: "i16" },
  traderEntryDelay: { offset: 82, type: "i16" },
  mapObject: { offset: 86, type: "i16" },
  isSeaTrade: { offset: 88, type: "u8" },
});
/** Bytes of an empire slot of the empire slot chunk (its first two words are the scroll position). */
const SLOT_BYTES = 32;
/** Empire map content and insets (content width/height, horizontal, top and bottom inset). */
const EMPIRE_BOUNDS = Object.freeze({ width: 1200, height: 1600, horizontalInset: 16, topInset: 16, bottomInset: 130 });
/** Window size the scroll clamp uses when the caller gives none (the web screen). */
const DEFAULT_RENDER = Object.freeze({ width: 1024, height: 768 });
/** Header byte that flags an initialised name. */
const HEADER_NAME_FLAG = 1;
/** Bytes of the records of the empire chunks. */
const EMPIRE_OBJECT_BYTES = 98;
const EMPIRE_CITY_BYTES = 106;
const EMPIRE_ROUTE_BYTES = 324;
const EMPIRE_ROUTE_KIND_AT = 320;
const TRADE_ROW_BYTES = 144;
const EMPIRE_ROUTES = 50;

/**
 * Adjusts a value by a percentage (AdjustByPercentage): the 32-bit product, signed, divided by 100 toward zero.
 * @param {number} value value
 * @param {number} percentage percent
 * @returns {number} the adjusted value
 */
export function adjustByPercentage(value, percentage) {
  return Math.trunc(Math.imul(value, percentage) / 100) | 0;
}

/**
 * Clamps an empire scroll position to the map (EmpireCheckScrollBoundariesBorrowed).
 * @param {number} x scroll x
 * @param {number} y scroll y
 * @param {{renderWidth?: number, renderHeight?: number}} size window size
 * @returns {{x: number, y: number}} the clamped position
 */
function clampEmpireScroll(x, y, { renderWidth = DEFAULT_RENDER.width, renderHeight = DEFAULT_RENDER.height } = {}) {
  const b = EMPIRE_BOUNDS;
  let outX = Math.max(x, 0);
  const boundX = (b.width + b.horizontalInset * 2 - renderWidth) | 0;
  if (boundX <= outX) outX = boundX - 1;
  let outY = Math.max(y, 0);
  const boundY = (b.height + b.bottomInset - renderHeight + b.topInset) | 0;
  if (boundY <= outY) outY = boundY - 1;
  return { x: outX, y: outY };
}

/**
 * Reads a field of the player record.
 * @param {DataView} view cities chunk
 * @param {number} at record start
 * @param {{offset: number, type: string}} spec field layout
 * @returns {number} the value
 */
function readValue(view, at, spec) {
  const read = { i32: "getInt32", u32: "getUint32" }[spec.type] ?? "getInt32";
  return view[read](at + spec.offset, true);
}

/**
 * Creates a writer over the chunk bytes of the new game.
 * @param {Object<string, Uint8Array>} chunks chunk bytes by name
 * @param {string} name chunk name
 * @returns {{view: DataView, bytes: Uint8Array}} the bytes and a view of them
 */
function chunkView(chunks, name) {
  const bytes = chunks[name];
  return { bytes, view: new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength) };
}

/**
 * Sets the player record: ScenarioPlayerCustomInit (health, happiness, wages, tax rate, gods, trade months) on the cleared record.
 * @param {DataView} view cities chunk
 * @param {number} at record start
 * @returns {void}
 */
function initPlayer(view, at) {
  const set = (layout, name, value, index = 0) => {
    const spec = layout[name];
    writeValue(view, at + index * ({ i16: 2, u16: 2, i32: 4, u32: 4, u8: 1, i8: 1 }[spec.type]), spec, value);
  };
  set(PlayerStart, "unusedOwnerFlag", 1);
  set(CityField, "playerActive", 1);
  set(CityField, "targetHealth", START_HEALTH);
  set(CityField, "healthRating", START_HEALTH);
  set(CityField, "happiness", START_HAPPINESS);
  set(CityField, "wageRateKingdom", START_WAGE_RATE);
  set(CityField, "wageRate", START_WAGE_RATE);
  set(PlayerStart, "unusedFoodState", START_FOOD_STATE);
  set(CityField, "taxRate", START_TAX_RATE);
  set(PlayerStart, "caravanImportResource", RESOURCE_GRAIN);
  set(PlayerStart, "caravanBackupImportResource", RESOURCE_GRAIN);
  set(CityField, "monthsSinceFestival", 1);
  set(CityField, "festivalSizeChoice", 1);
  for (let god = 0; god < GOD_COUNT; god += 1) {
    set(CityField, "godMoods", START_GOD_MOOD, god);
    set(CityField, "godDisplayedMoods", START_GOD_MOOD, god);
  }
  for (const name of ["raTradeBonusMonths", "raTradePenaltyMonths", "raTradeMinorPenaltyMonths", "raExportsBonusMonths", "raNoTradeMonths"]) {
    set(PlayerStart, name, NONE);
  }
}

/**
 * Builds the empire city table from the empire objects (EmpireObjectsInitCities): the city records, the route's trade limit defaults and
 * the cleared traded amounts. An object's route id above the last route row is clamped to it.
 * @param {Object<string, Uint8Array>} chunks chunk bytes (empireObjects, empireRoutes, empireCities, tradeLimits, tradeAmounts)
 * @param {boolean} keepRouteIds the objects keep the route ids of the map; only the tables use the clamped ones
 * @returns {void}
 */
function initEmpireCities(chunks, keepRouteIds) {
  const objects = chunkView(chunks, "empireObjects");
  const routes = chunkView(chunks, "empireRoutes");
  const cities = chunkView(chunks, "empireCities");
  const limits = chunkView(chunks, "tradeLimits");
  const traded = chunkView(chunks, "tradeAmounts");
  cities.bytes.fill(0);
  let cityIndex = 1;
  for (let index = 0; index < EMPIRE_OBJECTS; index += 1) {
    const at = index * EMPIRE_OBJECT_BYTES;
    const read = (name, offset = 0) => (objects.view[{ u8: "getUint8", i16: "getInt16" }[EmpireObjectStart[name].type]])(at + EmpireObjectStart[name].offset + offset, ...(EmpireObjectStart[name].type === "i16" ? [true] : []));
    if (read("inUse") === 0 || read("kind") !== OBJECT_KIND_CITY) continue;
    if (cityIndex >= EMPIRE_CITIES) return;
    const cityAt = cityIndex * EMPIRE_CITY_BYTES;
    cityIndex += 1;
    const kind = read("cityType");
    let routeId = read("routeId");
    if (routeId > EMPIRE_ROUTE_LAST_ROW) {
      routeId = EMPIRE_ROUTE_LAST_ROW;
      if (!keepRouteIds) objects.view.setUint8(at + EmpireObjectStart.routeId.offset, routeId);
    }
    const put = (name, value, offset = 0) => writeValue(cities.view, cityAt + offset, EmpireCityStart[name], value);
    put("inUse", 1);
    put("kind", kind);
    put("nameId", read("nameId"));
    put("routeId", routeId);
    put("isOpen", read("isOpen"));
    put("costToOpen", read("costToOpen"));
    put("isSeaTrade", routeId >= 0 && routeId < EMPIRE_ROUTES && routes.view.getUint8(routeId * EMPIRE_ROUTE_BYTES + EMPIRE_ROUTE_KIND_AT) === ROUTE_KIND_SEA ? 1 : 0);
    for (let resource = RESOURCE_GRAIN; resource < EMPIRE_RESOURCES; resource += 1) {
      if (TRADING_CITY_TYPES.includes(kind)) {
        for (let slot = 0; slot < SOLD_SLOTS; slot += 1) {
          if (objects.bytes[at + EmpireObjectStart.soldResources.offset + slot] === resource) put("sells", 1, resource);
        }
        for (let slot = 0; slot < BOUGHT_SLOTS; slot += 1) {
          if (objects.bytes[at + EmpireObjectStart.boughtResources.offset + slot] === resource) put("buys", 1, resource);
        }
      }
      const code = objects.bytes[at + EmpireObjectStart.tradeAmounts.offset + resource];
      const amount = kind !== CITY_TYPE_OURS && code < TRADE_AMOUNT_CODE_END ? code : 0;
      const row = routeId;
      limits.view.setInt32(row * TRADE_ROW_BYTES + resource * WORD_BYTES, TRADE_AMOUNT_LIMITS[amount] ?? 0, true);
      traded.view.setInt32(row * TRADE_ROW_BYTES + resource * WORD_BYTES, 0, true);
    }
    put("unreadDefault", CITY_UNREAD_DEFAULT);
    put("traderEntryDelay", CITY_TRADER_ENTRY_DELAY);
    put("mapObject", index);
  }
}

/**
 * Applies the part of the map reset that changes the chunks of the map (MapLoadResetLive, a final step of the map loader;
 * mapStart.js runs the rest on the loaded city): the flood season starts from its initial values
 * (FloodplainSettingsInitialize), every event record gets its number, used or not, and no trade route of a city on the
 * map is open.
 * @param {Object<string, Uint8Array>} chunks chunk bytes (floodplain, events and empireObjects are changed in place)
 * @returns {void}
 */
function resetMapChunks(chunks) {
  const flood = chunkView(chunks, "floodplain").view;
  const at = (name) => FLOOD_SETTINGS_FIELDS.indexOf(name) * WORD_BYTES;
  const initialQuality = flood.getInt32(at("initialQuality"), true);
  flood.setInt32(at("season"), flood.getInt32(at("initialSeason"), true), true);
  flood.setInt32(at("duration"), flood.getInt32(at("initialDuration"), true), true);
  flood.setInt32(at("quality"), initialQuality, true);
  flood.setInt32(at("nextQuality"), initialQuality, true);
  flood.setInt32(at("reserved"), 0, true);
  const events = chunkView(chunks, "events").view;
  for (let index = 0; index < EVENT_CAPACITY; index += 1) {
    events.setInt16(EVENT_COUNT_BYTES + index * EVENT_RECORD_SIZE + EVENT_RECORD.id.offset, index, true);
  }
  const { bytes } = chunkView(chunks, "empireObjects");
  for (let index = 0; index < EMPIRE_OBJECTS; index += 1) {
    const object = index * EMPIRE_OBJECT_BYTES;
    if (bytes[object + EmpireObjectStart.inUse.offset] !== 0 && bytes[object + EmpireObjectStart.kind.offset] === OBJECT_KIND_CITY) {
      bytes[object + EmpireObjectStart.isOpen.offset] = 0;
    }
  }
}

/**
 * Normalizes the trade amounts of the map's cities once the map is read (EditorCityNormalizePermissions, the step of the map
 * loader after the file): a city without any amount takes the middle amount for every resource, and a resource the city
 * neither sells nor buys loses its amount. Only the cities of others hold amounts (EmpireObjectTradeAmount) and are written
 * (EditorPermissionSet).
 * @param {Object<string, Uint8Array>} chunks chunk bytes (empireObjects is changed in place)
 * @returns {void}
 */
function normalizeCityAmounts(chunks) {
  const { bytes } = chunkView(chunks, "empireObjects");
  for (let index = 0; index < EMPIRE_OBJECTS; index += 1) {
    const at = index * EMPIRE_OBJECT_BYTES;
    if (bytes[at + EmpireObjectStart.inUse.offset] === 0 || bytes[at + EmpireObjectStart.kind.offset] !== OBJECT_KIND_CITY) continue;
    const others = bytes[at + EmpireObjectStart.cityType.offset] !== CITY_TYPE_OURS;
    const amountsAt = at + EmpireObjectStart.tradeAmounts.offset;
    const listed = (name, slots, resource) => {
      for (let slot = 0; slot < slots; slot += 1) if (bytes[at + EmpireObjectStart[name].offset + slot] === resource) return true;
      return false;
    };
    let total = 0;
    for (let resource = RESOURCE_GRAIN; resource < EMPIRE_RESOURCES; resource += 1) {
      const code = bytes[amountsAt + resource];
      if (others && code < TRADE_AMOUNT_CODE_END) total += code;
    }
    for (let resource = RESOURCE_GRAIN; resource < EMPIRE_RESOURCES; resource += 1) {
      if (others && total === 0) bytes[amountsAt + resource] = UNSET_CITY_AMOUNT_CODE;
    }
    for (let resource = RESOURCE_GRAIN; resource < EMPIRE_RESOURCES; resource += 1) {
      const traded = listed("soldResources", SOLD_SLOTS, resource) || listed("boughtResources", BOUGHT_SLOTS, resource);
      if (others && !traded) bytes[amountsAt + resource] = 0;
    }
  }
}

/**
 * Cuts a zero-ended name at its first extension mark (FileRemoveExtension).
 * @param {Uint8Array} bytes name buffer, changed in place
 * @returns {void}
 */
function removeExtension(bytes) {
  for (let index = 0; index < bytes.length && bytes[index] !== 0; index += 1) {
    if (bytes[index] === EXTENSION_MARK) {
      bytes[index] = 0;
      return;
    }
  }
}

/**
 * Puts the mark, the letters of the extension and the end behind a zero-ended name (FileAppendExtension).
 * @param {Uint8Array} bytes name buffer, changed in place
 * @param {string} extension the three letters
 * @returns {void}
 */
function appendExtension(bytes, extension) {
  let end = 0;
  while (end < bytes.length && bytes[end] !== 0) end += 1;
  const tail = [EXTENSION_MARK, ...Array.from(extension, (letter) => letter.charCodeAt(0) & BYTE), 0];
  tail.forEach((value, index) => {
    if (end + index < bytes.length) bytes[end + index] = value;
  });
}

/**
 * Leaves the name of the started map as the map loader does (ScenarioLoadMap): the file name of the chosen map is cut at its
 * extension mark, the extension is put back for the load and cut again. The name is then followed by its end, the letters
 * of the extension and another end; the bytes behind stay what the buffer held.
 * @param {Uint8Array} bytes map name chunk, changed in place
 * @param {string} fileName file name of the map with its extension
 * @returns {void}
 */
export function storeMapName(bytes, fileName) {
  const length = Math.min(fileName.length, bytes.length - 1);
  for (let index = 0; index < length; index += 1) bytes[index] = fileName.charCodeAt(index) & BYTE;
  bytes[length] = 0;
  removeExtension(bytes);
  appendExtension(bytes, MAP_EXTENSION);
  removeExtension(bytes);
}

/**
 * Builds the saved game a scenario map starts with.
 * @param {{format: string, sectionList: Array}} map parsed scenario map (parseScenarioFile)
 * @param {{difficulty: number, playerName?: string, mapFileName?: string, missionId?: number, campaign?: number, campaignLink?: number,
 *   previousCampaignLink?: number, personalSavings?: number, carried?: Object<string, Uint8Array>, crtRandom?: {seed: number},
 *   keepRouteIds?: boolean}} options
 *   difficulty and player name of the settings, the file name of the map, the mission cells of the settings (mission id, campaign
 *   and its two links) and the savings of the last mission, the program's chunks of the game before (PROGRAM_CHUNKS, none in a
 *   program that has just started) and the C runtime rand state; keepRouteIds for Load map of the editor, which reads the map
 *   without the new game steps (ScenarioLoadMap alone), so the city objects keep their route ids
 * @returns {{format: string, version: number, mapVersion: number, chunkCount: number, sections: Object<string, {name: string, data: Uint8Array}>, crtRandom: {seed: number}}}
 *   the parsed saved game, the version of the map file it came from and the C runtime rand state after the name draws
 */
export function newGameFromMap(map, options) {
  const { difficulty, playerName = "", missionId = 0, personalSavings = 0, mapFileName = "", carried = {} } = options;
  const crtRandom = options.crtRandom ?? createCrtRandom(0);
  const chunks = {};
  for (const [name, , size, count] of SAVED_CHUNK_TABLE) chunks[name] = new Uint8Array(size * count);
  const word = (name, value, type = "i32") => writeValue(chunkView(chunks, name).view, 0, { offset: 0, type }, value);

  // Clears and the player (ScenarioNewGameSetup before the map load).
  const cities = chunkView(chunks, "cities");
  initPlayer(cities.view, PLAYER_INDEX * CITY_RECORD_SIZE);
  word("currentCity", PLAYER_INDEX, "u32");
  word("newestMessage", NONE);
  drawWalkerNames(crtRandom).forEach((value, slot) => word(WALKER_NAME_CHUNKS[slot], value));

  // The cells the setup leaves alone hold what the program has: its start values, or the ones of the game before.
  Object.entries(startSpotChunks()).forEach(([name, bytes]) => chunks[name].set(bytes));
  Object.entries(VEGETATION_RATE_START).forEach(([name, value]) => writeValue(chunkView(chunks, "vegetationRates").view, 0, VegetationRateField[name], value));
  for (const name of PROGRAM_CHUNKS) {
    if (carried[name]?.length === chunks[name].length) chunks[name].set(carried[name]);
  }
  // The message reset clears the type and unsets the phrase of the records and leaves their other fields
  // (CityMessageInitializeScenario).
  const messages = chunkView(chunks, "messages");
  for (let index = 0; index < MESSAGE_CAPACITY; index += 1) {
    messages.view.setInt16(index * MESSAGE_RECORD_SIZE + MESSAGE_PHRASES_AT, NONE, true);
    messages.view.setInt16(index * MESSAGE_RECORD_SIZE + MessageRecordField.type.offset, 0, true);
  }
  // The repair queues are objects of the program (cityScreen.js keeps them over the games); these are the ones of its start.
  encodeShipQueues(chunks.history, createProgramShipQueues());

  // The map's own chunks (ScenarioLoadMap).
  for (const [name] of SAVED_CHUNK_TABLE) {
    const data = loadedChunk(map, name);
    if (data && name !== "fileVersion" && name !== "schemaPresent" && name !== "schema") chunks[name].set(data.subarray(0, chunks[name].length));
  }
  if (Number.isInteger(map.version)) upgradeMapChunks(chunks, map.version);
  normalizeCityAmounts(chunks);
  if (mapFileName) storeMapName(chunks.mapName, mapFileName);
  resetMapChunks(chunks);

  // ScenarioInitCustom.
  const scenario = chunkView(chunks, "scenario");
  const field = (name) => {
    const spec = ScenarioStart[name];
    const read = { i16: "getInt16", u16: "getUint16", i32: "getInt32" }[spec.type];
    return scenario.view[read](spec.offset, true);
  };
  const store = (name, value) => writeValue(scenario.view, 0, ScenarioStart[name], value);
  let exitX = field("landEntryX");
  let exitY = field("landEntryY");
  if (exitX === UNSET_POINT || exitY === UNSET_POINT) {
    exitX = (field("mapWidth") - 1) & UNSET_POINT;
    exitY = Math.trunc(field("mapHeight") / 2) & UNSET_POINT;
    store("landEntryX", exitX);
    store("landEntryY", exitY);
  }
  const player = PLAYER_INDEX * CITY_RECORD_SIZE;
  const setPlayer = (name, value) => writeValue(cities.view, player, PlayerStart[name], value);
  const gridStart = field("mapGridStart");
  setPlayer("entryX", exitX & 255);
  setPlayer("entryY", exitY & 255);
  setPlayer("entryGridOffset", (gridStart + (exitX & 255) + (exitY & 255) * GRID_STRIDE) | 0);
  if (field("landExitX") === UNSET_POINT || field("landExitY") === UNSET_POINT) {
    store("landExitX", exitX);
    store("landExitY", exitY);
  }
  const quakeX = field("landExitX") & 255;
  const quakeY = field("landExitY") & 255;
  setPlayer("landExitX", quakeX);
  setPlayer("landExitY", quakeY);
  setPlayer("landExitGridOffset", (gridStart + quakeX + quakeY * GRID_STRIDE) | 0);
  const percentage = DIFFICULTY_PERCENTAGES[difficulty];
  const funds = adjustByPercentage(field("initialFunds"), percentage);
  writeValue(cities.view, player, CityField.treasury, funds);
  setPlayer("treasuryCopy", funds);
  let year = field("startYear");
  word("year", year);
  year += field("survivalMode") !== 0 ? field("survivalYears") : field("deadlineMode") !== 0 ? field("deadlineYears") : OPEN_ENDED_YEARS;
  word("deadlineYear", year | 0);
  initEmpireCities(chunks, options.keepRouteIds ?? false);
  // ResetScenarioRecords clears the trade boats; the empire scroll comes from the map's slot of its climate (stride of a slot),
  // then the first final step clamps it to the empire map and the render size (EmpireCheckScrollBoundariesBorrowed).
  chunks.tradeBoats.fill(0);
  word("nextTradeBoat", 0);
  const slots = chunkView(chunks, "empireCitySlots");
  const slotAt = field("environment") * SLOT_BYTES;
  const scroll = clampEmpireScroll(slots.view.getInt16(slotAt, true), slots.view.getInt16(slotAt + 2, true), options);
  word("empireScrollX", scroll.x);
  word("empireScrollY", scroll.y);

  // The tail of ScenarioNewGameSetup: the player name copy, the header's name flag and the second funds adjustment.
  storePlayerName(chunks.playerNames, playerName);
  chunkView(chunks, "cityHeader").bytes[HEADER_NAME_FLAG] = 1;
  writeValue(cities.view, player, CityField.treasury, adjustByPercentage(readValue(cities.view, player, CityField.treasury), percentage));

  // The start's menu step resets the four view bookmarks to unset (ScenarioStartBindings, NativeSavedPairsReset).
  new Int32Array(chunks.cityBookmarks.buffer, chunks.cityBookmarks.byteOffset, chunks.cityBookmarks.length >> 2).fill(NONE);

  // The rest of ScenarioStartMission for a custom scenario.
  word("difficulty", difficulty);
  word("isCustomScenario", 1);
  // The start puts the mission cells of the settings back after the setup, and the menu's custom start is no replay.
  word("missionId", missionId, "u8");
  word("campaign", options.campaign ?? 0, "u8");
  word("campaignLink", options.campaignLink ?? 0, "u8");
  word("previousCampaignLink", options.previousCampaignLink ?? 0, "u8");
  word("gameIsReplay", 0, "u8");
  word("startingFavor", STARTING_FAVOR[difficulty]);
  word("personalSavings", personalSavings);
  writeValue(cities.view, player, CityField.kingdomRating, STARTING_FAVOR[difficulty]);
  writeValue(cities.view, player, CityField.personalSavings, 0);
  const rank = field("initialRank");
  writeValue(cities.view, player, CityField.initialRank, rank);
  writeValue(cities.view, player, CityField.rankClamped, Math.min(rank, MAX_RANK));
  writeValue(cities.view, player, CityField.salary, SALARY_BY_RANK[Math.min(rank, MAX_RANK)]);
  setPlayer("tutorialActiveA", 1);
  setPlayer("tutorialActiveB", 1);
  setPlayer("difficulty", difficulty);
  chunks.tutorialFlags.fill(1);
  chunks.menuFlags.fill(1);

  const sections = Object.fromEntries(SAVED_CHUNK_TABLE.map(([name]) => [name, { name, data: chunks[name] }]));
  return { format: "save", version: SAVE_FILE_VERSION, mapVersion: map.version, chunkCount: SAVED_CHUNK_TABLE.length, sections, crtRandom };
}
