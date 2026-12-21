/**
 * Sun temple part records: the 100 linked building records of one placed sun temple (native SunTempleConstructLive: part 0
 * is the root, parts 1 to 99 follow in record order and are chained through prevPartBuildingId and nextPartBuildingId).
 * Each record stores the map tile of its part, its size, its part index in subtype and a cleared stage and worker claim.
 * Placement (construction.js) takes the run of records and writes them here; demolition walks the same chain.
 * Not stored: the monument slot of the registry (native sunTempleVariant, ConstructionMonumentRegister) and the root flag
 * word the native commit sets (royalTombProgress of the root), which no ported reader uses.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";

/** Number of part records of a sun temple (native contiguous run of the commit). */
export const SUN_TEMPLE_PART_TOTAL = SUN_TEMPLE_PARTS.length;

/**
 * Chooses the record ids of the sun temple parts: the root is the record the allocator just took, and part k takes the record
 * k after it (native contiguous part run), which must be free.
 * @param {{buildings: Array<{id?: number, state: number}>}} state city state with the building records
 * @param {number} rootId record id of part 0
 * @returns {number[] | null} the 100 ids in part order, or null when the run is not free
 */
export function sunTempleRecordIds(state, rootId) {
  const ids = [rootId];
  for (let k = 1; k < SUN_TEMPLE_PART_TOTAL; k++) {
    const id = rootId + k;
    if (state.buildings[id]?.state !== BuildingState.Unused) return null;
    ids.push(id);
  }
  return ids;
}

/**
 * Writes the part records of a placed sun temple: each part takes its anchor tile (the top-left tile of its footprint),
 * its size, its chain links and its part index, with stage 0 and no worker claim (native ClearProgress).
 * @param {Object} state city state with buildings and gridStart
 * @param {number[]} ids record ids from sunTempleRecordIds, part order
 * @param {Array<{size: number, tiles: Array<{x: number, y: number}>}>} parts part footprints from monumentFootprint
 * @param {number} player owning city id
 * @returns {void}
 */
export function writeSunTempleRecords(state, ids, parts, player) {
  ids.forEach((id, k) => {
    const record = state.buildings[id];
    const corner = parts[k].tiles[0];
    const tile = mapTileOfGrid(corner.x, corner.y, state.gridStart);
    Object.assign(record, {
      state: BuildingState.InUse,
      player,
      size: parts[k].size,
      houseSize: 0,
      x: tile.x,
      y: tile.y,
      gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart),
      buildingType: BuildingType.SunTemple,
      subtype: k,
      monumentStage: 0,
      monumentWorkerId: 0,
      complexProgressFlags: 0,
      prevPartBuildingId: k === 0 ? 0 : ids[k - 1],
      nextPartBuildingId: k + 1 < ids.length ? ids[k + 1] : 0,
      housePopulation: 0,
    });
  });
}
