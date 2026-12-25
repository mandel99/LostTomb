/**
 * Parts of the clear land tool that act beyond one building: the confirmation scan of a demolition rectangle (native
 * ConstructionRequestDemolition, game/building/Demolition.c), the bridge removal and occupant count (MapBridgeMarkOrRemove
 * and MapBridgeCountOccupants, game/map/BridgeRemoval.c) and the pyramid side effects of a confirmed pyramid demolition
 * (PyramidClearComplexTemple and PyramidUpdateAuxiliaryReservation, game/monuments/PyramidDemolition.c, with the clear mode
 * of PyramidMapSegmentUpdate, game/map/PyramidSurface.c). The bridge pieces are grids.tileDirection and the walkers on a
 * tile are grids.walkerIds.
 */

import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { captureUndoBuilding, undoRecordOf } from "./undoArming.js";
import { pyramidHasComplexTemple, segmentUpdate, SegmentUpdateMode } from "./pyramidPlacement.js";
import { PYRAMID_COMPLEX_TEMPLE_OFFSETS } from "./pyramidPlacementData.js";
import { mapGridGeometry } from "./mapGeometry.js";
import { surfaceBoundsOf } from "./surfaceBounds.js";

/** Terrain bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Footprint byte bit of a bridge tile marked for removal (native propertyFlags 64). */
const BRIDGE_MARK = 64;
/** Neighbour steps scanned for the bridge direction: two north, two south, then two east and two west. */
const DIRECTION_STEPS = Object.freeze([-MAP_SIDE, -2 * MAP_SIDE, MAP_SIDE, 2 * MAP_SIDE, 1, 2, -1, -2]);
/** Pyramid style of the mastaba (PyramidStyleMastaba). */
const MASTABA_STYLE = 5;
/** Grid steps from a pyramid root to its entry tile by size variant (native pyramidAuxiliaryOffsets). */
const AUXILIARY_OFFSETS_REGULAR = Object.freeze([1368, 1822, 2276, 2730, 3184]);
const AUXILIARY_OFFSETS_MASTABA = Object.freeze([1366, 1822, 2276]);

/** Popup ids of the demolition questions (text group 5). */
export const DemolitionPopup = Object.freeze({ monument: 104, templeComplex: 106, fort: 16, bridge: 20 });

/** Monument types (native BuildingTypeIsMonument). */
const MONUMENT_TYPES = new Set([
  BuildingType.Pyramid, BuildingType.SmallObelisk, BuildingType.LargeObelisk, BuildingType.Sphinx, BuildingType.SunTemple,
  BuildingType.Mausoleum, BuildingType.AlexandriaLibrary, BuildingType.Caesareum, BuildingType.Lighthouse,
  BuildingType.SmallRoyalTomb, BuildingType.AbuSimbel, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb,
  BuildingType.GrandRoyalTomb,
]);
/** Temple complex types that ask before a demolition (native NeedsClassConfirmation). */
const COMPLEX_TYPES = new Set([
  BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
  BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast, BuildingType.SubmenuTempleComplexes,
  BuildingType.TempleComplexGod5, BuildingType.TempleComplexGod6, BuildingType.TempleComplexGod7,
  BuildingType.TempleComplexGod8, BuildingType.TempleComplexGod9,
]);

/**
 * Whether a building type is a monument (native BuildingTypeIsMonument).
 * @param {number} type BuildingType value
 * @returns {boolean} true for the monuments
 */
export function isMonumentType(type) {
  return MONUMENT_TYPES.has(type);
}

/**
 * Whether a building type is a temple complex that asks before a demolition (native NeedsClassConfirmation).
 * @param {number} type BuildingType value
 * @returns {boolean} true for the temple complexes
 */
export function needsComplexConfirmation(type) {
  return COMPLEX_TYPES.has(type);
}

/**
 * Whether a tile is a bridge tile (native BridgeCell): water with a bridge piece.
 * @param {Object} grids grid object with terrain and tileDirection
 * @param {number} cell grid index
 * @returns {boolean} true on a bridge tile
 */
function bridgeCell(grids, cell) {
  return ((grids.terrain[cell] ?? 0) & TERRAIN_WATER) !== 0 && (grids.tileDirection?.[cell] ?? 0) !== 0;
}

/**
 * Direction of the bridge through a tile (native BridgeDirection): a row step when more bridge tiles lie east and west
 * than north and south, else a column step.
 * @param {Object} grids grid object
 * @param {number} cell grid index
 * @returns {number} the grid step along the bridge
 */
function bridgeDirection(grids, cell) {
  let vertical = 0;
  let horizontal = 0;
  DIRECTION_STEPS.forEach((step, i) => {
    if (!bridgeCell(grids, cell + step)) return;
    if (i < 4) vertical++;
    else horizontal++;
  });
  return vertical >= horizontal ? MAP_SIDE : 1;
}

/**
 * First tile of the bridge through a tile (native BridgeBeginning).
 * @param {Object} grids grid object
 * @param {number} cell grid index
 * @param {number} step grid step along the bridge
 * @returns {number} the first bridge tile
 */
function bridgeBeginning(grids, cell, step) {
  while (bridgeCell(grids, cell - step)) cell -= step;
  return cell;
}

/**
 * Marks a bridge for removal or removes it (native MapBridgeMarkOrRemove): every tile of the bridge through the tile
 * takes the removal mark, or loses its piece and its road flag.
 * @param {Object} grids grid object with terrain, tileDirection and footprints
 * @param {number} cell grid index of a bridge tile
 * @param {boolean} mark true to mark only
 * @returns {void}
 */
export function bridgeMarkOrRemove(grids, cell, mark) {
  if (!bridgeCell(grids, cell)) return;
  const step = bridgeDirection(grids, cell);
  cell = bridgeBeginning(grids, cell, step);
  for (;;) {
    if (mark) grids.footprints[cell] |= BRIDGE_MARK;
    else {
      grids.tileDirection[cell] = 0;
      grids.terrain[cell] = (grids.terrain[cell] & ~TERRAIN_ROAD) >>> 0;
    }
    if (!bridgeCell(grids, cell + step)) break;
    cell += step;
  }
}

/**
 * Counts the tiles of the bridge through a tile that hold a walker, and clears their removal marks (native
 * MapBridgeCountOccupants).
 * @param {Object} grids grid object with terrain, tileDirection, footprints and walkerIds
 * @param {number} cell grid index
 * @returns {number} the occupied bridge tiles
 */
export function bridgeCountOccupants(grids, cell) {
  if (!bridgeCell(grids, cell)) return 0;
  const step = bridgeDirection(grids, cell);
  cell = bridgeBeginning(grids, cell, step);
  const walkers = grids.walkerIds ?? grids.loadWalkerIds;
  let count = 0;
  for (;;) {
    if ((walkers?.[cell] ?? 0) !== 0) count++;
    grids.footprints[cell] &= ~BRIDGE_MARK & 255;
    if (!bridgeCell(grids, cell + step)) break;
    cell += step;
  }
  return count;
}

/**
 * Puts the corners of a demolition rectangle in order and clips them to the map rectangle (the opening of native
 * ConstructionDemolish and ConstructionRequestDemolition).
 * @param {Object} grids city grids with the attached map bounds
 * @param {number} x1 first column in grid tiles
 * @param {number} y1 first row
 * @param {number} x2 second column
 * @param {number} y2 second row
 * @returns {{left: number, top: number, right: number, bottom: number}} the rectangle in grid tiles
 */
export function demolitionRect(grids, x1, y1, x2, y2) {
  const bounds = surfaceBoundsOf(grids);
  return {
    left: Math.max(bounds.left, Math.min(x1, x2)), top: Math.max(bounds.top, Math.min(y1, y2)),
    right: Math.min(bounds.right, Math.max(x1, x2)), bottom: Math.min(bounds.bottom, Math.max(y1, y2)),
  };
}

/**
 * Asks which question a demolition rectangle needs first (native ConstructionRequestDemolition): a monument, then a
 * temple complex, then a fort, then a bridge without a building on it. The corners are grid tiles.
 * @param {Object} grids grid object with buildingIds, terrain and tileDirection
 * @param {Object} state city state with buildings and gridStart
 * @param {number} x1 first column
 * @param {number} y1 first row
 * @param {number} x2 second column
 * @param {number} y2 second row
 * @returns {number} the DemolitionPopup id, or 0 when the demolition needs no question
 */
export function demolitionQuestion(grids, state, x1, y1, x2, y2) {
  const { left, top, right, bottom } = demolitionRect(grids, x1, y1, x2, y2);
  let sensitive = false;
  let classes = false;
  let pair = false;
  let line = false;
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) {
      const cell = gridIndex(x, y);
      const id = grids.buildingIds[cell];
      const type = state.buildings[id]?.buildingType ?? 0;
      if (id && (type === BuildingType.Fort || type === BuildingType.FortGround)) pair = true;
      if ((grids.tileDirection?.[cell] ?? 0) !== 0 && (grids.terrain[cell] & TERRAIN_WATER) !== 0 && !id) line = true;
      if (isMonumentType(type)) sensitive = true;
      if (needsComplexConfirmation(type)) classes = true;
    }
  }
  if (sensitive) return DemolitionPopup.monument;
  if (classes) return DemolitionPopup.templeComplex;
  if (pair) return DemolitionPopup.fort;
  if (line) return DemolitionPopup.bridge;
  return 0;
}

/**
 * Clears the complex temple strip of a pyramid on the given grids (native PyramidMapSegmentUpdate with its clear mode, from
 * the complex temple offset of the root): each block hands the building on its first tile to `onBuilding` or drops back to
 * plain ground.
 * @param {Object} state city state with buildings, pyramidStyle, mapWidth and mapHeight
 * @param {number} id pyramid part
 * @param {{terrain: Uint32Array, buildingIds: ArrayLike<number>}} grids grids to clear
 * @param {(buildingId: number) => void} onBuilding receives each building of the strip
 * @returns {{x: number, y: number, terminal: number} | null} the first tile and the grid index of the last block (0 when the
 *   strip does not reach the water), or null when the pyramid has no complex temple
 */
export function clearComplexTempleStrip(state, id, grids, onBuilding) {
  const part = state.buildings[id];
  if (part?.buildingType !== BuildingType.Pyramid) return null;
  const root = state.buildings[id - (part.subtype ?? 0)];
  const size = root?.pyramidSizeVariant ?? 0;
  if (!pyramidHasComplexTemple(state.pyramidStyle ?? 0, size)) return null;
  const tile = root.gridOffset + PYRAMID_COMPLEX_TEMPLE_OFFSETS[size];
  const x = tile % MAP_SIDE;
  const y = Math.trunc(tile / MAP_SIDE);
  const terminal = segmentUpdate(grids, x, y, SegmentUpdateMode.clear, 0, mapGridGeometry(state.mapWidth, state.mapHeight), onBuilding);
  return { x, y, terminal };
}

/**
 * Finds the entry tile building of a pyramid (native PyramidUpdateAuxiliaryReservation, the lookup).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number} id pyramid part
 * @param {{buildingIds: ArrayLike<number>}} grids city grids
 * @returns {number} the building id, or 0 without an entry tile
 */
export function pyramidEntryTile(state, id, grids) {
  const part = state.buildings[id];
  const root = state.buildings[id - (part?.subtype ?? 0)];
  if (!root) return 0;
  const offsets = state.pyramidStyle === MASTABA_STYLE ? AUXILIARY_OFFSETS_MASTABA : AUXILIARY_OFFSETS_REGULAR;
  const child = grids.buildingIds[root.gridOffset + (offsets[root.pyramidSizeVariant ?? 0] ?? 0)] ?? 0;
  return child !== 0 && state.buildings[child]?.buildingType === BuildingType.PyramidEntryTile ? child : 0;
}

/**
 * Removes the complex temple segment of a demolished pyramid (native PyramidClearComplexTemple with the clear mode of
 * PyramidMapSegmentUpdate): from the complex temple offset of the root, each segment block either deletes the building on
 * its first tile or drops back to plain ground. The picture refreshes that follow are left to the caller.
 * @param {Object} state city state with grids, buildings, pyramidStyle, mapWidth and mapHeight
 * @param {number} id demolished pyramid part
 * @returns {number} the buildings the segment deleted (added to the native placed count)
 */
export function pyramidClearComplexTemple(state, id) {
  let deleted = 0;
  const onBuilding = (buildingId) => {
    captureUndoBuilding(state, buildingId);
    deleted++;
    state.buildings[buildingId].state = BuildingState.DeletedByPlayer;
  };
  clearComplexTempleStrip(state, id, state.grids, onBuilding);
  return deleted;
}

/**
 * Sets the entry tile of a finished pyramid to the undo state (native PyramidUpdateAuxiliaryReservation with reserve 0,
 * called when the last block of the monument is laid).
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} id pyramid part
 * @returns {void}
 */
export function pyramidReleaseEntryTile(state, id) {
  const child = pyramidEntryTile(state, id, state.grids);
  if (child === 0) return;
  state.buildings[child].state = BuildingState.Undo;
}

/**
 * Takes the undo away after a fort demolition was confirmed (native undo available cell set to 0).
 * @param {Object} state city state
 * @returns {void}
 */
export function dropUndo(state) {
  undoRecordOf(state).mode = 0;
}
