/**
 * Host effects of the gods (state.godEffects, read by gods.js through its effect helper): the flood quality change
 * of the Osiris blessings and curses, the storage yard count and the storage curse of Seth, the god trade and farm
 * counters of Ra and Osiris, the curses of godCurses.js and the blessings of godBlessings.js.
 */
import { floodSettingsOf } from "./floodSettings.js";
import { BuildingType } from "./buildMenu.js";
import {
  adjustHouseSentiment, cityLocustsStart, cityStartPlague, destroyBestHouses, frogPlague, hailstorm, ptahMajorCurse, ptahMinorCurse,
  sethDestroyStrongestFort, sethStorageCurse, sinkAllShips,
} from "./godCurses.js";
import { bastMajorBlessing, ptahMinorBlessing } from "./godBlessings.js";
import { spawnCelebrants } from "./festivals.js";
import { pyramidReadyForCompletion } from "./monumentScore.js";
import { monumentHurryWork, pyramidProgressBand } from "./pyramidProgress.js";

/** Flood quality range (percent), as the host clamps it. */
const FLOOD_QUALITY_MIN = 0;
const FLOOD_QUALITY_MAX = 100;

/**
 * Changes the next flood quality by a delta and clamps it to the flood quality range.
 * @param {Object} state city state with flood.settings
 * @param {number} delta quality points to add (negative lowers the quality)
 * @returns {number} the next flood quality after the change, 0 when there are no flood settings
 */
export function floodQualityAdd(state, delta) {
  const settings = floodSettingsOf(state);
  if (!settings) return 0;
  const value = settings.nextQuality + delta;
  settings.nextQuality = Math.min(FLOOD_QUALITY_MAX, Math.max(FLOOD_QUALITY_MIN, value));
  return settings.nextQuality;
}

/**
 * Counts the storage yards of the city, both kinds, from the building counts (native buildingCountTotal).
 * @param {Object} state city state with totalBuildings
 * @returns {number} the number of storage yards
 */
export function storageYardCount(state) {
  const totals = state.totalBuildings ?? [];
  return (totals[BuildingType.StorageYardUp] ?? 0) + (totals[BuildingType.StorageYard] ?? 0);
}

/**
 * Sets a god counter of the city record (the native assignments of GodDispatch.c store the value itself).
 * @param {Object} state city state with city
 * @param {string} field city field name
 * @param {number} value value to store
 * @returns {number} the value stored
 */
function setCityField(state, field, value) {
  state.city[field] = value;
  return value;
}

/**
 * Creates the god effect table for a city state (state.godEffects). The curses and blessings of the gods are
 * ported here: the flood and storage effects, the Osiris, Ra and Seth counters, and the curses of
 * godCurses.js, the Bast blessing of godBlessings.js, the celebrants and the pyramid progress band and monument hurry
 * of pyramidProgress.js, and the Ptah minor blessing of godBlessings.js.
 * @returns {Object} the effect table read by gods.js
 */
export function createGodEffects() {
  return {
    floodQualityAdd,
    storageYardCount,
    osirisDoubleFarmYield: (state, value) => { state.city.osirisDoubleFarmYield = value; return value; },
    osirisFloodDestroysFarms: (state, value) => setCityField(state, "osirisFloodDestroysFarms", value),
    raExportsBonusMonths: (state, months) => setCityField(state, "raExportsBonusMonths", months),
    raTradeBonusMonths: (state, months) => setCityField(state, "raTradeBonusMonths", months),
    raTradePenaltyMonths: (state, months) => setCityField(state, "raTradePenaltyMonths", months),
    raTradeMinorPenaltyMonths: (state, months) => setCityField(state, "raTradeMinorPenaltyMonths", months),
    raNoTradeMonths: (state, months) => setCityField(state, "raNoTradeMonths", months),
    enemiesToLeave: (state, count) => setCityField(state, "enemiesToLeave", count),
    forceRequestResolution: (state, count) => setCityField(state, "forceRequestResolution", count),
    cityLocustsStart,
    adjustHouseSentiment,
    sethDestroyStrongestFort,
    sethStorageCurse,
    ptahMajorCurse,
    ptahMinorCurse,
    destroyBestHouses,
    hailstorm,
    frogPlague,
    sinkAllShips,
    cityStartPlague,
    bastMajorBlessing,
    ptahMinorBlessing,
    spawnCelebrants,
    pyramidProgressBand,
    monumentHurryWork: (state, months) => monumentHurryWork(state, months, pyramidReadyForCompletion),
  };
}
