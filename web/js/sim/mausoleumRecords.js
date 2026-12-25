/**
 * Mausoleum part records: the 116 linked building records of one placed mausoleum (native mausoleum parts, one record
 * per part: part 0 is the root, parts 1 to 115 follow it in record order and are chained through
 * prevPartBuildingId and nextPartBuildingId, as the pyramid parts are). Each record stores the map tile of its part's
 * top-left corner and its part index in subtype. Placement (construction.js) takes the run of records and writes them
 * here; demolition walks the same chain (construction.js markPartChain).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { MAUSOLEUM_PART_COUNT } from "./mausoleumParts.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";

/**
 * Chooses the record ids of the mausoleum parts: part k takes the record after the root (native contiguous part run).
 * @param {{buildings: Array<{id?: number, state: number}>}} state city state with the building records
 * @param {number} rootId record id of part 0
 * @returns {number[] | null} the 116 ids, or null when the run is not free
 */
export function mausoleumRecordIds(state, rootId) {
  /* The root is the record the allocator just took (state created); the run after it must be free. */
  const ids = [rootId];
  for (let k = 1; k < MAUSOLEUM_PART_COUNT; k++) {
    const id = rootId + k;
    if (state.buildings[id]?.state !== BuildingState.Unused) return null;
    ids.push(id);
  }
  return ids;
}

/**
 * Writes the part records of a placed mausoleum: each part takes its anchor tile (the top-left tile of its footprint),
 * its size, its chain links and its part index. The root keeps the owner and the building type set by placement.
 * @param {Object} state city state with buildings and gridStart
 * @param {number[]} ids record ids from mausoleumRecordIds, part order
 * @param {Array<{size: number, tiles: Array<{x: number, y: number}>}>} parts part footprints from monumentFootprint
 * @param {number} player owning city id
 * @param {number} [orientation=0] placement orientation of the mausoleum (native mausoleumOrientation, 0 to 6)
 * @param {{x: number, y: number}} [origin] map tile of the placement anchor (native originX and originY), from which a view
 *   turn places the parts again
 * @returns {void}
 */
export function writeMausoleumRecords(state, ids, parts, player, orientation = 0, origin = { x: 0, y: 0 }) {
  ids.forEach((id, k) => {
    const record = state.buildings[id];
    const corner = parts[k].tiles[0];
    const tile = mapTileOfGrid(corner.x, corner.y, state.gridStart);
    Object.assign(record, {
      state: BuildingState.Created,
      player,
      size: parts[k].size,
      houseSize: 0,
      x: tile.x,
      y: tile.y,
      gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart),
      buildingType: BuildingType.Mausoleum,
      mausoleumOrientation: orientation,
      subtype: k,
      // Native InitPart: no stage, no worker, the root flag and the anchor.
      monumentStage: 0,
      monumentIsRoot: k === 0 ? 1 : 0,
      monumentWorkerId: 0,
      complexProgressFlags: 0,
      originX: origin.x,
      originY: origin.y,
      prevPartBuildingId: k === 0 ? 0 : ids[k - 1],
      nextPartBuildingId: k + 1 < ids.length ? ids[k + 1] : 0,
      housePopulation: 0,
    });
  });
}
