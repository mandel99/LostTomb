/**
 * Host effects of the gods (state.godEffects, read by gods.js through its effect helper): the flood quality change
 * of the Osiris blessings and curses, and the storage yard count of the Seth curse. Other effects of
 * game/religion/GodCurses.c and GodEffects.c (plagues, hailstorms, ships, trade months, pyramid progress) are not
 * ported yet, so they are left undefined and gods.js treats them as no-ops.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";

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
  const settings = state.flood?.settings;
  if (!settings) return 0;
  const value = settings.nextQuality + delta;
  settings.nextQuality = Math.min(FLOOD_QUALITY_MAX, Math.max(FLOOD_QUALITY_MIN, value));
  return settings.nextQuality;
}

/**
 * Counts the storage yards in use (the storage yards that a storage curse can fill or leave empty).
 * @param {Object} state city state with buildings
 * @returns {number} the number of storage yards in use
 */
export function storageYardCount(state) {
  let count = 0;
  for (const b of state.buildings ?? []) {
    if (b && b.state === BuildingState.InUse && b.buildingType === BuildingType.StorageYard) count += 1;
  }
  return count;
}

/**
 * Creates the god effect table for a city state (state.godEffects). Only the effects listed here change state.
 * @returns {{floodQualityAdd: Function, storageYardCount: Function}} the effect table read by gods.js
 */
export function createGodEffects() {
  return { floodQualityAdd, storageYardCount };
}
