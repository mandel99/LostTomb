/**
 * The id list the water access pass, the meeting place search and the laborer's work search share: one native list of
 * 500 16-bit building ids, saved in the wellList chunk. Each user counts from zero and writes its ids from the first
 * entry on; none of them clears the rest, so the saved bytes hold what the last users left behind. No user reads an
 * entry it did not write itself, so the list only matters for the saved file.
 * Original owners: game/building/Lifecycle.c (CityUpdateWaterAccess), game/population/NativeSettlements.c
 * (NativeSettlementsBuild) and game/walker/LaborerWorkLive.c (CollectFarms, CollectMonuments).
 */

/** Entries of the shared id list. */
export const SHARED_ID_ENTRIES = 500;

/**
 * Writes one building id into the shared id list. The users keep their count below the entry count, as the native ones do.
 * @param {Object} state city state; state.sharedIds holds the entries written since the city was loaded
 * @param {number} index entry index, 0 to 499
 * @param {number} id building id
 * @returns {void}
 */
export function writeSharedId(state, index, id) {
  (state.sharedIds ??= [])[index] = id;
}
