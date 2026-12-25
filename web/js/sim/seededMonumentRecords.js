/**
 * Part records of the monuments Abu Simbel (16 parts), Caesareum (9), library (25) and lighthouse (2): the contiguous building records
 * of one placed monument, one per part. Part 0 is the root; each record stores the map tile of its part's top-left
 * corner, its size, its part index in subtype and its chain links (prevPartBuildingId and nextPartBuildingId), as the
 * mausoleum part records do (mausoleumRecords.js). The part tables come from projectionRecords.js (monumentPartTable).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";

/** Part count of each seeded monument (native AbuSimbelPartCount in the seeds of ObjectConstruct, and Caesareum 9). */
export const SEEDED_MONUMENT_PART_COUNT = Object.freeze({
  [BuildingType.AbuSimbel]: 16,
  [BuildingType.Caesareum]: 9,
  [BuildingType.AlexandriaLibrary]: 25,
  [BuildingType.Lighthouse]: 2,
});

/**
 * Starting monument fields of a part (native PlaceParts InitMonumentFields and the abuSimbel built-part clear, and the
 * lighthouse ClearProgress): the library starts every part at stage 1 and the library and Caesareum mark every part as a
 * monument root; the lighthouse marks only its first part. Not stored: the monument slot of the registry.
 * @param {number} buildingType BuildingType value
 * @param {number} k part index
 * @returns {Object} the fields to write
 */
function startingFields(buildingType, k) {
  if (buildingType === BuildingType.AbuSimbel) {
    return { monumentStage: 0, monumentWorkerId: 0, abuSimbelStage: 0, abuSimbelBuiltParts: new Array(12).fill(false) };
  }
  if (buildingType === BuildingType.AlexandriaLibrary) return { monumentStage: 1, monumentWorkerId: 0, monumentIsRoot: 1 };
  if (buildingType === BuildingType.Lighthouse) {
    return { monumentStage: 0, monumentWorkerId: 0, monumentIsRoot: k === 0 ? 1 : 0, complexProgressFlags: 0 };
  }
  return { monumentStage: 0, monumentWorkerId: 0, monumentIsRoot: 1, complexProgressFlags: 0 };
}

/**
 * Chooses the record ids of a seeded monument: part k takes the record after the root (native contiguous part run).
 * @param {{buildings: Array<{id?: number, state: number}>}} state city state with the building records
 * @param {number} rootId record id of part 0
 * @param {number} buildingType BuildingType value, AbuSimbel or Caesareum
 * @returns {number[] | null} the record ids in part order, or null when the run is not free or the type is unknown
 */
export function seededMonumentRecordIds(state, rootId, buildingType) {
  const count = SEEDED_MONUMENT_PART_COUNT[buildingType];
  if (count === undefined) return null;
  /* The root is the record the allocator just took (state created); the run after it must be free. */
  const ids = [rootId];
  for (let k = 1; k < count; k++) {
    const id = rootId + k;
    if (state.buildings[id]?.state !== BuildingState.Unused) return null;
    ids.push(id);
  }
  return ids;
}

/**
 * Writes the part records of a placed seeded monument: each part takes its anchor tile (top-left tile of its
 * footprint), its size, its chain links and its part index.
 * @param {Object} state city state with buildings and gridStart
 * @param {number} buildingType BuildingType value, AbuSimbel or Caesareum
 * @param {number[]} ids record ids from seededMonumentRecordIds, part order
 * @param {Array<{size: number, tiles: Array<{x: number, y: number}>}>} parts part footprints from monumentFootprint
 * @param {number} player owning city id
 * @returns {void}
 */
export function writeSeededMonumentRecords(state, buildingType, ids, parts, player) {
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
      buildingType,
      subtype: k,
      prevPartBuildingId: k === 0 ? 0 : ids[k - 1],
      nextPartBuildingId: k + 1 < ids.length ? ids[k + 1] : 0,
      housePopulation: 0,
      ...startingFields(buildingType, k),
    });
  });
}
