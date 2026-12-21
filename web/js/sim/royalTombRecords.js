/**
 * Royal tomb part records: the contiguous building records of one placed tomb (small 167, medium 158, large 437,
 * grand 513 parts), one per part. Part 0 is the main part; each record stores its map tile, its size, its part index
 * in subtype, its chamber kind, the progress and remaining work of its stages, and the six neighbour offsets that the
 * stage advance opens (royalTombStage in royalTombProgress.js). Parts are placed as the native constructors do, with
 * the tomb's own part geometry; the geometry itself is not in the source, so the caller supplies the part footprints.
 */
import { BuildingState } from "./cityState.js";
import { ROYAL_TOMB_PART_COUNTS, RoyalTombStage, TOMB_CHAMBER_GROUND } from "./royalTombProgress.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";

/** Neighbour offset of a part that opens no neighbour (native offsets are -1 when unused). */
const NO_NEIGHBOUR = -1;

/**
 * Chooses the record ids of a royal tomb: part k takes the record after the root, the native contiguous part run.
 * @param {{buildings: Array<{id?: number, state: number}>}} state city state with the building records
 * @param {number} rootId record id of part 0
 * @param {number} partCount number of parts (ROYAL_TOMB_PART_COUNTS of the tomb type)
 * @returns {number[] | null} the record ids, or null when the run is not free
 */
export function royalTombRecordIds(state, rootId, partCount) {
  /* The root is the record the allocator just took (state created); the run after it must be free. */
  const ids = [rootId];
  for (let k = 1; k < partCount; k++) {
    const id = rootId + k;
    if (state.buildings[id]?.state !== BuildingState.Unused) return null;
    ids.push(id);
  }
  return ids;
}

/**
 * Writes the part records of a placed royal tomb. Each part takes its anchor tile (top-left tile of its footprint),
 * its size, its chamber kind and its neighbour offsets; progress starts at the first stage with all work to do.
 * @param {Object} state city state with buildings and gridStart
 * @param {number} buildingType BuildingType value of the tomb size (one of the four royal tombs)
 * @param {number[]} ids record ids from royalTombRecordIds, part order
 * @param {Array<{size: number, tiles: Array<{x: number, y: number}>, chamberKind?: number, neighbours?: number[],
 *   remainingWork?: number[]}>} parts part footprints from monumentFootprint, with the per-part tomb data
 * @param {number} player owning city id
 * @returns {void}
 */
export function writeRoyalTombRecords(state, buildingType, ids, parts, player) {
  ids.forEach((id, k) => {
    const record = state.buildings[id];
    const part = parts[k];
    const corner = part.tiles[0];
    const tile = mapTileOfGrid(corner.x, corner.y, state.gridStart);
    Object.assign(record, {
      state: BuildingState.InUse,
      player,
      size: part.size,
      houseSize: 0,
      x: tile.x,
      y: tile.y,
      gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart),
      buildingType,
      subtype: k,
      royalTombChamberKind: part.chamberKind ?? TOMB_CHAMBER_GROUND,
      royalTombProgress: 0,
      royalTombNeighbourOffsets: part.neighbours ?? Array(RoyalTombStage.neighbours).fill(NO_NEIGHBOUR),
      royalTombRemainingWork: part.remainingWork ?? [0, 0, 0],
      housePopulation: 0,
    });
  });
}

/**
 * Returns the part count of a royal tomb size class (native SmallTombParts and the other size classes).
 * @param {number} type BuildingType value
 * @returns {number} the part count, or 0 when the type is not a royal tomb
 */
export function royalTombPartTotal(type) {
  return ROYAL_TOMB_PART_COUNTS[type] ?? 0;
}
