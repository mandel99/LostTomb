/**
 * The complex temple branch of the pyramid builders: the job look for a missing temple piece and the temple work step.
 * Original owners: game/monuments/PyramidAssignWorker.c (the mode 1 branch after the block frontier loop),
 * game/monuments/TempleWorkerLive.c (PyramidTempleWorkerLive), game/map/PyramidSurface.c (PyramidMapSegmentUpdate mode 3),
 * game/monuments/PyramidConstruction.c (PlaceComplexTemple, the speedup branch with no frontier left).
 *
 * After a piece is stamped the channel images of the whole map are refreshed (MapRefreshChannelRegion). Not ported (no web
 * owner): the segment redraw of PyramidMapSegmentUpdate at the temple cell (mode 3, only a search), the building-orientation draw anchor of
 * MapPlaceSurfaceSquare (the corner is the bottom-left tile as in construction.js) and the water footprint stamp of the
 * valley temple (MapBuildingTilesAddWaterSize2): the valley temple is stamped as a plain 2x2 building.
 */
import { MAP_SIDE, gridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { mapGridGeometry } from "./mapGeometry.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { buildCitizenRouting, buildNoncitizenRouting, refreshCitizenRouting } from "./routingGrids.js";
import { buildingImage } from "./buildingImages.js";
import { refreshChannelRegion } from "./imageRefresh.js";
import { BuildingType } from "./buildMenu.js";
import { pyramidHasComplexTemple, segmentMissingTile, SegmentPieceKind } from "./pyramidPlacement.js";
import { PYRAMID_COMPLEX_TEMPLE_OFFSETS } from "./pyramidPlacementData.js";
import {
  DRAW_TILE_FLAG, FOOTPRINT_KEPT_BITS, TERRAIN_KEPT_ON_BUILD, TERRAIN_BUILDING,
} from "./construction.js";

/** Ticks a builder waits at the missing piece before it places the building (native 200). */
const TEMPLE_WORK_TICKS = 200;
/** Side of every complex temple piece in tiles (native size argument of the add-to-map calls). */
const PIECE_SIZE = 2;
/** Records a builder search scans for another builder on the same piece (native id < 2000). */
const WALKER_SCAN_LIMIT = 2000;
/** Pieces of the complex temple by the search kind (native building types 218 to 220). */
const PIECE_BUILDING_TYPE = Object.freeze({
  [SegmentPieceKind.mortuaryTemple]: BuildingType.MortuaryTemple,
  [SegmentPieceKind.causeway]: BuildingType.Causeway,
  [SegmentPieceKind.valleyTemple]: BuildingType.ValleyTemple,
});

/**
 * Searches the segment of a pyramid for its first missing temple piece (native PyramidMapSegmentUpdate mode 3 from the
 * variant's complex temple offset).
 * @param {Object} state city state with grids
 * @param {Object} root pyramid root record (gridOffset)
 * @returns {{tile: number, kind: number}} linear tile and piece kind, tile 0 when nothing is missing or no temple exists
 */
export function pyramidMissingTemplePiece(state, root) {
  const style = state.pyramidStyle ?? 0;
  const variant = root.pyramidSizeVariant;
  if (!pyramidHasComplexTemple(style, variant)) return { tile: 0, kind: 0 };
  const relative = PYRAMID_COMPLEX_TEMPLE_OFFSETS[variant] + root.gridOffset;
  return segmentMissingTile(state.grids, relative % MAP_SIDE, Math.trunc(relative / MAP_SIDE), mapGridGeometry(state.mapWidth, state.mapHeight));
}

/**
 * The temple job of the stone mason's finder (native PyramidAssignWorker, mode 1 branch): a pyramid still in its levelling
 * or block phase with a missing temple piece that no other worker of the type already claims becomes the walker's target.
 * @param {Object} state city state with buildings, walkers, grids and gridStart
 * @param {Object} walker builder record (destination and entertainmentBuildingId are set)
 * @param {number} rootId pyramid root record id
 * @returns {number} the root id when the walker was given the piece, otherwise 0
 */
export function claimMissingTemplePiece(state, walker, rootId) {
  const root = state.buildings[rootId];
  if (root.pyramidWorkPhase > 1) return 0;
  const { tile } = pyramidMissingTemplePiece(state, root);
  if (!tile) return 0;
  const limit = Math.min(WALKER_SCAN_LIMIT, state.walkers.length);
  for (let id = 1; id < limit; id += 1) {
    const other = state.walkers[id];
    if (id !== walker.id && other && other.state && other.type === walker.type
      && other.destinationGridOffset === tile && other.entertainmentBuildingId === rootId) return 0;
  }
  const destination = mapTileOfGrid(tile % MAP_SIDE, Math.trunc(tile / MAP_SIDE), state.gridStart);
  walker.destinationX = destination.x;
  walker.destinationY = destination.y;
  walker.destinationGridOffset = tile;
  walker.roamLength = 0;
  walker.entertainmentBuildingId = rootId;
  return rootId;
}

/**
 * Stamps a complex temple piece on the map (native BuildingConstructionAddToMap for the mortuary temple, the causeway and
 * the valley temple: a 2x2 building square with the kind's image).
 * @param {Object} state city state with grids, lifecycleContext and cityOrientation
 * @param {number} id building record id
 * @param {number} gridX grid column of the piece's first tile
 * @param {number} gridY grid row of the piece's first tile
 * @param {number} kind BuildingType of the piece
 * @returns {void}
 */
function stampTemplePiece(state, id, gridX, gridY, kind) {
  const grids = state.grids;
  const image = buildingImage(state.lifecycleContext ?? null, kind, { orientation: state.cityOrientation ?? 0 });
  const corner = gridIndex(gridX, gridY + PIECE_SIZE - 1);
  for (let row = 0; row < PIECE_SIZE; row += 1) {
    for (let col = 0; col < PIECE_SIZE; col += 1) {
      const index = gridIndex(gridX + col, gridY + row);
      grids.terrain[index] = ((grids.terrain[index] & TERRAIN_KEPT_ON_BUILD) | TERRAIN_BUILDING) >>> 0;
      grids.buildingIds[index] = id;
      grids.footprints[index] = (grids.footprints[index] & FOOTPRINT_KEPT_BITS) | (PIECE_SIZE - 1);
      grids.images[index] = image;
      grids.edges[index] = index === corner ? DRAW_TILE_FLAG : 0;
    }
  }
}

/**
 * The temple work step of a pyramid builder (native PyramidTempleWorkerLive): at the missing piece the builder waits
 * TEMPLE_WORK_TICKS ticks and then places the building; when the pyramid has no complex temple, or the piece the walker
 * stands on is no longer the first missing one, the walker takes its next action at once.
 * @param {Object} state city state with buildings, walkers, grids, gridStart and currentCity
 * @param {number} buildingId pyramid root record id
 * @param {Object} walker builder record
 * @param {number} next action state the walker takes when the step ends
 * @returns {void}
 */
export function pyramidTempleWork(state, buildingId, walker, next) {
  const root = state.buildings[buildingId];
  if (!root || !pyramidHasComplexTemple(state.pyramidStyle ?? 0, root.pyramidSizeVariant)) {
    walker.actionState = next;
    return;
  }
  const { tile, kind } = pyramidMissingTemplePiece(state, root);
  if (!tile || tile !== walker.destinationGridOffset) {
    walker.actionState = next;
    return;
  }
  walker.waitTicks = (walker.waitTicks + 1) & 65535;
  if (walker.waitTicks < TEMPLE_WORK_TICKS) return;
  const gridX = tile % MAP_SIDE;
  const gridY = Math.trunc(tile / MAP_SIDE);
  const at = mapTileOfGrid(gridX, gridY, state.gridStart);
  const type = PIECE_BUILDING_TYPE[kind];
  const id = allocateBuildingRecord(state, state.currentCity ?? 0, type, at.x, at.y, 0, 0, null, state.grids);
  if (id === 0) return;
  stampTemplePiece(state, id, gridX, gridY, type);
  refreshAllChannels(state);
  const piece = state.buildings[id];
  refreshCitizenRouting(state, piece.x - piece.size, piece.y - piece.size, piece.x + piece.size, piece.y + piece.size, 1);
  walker.actionState = next;
}

/**
 * Refreshes the channel images of the whole map (native MapRefreshChannelRegion over the map, after a temple piece).
 * @param {Object} state city state with grids, mapWidth and mapHeight
 * @returns {void}
 */
function refreshAllChannels(state) {
  refreshChannelRegion(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1);
}

/**
 * Places the first missing complex temple piece of a pyramid at once (native PlaceComplexTemple of the speedup tick,
 * called when no part has block work left): the piece is allocated and stamped, and both routing grids are rebuilt.
 * @param {Object} state city state with buildings, grids, gridStart and currentCity
 * @param {Object} root pyramid root record
 * @returns {void}
 */
export function placeComplexTemple(state, root) {
  if (!pyramidHasComplexTemple(state.pyramidStyle ?? 0, root.pyramidSizeVariant)) return;
  const { tile, kind } = pyramidMissingTemplePiece(state, root);
  if (!tile) return;
  const gridX = tile % MAP_SIDE;
  const gridY = Math.trunc(tile / MAP_SIDE);
  const at = mapTileOfGrid(gridX, gridY, state.gridStart);
  const type = PIECE_BUILDING_TYPE[kind];
  const id = allocateBuildingRecord(state, state.currentCity ?? 0, type, at.x, at.y, 0, 0, null, state.grids);
  if (id === 0) return;
  stampTemplePiece(state, id, gridX, gridY, type);
  refreshAllChannels(state);
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
}
