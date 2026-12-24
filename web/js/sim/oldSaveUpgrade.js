/**
 * Upgrades of a saved game older than version 147 (the first steps of the native SavedGameStateRead,
 * game/scenario/SavedGameStateRead.c). No shipped mission needs them, only saves of the first releases. The chunk steps rewrite
 * the record layouts before the city state is built, the record steps run on the city state.
 * Original owners: game/runtime/GameFileUpgrade.c, game/scenario/PlayerRelayout.c, game/core/StaticObjects.c,
 * game/building/TypeQueries.c (BuildingsMigrateRecordLayout, MonumentsResetRuntimeFields), game/ui/CityMessageText.c and
 * game/walker/RecordQueries.c (WalkerSaveWarshipSources).
 */
import { EVENT_COUNT_BYTES, EVENT_RECORD_SIZE, META } from "../assets/saveFile.js";
import { BuildingType } from "./buildMenu.js";
import {
  BUILDING_RECORD_SIZE, BuildingField, BuildingState, CITY_RECORD_SIZE, CityField, WALKER_RECORD_SIZE, WalkerField, WalkerState,
} from "./cityState.js";
import { FLOOD_SETTINGS_FIELDS } from "./floodSettings.js";
import { COMPLEX_ROWS } from "./monumentCompletion.js";
import { obeliskFirstUnfinished, obeliskResetWorkSpots } from "./obeliskWork.js";
import { PyramidStyle } from "./pyramidPlacement.js";
import { MASTABA_PART_COUNTS, PYRAMID_PART_COUNTS } from "./pyramidPlacementData.js";

/** File versions before which each step runs (the native version checks). */
const Version = Object.freeze({
  AllowedBuildings: 117,
  EmpireObjectStates: 118,
  FormationRequests: 120,
  MessagePhrases: 121,
  GranaryTotals: 122,
  PlayerCounts: 123,
  RecordLayouts: 124,
  FloodSettings: 125,
  WalkerFields: 127,
  ServiceVisits: 128,
  MessageTexts: 129,
  NextFloodQuality: 132,
  Replay: 133,
  Difficulty: 134,
  ObeliskSpots: 136,
  WarshipSources: 139,
  Bookmarks: 143,
  EventReasons: 144,
  MonumentFields: 146,
  LastFloodQuality: 147,
});

/** Player records of a saved game. */
const PLAYERS = 2;
/** Resource slots of the older record layouts (30, the later resources are new). */
const OLD_RESOURCES = 30;
/** Building allowance slots that an old file starts with. */
const ALLOWED_AT_FIRST = 50;

/** Empire object record: stride, count and the fields the state step reads (EmpireObjectRecord). */
const EmpireObject = Object.freeze({ size: 98, count: 200, kind: 0, inUse: 1, cityType: 24, cityKind: 1 });
/** Current city type of each older one, 0 to 6 (GameFileUpgradeEmpireObjectStates). */
const EMPIRE_CITY_TYPES = Object.freeze([4, 0, 1, 4, 6, 4, 6]);

/** Message record: stride, count, type and the three first phrases (CityMessageRecord). */
const Message = Object.freeze({ size: 48, count: 1000, type: 10, phrases: 16, clearedPhrases: 3 });
/** Text entry added to an old message type, below and from the first type of the second block (CityMessageTextId). */
const MESSAGE_SECOND_BLOCK = 51;
const MESSAGE_TEXT_SHIFTS = Object.freeze([99, 199]);

/** Tables of the older player record (CityRecord legacyGranaryFoodTotals, legacyStorageSpace and legacyResourcesStored). */
const OldPlayer = Object.freeze({ granaryFoodTotals: 10496, granaryFoods: 7, storageSpace: 10134, resourcesStored: 10206 });
/** Byte runs of the current player record in order, as [offset in the older record or null for zeros, bytes] (PlayerRelayout.c). */
const PLAYER_RUNS = Object.freeze([
  [0, 10194], [null, 12], [10194, 60], [null, 12], [10254, 60], [null, 12], [10314, 60], [null, 12], [10374, 60],
  [null, 12], [10494, 2], [10436, 68], [10544, 40], [10624, 12], [10616, 272], [10908, 120], [null, 24],
  [11028, 4428], [15460, 320], [15456, 480], [16256, 860], [null, 4], [17120, 440], [null, 4], [17564, 40],
  [17608, 8], [17612, 400], [18016, 7], [18019, 1], [18024, 4], [18024, 196], [18224, 136], [18220, 92], [18448, 196],
  [null, 24], [18644, 120], [null, 24], [18764, 10], [null, 78],
]);
/** Byte runs of the current empire city record (LegacyEmpireCityRecord). */
const EMPIRE_CITY = Object.freeze({ size: 106, count: 61 });
const EMPIRE_CITY_RUNS = Object.freeze([
  [0, 6 + OLD_RESOURCES], [null, 6], [36, OLD_RESOURCES], [null, 6], [66, 28],
]);
/** Byte runs of the current storage record (LegacyStorageRecord); the older one had no get amounts. */
const STORAGE = Object.freeze({ size: 196, count: 200 });
const STORAGE_RUNS = Object.freeze([
  [0, 10 + OLD_RESOURCES], [null, 6], [40, 6], [46, OLD_RESOURCES * 2], [null, 12 + 72],
]);
/** Moved byte runs of the current building record as [offset, older offset, bytes] (BuildingsMigrateRecordLayout). */
const OLD_BUILDING_BYTES = 244;
/** Bytes that only a house, a pyramid or a sphinx keeps in place. */
const BUILDING_TYPE_RUNS = Object.freeze([[146, null, 12], [158, 146, 13], [172, 160, 12]]);
const BUILDING_RUNS = Object.freeze([[184, 172, 18], [204, 192, 52]]);

/** Default flood season of an old file (FloodplainSettingsSetDefaults); the last quality stays. */
const FLOOD_DEFAULTS = Object.freeze({
  initialSeason: 180, initialDuration: 70, initialQuality: 100, season: 180, duration: 70, quality: 100, reserved: 0, nextQuality: 100,
});
/** Event records, their four reason bytes and the value of an unset reason. */
const EVENT_COUNT = 150;
const EVENT_REASONS = Object.freeze({ offset: 106, count: 4, unset: 6 });
/** Formation records of a saved game. */
const FORMATIONS = 50;
/** Player warship walker type and the action state of a dying walker. */
const WARSHIP = 78;
const DYING = 4;

/**
 * Rebuilds records from byte runs of their older layout.
 * @param {Uint8Array} data records, rewritten in place
 * @param {number} size record stride
 * @param {number} count records
 * @param {ReadonlyArray<ReadonlyArray<number|null>>} runs runs of the current record as [older offset or null, bytes]
 * @returns {void}
 */
function relayoutRecords(data, size, count, runs) {
  for (let start = 0; start + size <= Math.min(data.length, size * count); start += size) {
    const old = data.slice(start, start + size);
    let at = start;
    for (const [source, bytes] of runs) {
      if (source === null) data.fill(0, at, at + bytes);
      else data.set(old.subarray(source, source + bytes), at);
      at += bytes;
    }
  }
}

/**
 * Moves the building records to the current layout (BuildingsMigrateRecordLayout).
 * @param {DataView} view buildings chunk
 * @returns {void}
 */
function relayoutBuildings(view) {
  const data = new Uint8Array(view.buffer, view.byteOffset, view.byteLength);
  for (let start = 0; start + BUILDING_RECORD_SIZE <= data.length; start += BUILDING_RECORD_SIZE) {
    const old = data.slice(start, start + OLD_BUILDING_BYTES);
    const type = view.getInt16(start + BuildingField.buildingType.offset, true);
    const keepsPlace = (type >= BuildingType.HouseCrudeHut && type <= BuildingType.HousePalatialEstate)
      || type === BuildingType.Pyramid || type === BuildingType.Sphinx;
    data.fill(0, start + OLD_BUILDING_BYTES, start + BUILDING_RECORD_SIZE);
    for (const [at, source, bytes] of keepsPlace ? BUILDING_RUNS : [...BUILDING_TYPE_RUNS, ...BUILDING_RUNS]) {
      if (source === null) data.fill(0, start + at, start + at + bytes);
      else data.set(old.subarray(source, source + bytes), start + at);
    }
  }
}

/**
 * Widens the player tables of the older files (NativePlayerGranaryTotalsMove and GameFileUpgradeWidenPlayerCounts).
 * @param {DataView} view cities chunk
 * @param {number} version file version
 * @returns {void}
 */
function movePlayerTables(view, version) {
  for (let player = 0; player < PLAYERS; player += 1) {
    const at = player * CITY_RECORD_SIZE;
    if (version < Version.GranaryTotals) {
      for (let i = 0; i < OldPlayer.granaryFoods; i += 1) {
        view.setUint32(at + CityField.granaryFoodTotals.offset + i * 4, view.getUint32(at + OldPlayer.granaryFoodTotals + i * 4, true), true);
      }
    }
    for (let i = 0; i < OLD_RESOURCES; i += 1) {
      view.setInt32(at + CityField.storageSpace.offset + i * 4, view.getInt16(at + OldPlayer.storageSpace + i * 2, true), true);
      view.setInt32(at + CityField.resourcesStored.offset + i * 4, view.getInt16(at + OldPlayer.resourcesStored + i * 2, true), true);
    }
  }
}

/**
 * Renumbers the city types of the empire objects (GameFileUpgradeEmpireObjectStates).
 * @param {DataView} view empireObjects chunk
 * @returns {void}
 */
export function renumberEmpireCities(view) {
  for (let index = 0; index < EmpireObject.count; index += 1) {
    const at = index * EmpireObject.size;
    if (view.getUint8(at + EmpireObject.inUse) === 0 || view.getUint8(at + EmpireObject.kind) !== EmpireObject.cityKind) continue;
    const type = EMPIRE_CITY_TYPES[view.getUint8(at + EmpireObject.cityType)];
    if (type !== undefined) view.setUint8(at + EmpireObject.cityType, type);
  }
}

/**
 * Upgrades the message records: the first phrases are unset (CityMessagesClearPhrases) and the types become text entries up
 * to the first empty record (GameFileUpgradeMessageTextIds).
 * @param {DataView} view messages chunk
 * @param {number} version file version
 * @returns {void}
 */
function upgradeMessages(view, version) {
  if (version < Version.MessagePhrases) {
    for (let index = 0; index < Message.count; index += 1) {
      for (let phrase = 0; phrase < Message.clearedPhrases; phrase += 1) {
        view.setInt16(index * Message.size + Message.phrases + phrase * 2, -1, true);
      }
    }
  }
  for (let index = 0; index < Message.count; index += 1) {
    const at = index * Message.size + Message.type;
    const type = view.getInt16(at, true);
    if (type === 0) return;
    view.setInt16(at, type + MESSAGE_TEXT_SHIFTS[type < MESSAGE_SECOND_BLOCK ? 0 : 1], true);
  }
}

/**
 * Allows the first buildings and forbids the others (the oldest files hold no allowance table).
 * @param {DataView} view scenario chunk
 * @returns {void}
 */
export function resetAllowedBuildings(view) {
  for (let i = 0; i < META.allowedBuildingSlots; i += 1) view.setUint16(META.allowedBuildings + i * 2, i < ALLOWED_AT_FIRST ? 1 : 0, true);
}

/**
 * Clears the kingdom service and the request of every walker (SaveStepWalkerFields).
 * @param {DataView} view walkers chunk
 * @returns {void}
 */
export function resetWalkerRequests(view) {
  for (let at = WALKER_RECORD_SIZE; at + WALKER_RECORD_SIZE <= view.byteLength; at += WALKER_RECORD_SIZE) {
    view.setUint8(at + WalkerField.kingdomService.offset, 0);
    view.setInt16(at + WalkerField.requestEventId.offset, -1, true);
  }
}

/**
 * Unsets the four reason phrases of every scenario event.
 * @param {DataView} view events chunk
 * @returns {void}
 */
export function resetEventReasons(view) {
  for (let i = 0; i < EVENT_COUNT; i += 1) {
    const at = EVENT_COUNT_BYTES + i * EVENT_RECORD_SIZE + EVENT_REASONS.offset;
    for (let reason = 0; reason < EVENT_REASONS.count; reason += 1) view.setUint8(at + reason, EVENT_REASONS.unset);
  }
}

/**
 * Writes the default flood season (FloodplainSettingsSetDefaults).
 * @param {DataView} view floodplain chunk
 * @returns {void}
 */
export function setFloodDefaults(view) {
  for (const [name, value] of Object.entries(FLOOD_DEFAULTS)) view.setInt32(FLOOD_SETTINGS_FIELDS.indexOf(name) * 4, value, true);
}

/**
 * Upgrades the flood settings (FloodplainSettingsSetDefaults, FloodplainSettingsResetNextQuality and the last quality).
 * @param {DataView} view floodplain chunk
 * @param {number} version file version
 * @returns {void}
 */
function upgradeFloodSettings(view, version) {
  const at = (name) => FLOOD_SETTINGS_FIELDS.indexOf(name) * 4;
  if (version < Version.FloodSettings) setFloodDefaults(view);
  if (version < Version.NextFloodQuality) view.setInt32(at("nextQuality"), view.getInt32(at("initialQuality"), true), true);
  view.setInt32(at("lastQuality"), view.getInt32(at("quality"), true), true);
}

/**
 * Applies the chunk steps of a file older than version 147, in the native order.
 * @param {(name: string) => DataView | null} edit gives a view over a private copy of a chunk, or null when the file lacks it
 * @param {number} version file version
 * @returns {void}
 */
export function upgradeOldChunks(edit, version) {
  if (version >= Version.LastFloodQuality) return;
  /** Runs a step on a chunk the file has. */
  const on = (name, step) => {
    const view = edit(name);
    if (view) step(view, new Uint8Array(view.buffer, view.byteOffset, view.byteLength));
  };
  if (version < Version.AllowedBuildings) on("scenario", resetAllowedBuildings);
  if (version < Version.EmpireObjectStates) on("empireObjects", renumberEmpireCities);
  if (version < Version.PlayerCounts) on("cities", (view) => movePlayerTables(view, version));
  if (version < Version.RecordLayouts) {
    on("empireCities", (_, data) => relayoutRecords(data, EMPIRE_CITY.size, EMPIRE_CITY.count, EMPIRE_CITY_RUNS));
    on("cities", (_, data) => relayoutRecords(data, CITY_RECORD_SIZE, PLAYERS, PLAYER_RUNS));
    on("buildings", relayoutBuildings);
    on("storages", (_, data) => relayoutRecords(data, STORAGE.size, STORAGE.count, STORAGE_RUNS));
  }
  on("floodplain", (view) => upgradeFloodSettings(view, version));
  if (version < Version.WalkerFields) on("walkers", resetWalkerRequests);
  if (version < Version.ServiceVisits) on("serviceVisits", (_, data) => data.fill(0));
  if (version < Version.MessageTexts) on("messages", (view) => upgradeMessages(view, version));
  if (version < Version.Replay) on("gameIsReplay", (view) => view.setUint8(0, 0));
  if (version < Version.Bookmarks) on("cityBookmarks", (_, data) => data.fill(255));
  if (version < Version.EventReasons) on("events", resetEventReasons);
}

/**
 * Clears the shown flag of the monument completion messages (MonumentsResetRuntimeFields): the first record of each monument
 * is cleared and its further parts are skipped.
 * @param {Object} state city state with buildings, city and pyramidStyle
 * @returns {void}
 */
function clearMonumentFlags(state) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (building?.state !== BuildingState.InUse) continue;
    const type = building.buildingType;
    if (type === BuildingType.Pyramid) {
      building.pyramidCompletionShown = 0;
      const counts = state.pyramidStyle === PyramidStyle.mastaba ? MASTABA_PART_COUNTS : PYRAMID_PART_COUNTS;
      id += (counts[building.pyramidSizeVariant] ?? 1) - 1;
    } else if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) {
      building.pyramidCompletionShown = 0;
    } else if (type === BuildingType.Sphinx) {
      state.city.sphinxCompletionShown = 0;
    } else if (COMPLEX_ROWS[type]) {
      building[COMPLEX_ROWS[type].flag] = 0;
      // The completion check also skips the record after a lighthouse; this step does not.
      if (type !== BuildingType.Lighthouse) id += COMPLEX_ROWS[type].skip;
    }
  }
}

/**
 * Applies the record steps of a file older than version 147, in the native order.
 * @param {Object} state city state after attachHostConfig
 * @param {number} version file version
 * @param {{difficulty?: number}} [settings] game settings; an old file takes their difficulty
 * @returns {void}
 */
export function upgradeOldRecords(state, version, settings = {}) {
  const formations = (state.formations ?? []).slice(1, FORMATIONS);
  if (version < Version.FormationRequests) for (const formation of formations) if (formation) formation.requestEventId = -1;
  if (version < Version.Difficulty && settings.difficulty !== undefined) state.city.difficulty = settings.difficulty;
  if (version < Version.ObeliskSpots) {
    const id = obeliskFirstUnfinished(state);
    if (id !== 0) obeliskResetWorkSpots(state, state.buildings[id]);
  }
  if (version < Version.WarshipSources) {
    for (const walker of state.walkers) {
      if (walker?.type !== WARSHIP || walker.state !== WalkerState.Alive || walker.actionState === DYING) continue;
      walker.savedSourceX = walker.x;
      walker.savedSourceY = walker.y;
    }
  }
  if (version < Version.MonumentFields) {
    clearMonumentFlags(state);
    for (const formation of formations) if (formation) formation.ticksWithoutTarget = 0;
  }
}
