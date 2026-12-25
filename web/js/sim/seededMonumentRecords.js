/**
 * Part records of the monuments Abu Simbel (16 parts), Caesareum (9), library (25) and lighthouse (2): the contiguous building records
 * of one placed monument, one per part. Part 0 is the root; each record stores the map tile of its part's top-left
 * corner, its size and its part index in subtype; the placement allocates the records and chains them (construction.js
 * createMonumentParts), as it does for the mausoleum (mausoleumRecords.js). The part tables come from projectionRecords.js
 * (monumentPartTable).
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
 * Writes the part fields of one record of a placed seeded monument (native PlaceParts and LighthouseConstructLive): the
 * part takes its anchor tile (top-left tile of its footprint), its size, its part index and its starting monument fields.
 * @param {Object} state city state with buildings and gridStart
 * @param {number} buildingType BuildingType value: Abu Simbel, Caesareum, library or lighthouse
 * @param {number} id record id of the part
 * @param {number} k part index, 0 for the root
 * @param {{size: number, tiles: Array<{x: number, y: number}>}} part part footprint from monumentFootprint
 * @param {number} player owning city id
 * @returns {void}
 */
export function writeSeededMonumentPart(state, buildingType, id, k, part, player) {
  const corner = part.tiles[0];
  const tile = mapTileOfGrid(corner.x, corner.y, state.gridStart);
  Object.assign(state.buildings[id], {
    state: BuildingState.Created,
    player,
    size: part.size,
    houseSize: 0,
    x: tile.x,
    y: tile.y,
    gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart),
    buildingType,
    subtype: k,
    housePopulation: 0,
    ...startingFields(buildingType, k),
  });
}
