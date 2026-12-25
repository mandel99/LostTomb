/**
 * Sun temple part records: the 100 linked building records of one placed sun temple (native SunTempleConstructLive: part 0
 * is the root, parts 1 to 99 follow in record order and are chained through prevPartBuildingId and nextPartBuildingId).
 * Each record stores the map tile of its part, its size, its part index in subtype and a cleared stage and worker claim.
 * Placement (construction.js createMonumentParts) allocates the records, chains them and writes the part fields here;
 * demolition walks the same chain.
 * The monument slot (native sunTempleVariant, ConstructionMonumentRegister) picks the picture library of the temple.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";

/**
 * Writes the part fields of one record of a placed sun temple: the part takes its anchor tile (the top-left tile of its
 * footprint), its size and its part index, with stage 0 and no worker claim (native ClearProgress).
 * @param {Object} state city state with buildings and gridStart
 * @param {number} id record id of the part
 * @param {number} k part index, 0 for the root
 * @param {{size: number, tiles: Array<{x: number, y: number}>}} part part footprint from monumentFootprint
 * @param {number} player owning city id
 * @returns {void}
 */
export function writeSunTemplePart(state, id, k, part, player) {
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
    buildingType: BuildingType.SunTemple,
    subtype: k,
    monumentStage: 0,
    monumentIsRoot: k === 0 ? 1 : 0,
    monumentWorkerId: 0,
    complexProgressFlags: 0,
    housePopulation: 0,
  });
}
