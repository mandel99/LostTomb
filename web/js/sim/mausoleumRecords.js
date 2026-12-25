/**
 * Mausoleum part records: the 116 linked building records of one placed mausoleum (native mausoleum parts, one record
 * per part: part 0 is the root, parts 1 to 115 follow it in record order and are chained through
 * prevPartBuildingId and nextPartBuildingId, as the pyramid parts are). Each record stores the map tile of its part's
 * top-left corner and its part index in subtype. Placement (construction.js createMonumentParts) allocates the records,
 * chains them and writes the part fields here; demolition walks the same chain (construction.js markPartChain).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";

/**
 * Writes the part fields of one record of a placed mausoleum (native InitPart of MausoleumPlace): the part takes its
 * anchor tile (the top-left tile of its footprint), its size, its part index, the placement anchor and the orientation.
 * @param {Object} state city state with buildings and gridStart
 * @param {number} id record id of the part
 * @param {number} k part index, 0 for the root
 * @param {{size: number, tiles: Array<{x: number, y: number}>}} part part footprint from monumentFootprint
 * @param {number} player owning city id
 * @param {number} [orientation=0] placement orientation of the mausoleum (native mausoleumOrientation, 0 to 6)
 * @param {{x: number, y: number}} [origin] map tile of the placement anchor (native originX and originY), from which a view
 *   turn places the parts again
 * @returns {void}
 */
export function writeMausoleumPart(state, id, k, part, player, orientation = 0, origin = { x: 0, y: 0 }) {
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
    housePopulation: 0,
  });
}
