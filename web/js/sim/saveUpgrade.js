/**
 * Upgrades of an older saved game or campaign mission (the version steps of the native SavedGameStateRead,
 * game/scenario/SavedGameStateRead.c). Most missions of mission1.pak are version 147 to 150, so every campaign start needs them.
 * The chunk steps run on the parsed file before the city state is built, the record steps on the city state.
 * The steps for versions before 147 are in oldSaveUpgrade.js.
 */
import { META } from "../assets/saveFile.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { resetMonumentSpots } from "./monumentStageWork.js";
import { upgradeEmpireObjectFlags, upgradeEventResources } from "./mapUpgrade.js";
import { upgradeOldChunks, upgradeOldRecords } from "./oldSaveUpgrade.js";
import { repairWalkerNames } from "./walkerNames.js";

/** File versions before which each upgrade runs (the native version checks). */
const Version = Object.freeze({
  ShipWalkerIds: 148,
  BuildingFields: 149,
  KnownResources: 150,
  PredatorVariant: 151,
  EventResources: 152,
  EmpireObjectFlags: 153,
  MissionRecords: 154,
  AllowedBuildingsTail: 155,
  WorkshopTables: 156,
  Countdowns: 157,
  SweepTotal: 158,
  OpenPlay: 159,
  Statues: 160,
});

/** Entries of the scenario metadata chunk the upgrades write. */
const PREDATOR_VARIANT_AT = 700;
const ALLOWED_TAIL_AT = 1122;
const ALLOWED_TAIL_BYTES = 110;
/**
 * The saved part of the mission records after their reset (MissionRecordsReset): no carried savings, then the first legion
 * record with no legion (255) and no experience (-1). A file older than the records starts with these.
 */
const RESET_MISSION_RECORDS = Object.freeze([0, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255]);
/** Mummy limit set for older files. */
const OLD_FILE_MUMMY_LIMIT = 10;
/** Workshop entries of the older tables. */
const OLD_WORKSHOPS = 20;
/** Formation records checked for a ship. */
const FORMATIONS = 50;
/** Walker types that carry a legion (native Transport, EnemyTransport and EgyptianTransport). */
const TRANSPORT = 77;
const LEGION_SHIPS = new Set([TRANSPORT, 92, 101]);
/** Action state of a dying walker (native WalkerActionDying). */
const DYING = 4;
/** Flag bit of an old statue orientation, and the bit the current record keeps it in. */
const OLD_STATUE_FLAG = 64;
const STATUE_FLAG_SHIFT = 4;
const STATUE_TURNS = 4;
const STATUES = new Set([BuildingType.SmallStatue, BuildingType.MediumStatue, BuildingType.LargeStatue]);
const ORDER_BUILDINGS = new Set([
  BuildingType.Bazaar, BuildingType.Granary, BuildingType.StorageYard, BuildingType.BazaarUp, BuildingType.GranaryUp, BuildingType.StorageYardUp,
]);
/** Work spot groups that restart when the city has no such monument, in the native order, with their building types. */
const SPOT_MONUMENTS = Object.freeze([
  ["caesareum", [BuildingType.Caesareum]],
  ["lighthouse", [BuildingType.Lighthouse]],
  ["library", [BuildingType.AlexandriaLibrary]],
  ["abuSimbel", [BuildingType.AbuSimbel]],
  ["royalTombBindings", [BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb]],
]);

/**
 * Applies the chunk upgrades to a parsed saved game or mission. The changed sections are copies; the given object stays as read.
 * @param {{format: string, version: number|null, sections: Object<string, {data: Uint8Array}>}} parsed parsed file
 * @returns {Object} the upgraded file, or the same object when it is current
 */
export function upgradeSavedGame(parsed) {
  const { version } = parsed;
  if (parsed.format !== "save" || !Number.isInteger(version) || version >= Version.Statues) return parsed;
  const sections = { ...parsed.sections };
  /** Copies a section once and returns a view over its bytes, or null when the file lacks it. */
  const edit = (name) => {
    const section = sections[name];
    if (!section) return null;
    if (section === parsed.sections[name]) sections[name] = { ...section, data: section.data.slice() };
    const { data } = sections[name];
    return new DataView(data.buffer, data.byteOffset, data.byteLength);
  };
  const setWord = (name, value) => edit(name)?.setInt32(0, value, true);
  upgradeOldChunks(edit, version);
  if (version < Version.PredatorVariant) edit("scenario")?.setInt16(PREDATOR_VARIANT_AT, 0, true);
  if (version < Version.EventResources && sections.events && sections.resourcePrices) {
    upgradeEventResources(edit("events"), edit("resourcePrices"));
  }
  if (version < Version.EmpireObjectFlags && sections.empireObjects) upgradeEmpireObjectFlags(edit("empireObjects"));
  // The read of an older file stops before the mission records and resets them.
  if (version < Version.MissionRecords) sections.missionRecords = { ...sections.missionRecords, data: Uint8Array.from(RESET_MISSION_RECORDS) };
  if (version < Version.AllowedBuildingsTail && edit("scenario")) {
    sections.scenario.data.fill(0, ALLOWED_TAIL_AT, ALLOWED_TAIL_AT + ALLOWED_TAIL_BYTES);
  }
  if (version < Version.Countdowns) {
    for (const name of ["sweepCountdown", "frogsCountdown", "pyramidSpeedupCountdown"]) setWord(name, 0);
    edit("scenario")?.setUint8(META.monumentEra, 1);
  }
  if (version < Version.SweepTotal) setWord("sweepTotal", 0);
  if (version < Version.OpenPlay) edit("scenario")?.setUint8(META.openPlay, 0);
  setWord("locustCountdown", 0);
  setWord("mummyLimit", OLD_FILE_MUMMY_LIMIT);
  setWord("hailstormCountdown", 0);
  return { ...parsed, sections };
}

/**
 * Finds the ship of each legion again (GameFileRebuildShipWalkerIds): a link to another walker type is cleared, then every
 * live transport with a legion aboard is linked to its formation.
 * @param {{formations: Array<Object>, walkers: Array<Object>}} state city state
 * @returns {void}
 */
function rebuildShipWalkerIds(state) {
  for (const formation of (state.formations ?? []).slice(0, FORMATIONS)) {
    if (formation && !LEGION_SHIPS.has(state.walkers[formation.shipWalkerId]?.type)) formation.shipWalkerId = 0;
  }
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (walker?.type !== TRANSPORT || walker.state !== WalkerState.Alive || walker.actionState === DYING || !walker.hasLegionAboard) continue;
    const formation = state.formations?.[walker.shipFormationId];
    if (formation) formation.shipWalkerId = id;
  }
}

/**
 * Splits the storage id of the older building records (BuildingsResetRuntimeFields): it held the ferry queue of a landing and
 * the repair queue of a shipwright.
 * @param {{buildings: Array<Object>}} state city state
 * @returns {void}
 */
function splitStorageIds(state) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building) continue;
    const type = building.buildingType;
    const { storageId } = building;
    building.ferryQueueId = type === BuildingType.FerryLanding ? storageId : 0;
    building.repairQueueId = type === BuildingType.Shipwright ? storageId : 0;
    if (!ORDER_BUILDINGS.has(type)) building.storageId = 0;
  }
}

/**
 * Turns the statues of an older file (GameFileUpgradeBuildingOrientation). The flag is never cleared between two statues, so
 * a flagged statue also marks the later ones, as in the original.
 * @param {{buildings: Array<Object>}} state city state
 * @returns {void}
 */
function turnStatues(state) {
  let flag = 0;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (building?.state !== BuildingState.InUse || !STATUES.has(building.buildingType)) continue;
    let value = building.orientation;
    if ((value & OLD_STATUE_FLAG) !== 0) {
      flag = 1;
      value -= OLD_STATUE_FLAG;
    }
    value += 1;
    if (value === STATUE_TURNS) value = 0;
    building.orientation = ((flag << STATUE_FLAG_SHIFT) + value) & 255;
  }
}

/**
 * Cuts the tile lists that lead back to their first walker (the walker pass of CityRebuildBuildingTilesAndWalkerChains, run on
 * every load): the link that closes the ring is cleared.
 * @param {{walkers: Array<Object>}} state city state
 * @returns {void}
 */
export function cutWalkerChainRings(state) {
  const { walkers } = state;
  for (let id = 1; id < walkers.length; id += 1) {
    if (!walkers[id] || walkers[id].state === WalkerState.Unused) continue;
    let previous = id;
    let next = walkers[id].nextWalkerIdOnSameTile ?? 0;
    /* A ring the walker leads into but is not part of never ends in the original; the step count ends it here. */
    for (let steps = 0; next !== 0 && steps < walkers.length; steps += 1) {
      if (next === id) {
        walkers[previous].nextWalkerIdOnSameTile = 0;
        break;
      }
      previous = next;
      next = walkers[next]?.nextWalkerIdOnSameTile ?? 0;
    }
  }
}

/**
 * Applies the record upgrades of a loaded file and the steps of every load: the walker names are repaired, the work spots of
 * absent monuments restart and the pyramid speedup is active while its countdown runs.
 * @param {Object} state city state after attachHostConfig
 * @param {number|null|undefined} version version word of the file
 * @param {{difficulty?: number}} [settings] game settings; the oldest files take their difficulty
 * @returns {void}
 */
export function upgradeLoadedRecords(state, version, settings) {
  repairWalkerNames(state);
  if (Number.isInteger(version)) {
    const { city } = state;
    upgradeOldRecords(state, version, settings);
    if (version < Version.ShipWalkerIds) rebuildShipWalkerIds(state);
    if (version < Version.BuildingFields) splitStorageIds(state);
    if (version < Version.KnownResources) {
      city.foodKnown?.fill(0);
      city.resourceKnown?.fill(0);
    }
    if (version < Version.AllowedBuildingsTail) {
      for (const building of state.buildings) if (building) building.houseZooAccess = 0;
      city.festivalSquareShows = 0;
      city.festivalSquareNoShows = 0;
    }
    if (version < Version.WorkshopTables && city.legacyWorkshopStock) {
      const widened = (table) => Array.from({ length: OLD_WORKSHOPS * 2 }, (_, index) => (index < OLD_WORKSHOPS ? table[index] : 0));
      city.workshopStock = widened(city.legacyWorkshopStock);
      city.workshopSpace = widened(city.legacyWorkshopSpace);
    }
    if (version < Version.Statues) turnStatues(state);
  }
  const present = new Set(state.buildings.filter((building) => building?.state === BuildingState.InUse).map((building) => building.buildingType));
  for (const [group, types] of SPOT_MONUMENTS) {
    if (!types.some((type) => present.has(type))) resetMonumentSpots(state, group);
  }
  state.pyramidSpeedupActive = (state.pyramidSpeedupCountdown ?? 0) > 0 ? 1 : 0;
  cutWalkerChainRings(state);
}
