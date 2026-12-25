/**
 * The large building list of the city: one list of 4000 16-bit building ids with a count, which the original shares
 * between the house list of the population steps (HousePopulationRebuildList, also run by the frog plague) and the lift
 * list of the water lift step (WaterLiftPropagationRebuild). The migration steps read whatever the last rebuild left.
 * The ids are saved with the game in the waterLiftList chunk. The count is a cell of the running program that no saved
 * game holds: a load brings the ids of the file and leaves the count as it was, which is none in a program that has run
 * no city yet and the count of the last rebuild otherwise. So a game loaded between the house rebuild of a day and the
 * steps that read the list finds no houses on that day, as in the original.
 * Original owners: game/building/TypeQueries.c (HousePopulationRebuildList), game/population/Migration.c (the readers),
 * game/religion/GodCurses.c (FrogPlague), game/map/WaterLiftPropagation.c (WaterLiftPropagationRebuild).
 * Inputs: state.buildingListIds (the ids, from the saved chunk) and state.buildingListCells (the count cell, which the
 * host shares between the cities of one run of the page).
 */

/** Entries of the list. */
export const BUILDING_LIST_ENTRIES = 4000;

/**
 * The ids of the list: those of the loaded file, or zeros for a state made without one.
 * @param {Object} state city state
 * @returns {Int16Array} the 4000 entries
 */
function idsOf(state) {
  return (state.buildingListIds ??= new Int16Array(BUILDING_LIST_ENTRIES));
}

/**
 * The count cell of the list. A state the host gave no cell gets its own, empty like that of a program that has run no
 * city.
 * @param {Object} state city state
 * @returns {{count: number}} the cell
 */
function cellsOf(state) {
  return (state.buildingListCells ??= { count: 0 });
}

/**
 * Reads the list chunk of a saved game into the ids of a new city state.
 * @param {?Uint8Array} bytes bytes of the waterLiftList chunk, or nothing when the file has none
 * @returns {Int16Array} the 4000 entries
 */
export function decodeBuildingList(bytes) {
  const ids = new Int16Array(BUILDING_LIST_ENTRIES);
  if (!bytes) return ids;
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const entries = Math.min(BUILDING_LIST_ENTRIES, bytes.byteLength >> 1);
  for (let index = 0; index < entries; index += 1) ids[index] = view.getInt16(index * 2, true);
  return ids;
}

/**
 * Writes the ids of the list into the bytes of its saved chunk.
 * @param {Object} state city state
 * @param {Uint8Array} bytes chunk bytes (changed in place)
 * @returns {Uint8Array} the bytes
 */
export function encodeBuildingList(state, bytes) {
  const ids = idsOf(state);
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const entries = Math.min(BUILDING_LIST_ENTRIES, bytes.byteLength >> 1);
  for (let index = 0; index < entries; index += 1) view.setInt16(index * 2, ids[index], true);
  return bytes;
}

/**
 * The ids the list holds now: the entries below the count of the last rebuild.
 * @param {Object} state city state
 * @returns {Int16Array} the listed building ids
 */
export function listedBuildingIds(state) {
  return idsOf(state).subarray(0, cellsOf(state).count);
}

/**
 * Lists buildings from the first entry on and sets the count (the house rebuild and the listing loop of the lift
 * rebuild). The entries after the last listed one keep their values.
 * @param {Object} state city state
 * @param {number[]} buildingIds building ids in record order
 * @returns {Int16Array} the listed building ids
 */
export function listBuildings(state, buildingIds) {
  const ids = idsOf(state);
  ids.set(buildingIds);
  cellsOf(state).count = buildingIds.length;
  return ids.subarray(0, buildingIds.length);
}

/**
 * Clears every entry and the count (the start of WaterLiftPropagationRebuild).
 * @param {Object} state city state
 * @returns {void}
 */
export function clearBuildingList(state) {
  idsOf(state).fill(0);
  cellsOf(state).count = 0;
}
