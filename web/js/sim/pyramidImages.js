/**
 * Map images of the pyramid and mastaba parts: the update of one part (native PyramidUpdatePieceImage, game/monuments/PyramidImages.c),
 * the update of a part in its levelling stages (native PyramidUpdateFinishedPiece), the refresh of all parts of a monument (native
 * PyramidRefreshPartImages), the construction tile pictures of the levelled ground (native PyramidSetConstructionTileImage in
 * game/map/PyramidSurface.c) and the ground picture a levelled corner gets (native LevelTileImage in
 * game/monuments/PyramidConstruction.c).
 *
 * A part that lays blocks (stage 0 or 1) shows the brick picture of its layer and block, and gets the ramp work positions and ramp
 * picture that the part draw (render/pyramidDraw.js) reads. A part still levelling shows the picture of its levelling stage.
 *
 * The complex temple segment update that follows PyramidRefreshPartImages and PyramidMarkCorners for the two largest size variants
 * (native PyramidMapSegmentUpdate, modes 4 and 2) is segmentUpdate in pyramidPlacement.js.
 *
 * Record fields read: buildingType, subtype, gridOffset, x, y, size, pyramidSizeVariant, pyramidWorkPhase, pyramidWorkColumn,
 * pyramidWorkRow, pyramidTargetLayers, pyramidRamp1Height, pyramidRamp2Height, pyramidPrepMask. Fields written: pyramidWorkerXA,
 * pyramidWorkerYA, pyramidWorkerXB, pyramidWorkerYB and pyramidWorkerImage.
 */
import { BuildingType } from "./buildMenu.js";
import { PyramidStyle, pyramidPartCount, pyramidHasComplexTemple, segmentUpdate, SegmentUpdateMode } from "./pyramidPlacement.js";
import { PYRAMID_COMPLEX_TEMPLE_OFFSETS } from "./pyramidPlacementData.js";
import { mapGridGeometry } from "./mapGeometry.js";
import { PYRAMID_PART_SHAPES, MASTABA_PART_SHAPES } from "./pyramidShapeData.js";
import { REGULAR_OFFSETS, STYLE_THREE_OFFSETS, RAMP_PICTURE_BASE } from "./pyramidCoordinateData.js";
import { STAGE_FIVE_OFFSETS, CASING_OFFSETS, CONSTRUCTION_NEIGHBOUR_OFFSETS } from "./pyramidTileImageData.js";
import { REGULAR_SPECIAL, MASTABA_SPECIAL, effectiveTileStage } from "./pyramidTileStage.js";
import { isHalfLayer } from "./pyramidProgress.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";

/** Native sprite groups the pictures come from (ImageGroupPyramidBricks to ImageGroupPyramidRoof, ImageGroupMonumentGround). */
const Group = Object.freeze({
  ground: 500, bricks: 752, layer: 753, casing: 754, casingSecond: 755, casingThird: 756, casingFourth: 757, corner: 758, floor: 759,
  roof: 763,
});
/** Terrain flags the update writes (native TerrainFlagBuilding, TerrainFlagMonumentSite, TerrainFlagTree, Shrub and Groundwater). */
const TERRAIN_BUILDING = 8;
const TERRAIN_MONUMENT_SITE = 268435456;
const TERRAIN_CLEARED_BY_LEVELLING = 1 | 16 | 128;
/** Property bit of a floor tile that takes the second floor look (native propertyFlags 32). */
const PROPERTY_ALTERNATE_FLOOR = 32;
/** Part tile offsets of the four tiles of a part (native quad). */
const QUAD = Object.freeze([0, 1, MAP_SIDE, MAP_SIDE + 1]);
/** Brick picture of each view of a corner part by view turn and part (native corners). */
const CORNERS = Object.freeze([[2, 0, 1, 3], [1, 2, 3, 0], [3, 1, 0, 2], [0, 3, 2, 1]]);
/** Offsets in the brick group: the ramp pictures start at 109; the layer pictures at 95, the second variant six later. */
const RAMP_PICTURE_FIRST = 109;
const LAYER_PICTURE_FIRST = 95;
const LAYER_PICTURE_VARIANT_STEP = 6;
/** Largest stage a levelling part shows pictures for (native stages 5 to 10 of PyramidUpdateFinishedPiece). */
const FIRST_GROUND_STAGE = 5;
const LAST_GROUND_STAGE = 10;
const CORNER_STAGE = 11;
/** Parts per size variant of the regular and mastaba shape tables. */
const REGULAR_PARTS = 144;
const MASTABA_PARTS = 36;
/** Part counts of the corner part groups that take the first corner pictures (native piece < 4). */
const BASE_PART_LIMIT = 4;
/** Work steps per part shape of the ramp work position tables and the 16-bit wrap of the stored positions. */
const STEPS_PER_SHAPE = 6;
const WORD_RANGE = 65536;
const WORD_SIGN = 32768;

/**
 * Wraps a number to a signed 16-bit value (native WORD store read as int16).
 * @param {number} value integer
 * @returns {number} the value as a signed 16-bit number
 */
function toWord(value) {
  const wrapped = ((value % WORD_RANGE) + WORD_RANGE) % WORD_RANGE;
  return wrapped >= WORD_SIGN ? wrapped - WORD_RANGE : wrapped;
}

/**
 * Tells whether the city grids hold every layer the map update writes (a state without a loaded map has none to update).
 * @param {Object | undefined} grids city grids
 * @returns {boolean} true when the map layers exist
 */
function hasMapLayers(grids) {
  return Boolean(grids?.images && grids.terrain && grids.random && grids.buildingIds && grids.footprints && grids.edges);
}

/**
 * Runtime first image of a native sprite group, 0 when the group is not loaded.
 * @param {Object | null} context game context with imageTags and runtimeImages
 * @param {number} group native group number
 * @returns {number} runtime image id
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/**
 * Image context of a state (the UI keeps it in state.evolveContext.imageContext).
 * @param {Object} state city state
 * @returns {Object | null} image context
 */
function imageContextOf(state) {
  return state.evolveContext?.imageContext ?? null;
}

/**
 * View turn of the city (native orientation divided by two): the quarter turn 0 to 3 of state.cityOrientation, which follows the view.
 * @param {Object} state city state
 * @returns {number} quarter turn
 */
export function pyramidViewTurn(state) {
  return Math.trunc((state.cityOrientation ?? 0) / 2);
}

/**
 * Tells whether a layer of a bent pyramid is a roof layer (native roofLayers, index size * 6 + layer).
 * @param {number} kind size variant
 * @param {number} layer layer of the part
 * @returns {boolean} true for a roof layer
 */
function isRoofLayer(kind, layer) {
  return isHalfLayer(kind, layer);
}

/**
 * Ramp work position of a ramp height on a part shape (native WorkerOffset in PyramidImages.c).
 * @param {number} position ramp height (1 and up)
 * @param {number} shape part shape after the view turn (0 for the mastaba)
 * @param {number} style 0 plain, 1 roof half layer of the bent pyramid, 2 ramp shaped pyramid
 * @returns {{x: number, y: number}} work position of the ramp, signed 16-bit
 */
function workerOffset(position, shape, style) {
  if (style === 2) {
    const step = (position - 1) % STEPS_PER_SHAPE >= 3 ? 3 : 0;
    const at = (shape * STEPS_PER_SHAPE + step) * 2;
    return { x: toWord(STYLE_THREE_OFFSETS[at]), y: toWord(STYLE_THREE_OFFSETS[at + 1]) };
  }
  const step = style === 1 ? (position * 2 - 2) % STEPS_PER_SHAPE : (position - 1) % STEPS_PER_SHAPE;
  const at = (shape * STEPS_PER_SHAPE + step) * 2;
  const baseX = RAMP_PICTURE_BASE[shape * 2];
  const baseY = RAMP_PICTURE_BASE[shape * 2 + 1];
  return {
    x: toWord(baseX + REGULAR_OFFSETS[at]),
    y: toWord(baseY + (style === 1 ? Math.trunc(REGULAR_OFFSETS[at + 1] / 2) : REGULAR_OFFSETS[at + 1])),
  };
}

/**
 * Sets the ground picture of a levelled corner tile (native LevelTileImage): the tile becomes a building tile of a monument site and
 * takes a picture of the monument ground group chosen by its random byte.
 * @param {Object} state city state with grids
 * @param {number} tile grid index of the tile
 * @param {Object | null} [context] image context
 * @returns {void}
 */
export function levelTileImage(state, tile, context = imageContextOf(state)) {
  const grids = state.grids;
  if (!hasMapLayers(grids)) return;
  grids.terrain[tile] = (TERRAIN_MONUMENT_SITE | TERRAIN_BUILDING) >>> 0;
  grids.images[tile] = (grids.random[tile] & 7) + groupBase(context, Group.ground);
}

/**
 * Sets the picture of one tile of a part in a levelling stage (native PyramidSetConstructionTileImage). The picture follows which
 * of the eight neighbour tiles are at a stage that joins it.
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} tile grid index of the tile
 * @param {number} stage levelling stage whose picture is wanted
 * @param {Object | null} context image context
 * @returns {boolean} true when a picture was set (stage 4 clears the picture and returns the action flag)
 */
export function setConstructionTileImage(state, tile, stage, context) {
  const grids = state.grids;
  if (stage === 4) {
    // The ground of a stage-4 tile is a building tile: the native empty-ground, tree and meadow refresh of the single tile
    // skips building tiles, so the picture stays cleared.
    grids.images[tile] = 0;
    return true;
  }
  let base;
  let table;
  let variants = 1;
  let mask = 255;
  switch (stage) {
    case 3: base = groupBase(context, Group.floor); table = null; mask = 0; break;
    case 5: base = groupBase(context, Group.layer); table = STAGE_FIVE_OFFSETS; variants = 8; break;
    case 6: case 8: base = groupBase(context, Group.casing); table = CASING_OFFSETS; mask = 85; break;
    case 7: base = groupBase(context, Group.casingSecond); table = CASING_OFFSETS; mask = 85; break;
    case 9: base = groupBase(context, Group.casingThird); table = CASING_OFFSETS; mask = 85; break;
    case 10: base = groupBase(context, Group.casingFourth); table = CASING_OFFSETS; mask = 85; break;
    default: return false;
  }
  const native = pyramidViewTurn(state) * 2;
  let bits = 0;
  for (let i = 0; i < 8; i++) {
    const at = tile + CONSTRUCTION_NEIGHBOUR_OFFSETS[(native + i) & 7];
    const neighbour = effectiveTileStage(state, at);
    if (stage === 5 ? (neighbour >= 5 || neighbour === 0) : neighbour >= 0) bits |= 1 << i;
  }
  bits &= mask;
  // The stage 3 picture offset is a native scratch word that is never written, so it adds nothing.
  grids.images[tile] = (table ? table[bits] : 0) + base;
  if (bits === 255 && variants > 1) grids.images[tile] += grids.random[tile] % variants;
  return true;
}

/**
 * Updates the map pictures of a part that is past the block stages (native PyramidUpdateFinishedPiece): the part's special corner
 * floor, the cleared ground, the construction pictures of the levelling stages and the finished corner pictures.
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} id part record id
 * @param {number} rotation view turn 0 to 3
 * @param {number} kind size variant
 * @param {Object | null} context image context
 * @returns {void}
 */
function updateFinishedPiece(state, id, rotation, kind, context) {
  const grids = state.grids;
  const part = state.buildings[id];
  const table = ((state.pyramidStyle ?? 0) === PyramidStyle.mastaba ? MASTABA_SPECIAL : REGULAR_SPECIAL)[kind] ?? [];
  const phase = part.pyramidWorkPhase;
  if (phase === 3) {
    for (const [special, tileOffset] of table) {
      if (special !== part.subtype) continue;
      const tile = part.gridOffset + tileOffset;
      grids.images[tile] = groupBase(context, Group.floor);
      if ((grids.random[tile] & 1) !== 0) grids.footprints[tile] |= PROPERTY_ALTERNATE_FLOOR;
      return;
    }
  } else if (phase === 4) {
    const mask = part.pyramidPrepMask ?? 0;
    for (let i = 0; i < 4; i++) {
      if ((mask & (1 << i)) !== 0) grids.terrain[part.gridOffset + QUAD[i]] &= ~TERRAIN_CLEARED_BY_LEVELLING;
    }
  } else if (phase >= FIRST_GROUND_STAGE && phase <= LAST_GROUND_STAGE) {
    for (let i = 0; i < 4; i++) {
      const levelled = ((part.pyramidPrepMask ?? 0) & (1 << i)) !== 0;
      setConstructionTileImage(state, part.gridOffset + QUAD[i], phase - (levelled ? 0 : 1), context);
    }
  } else if (phase === CORNER_STAGE) {
    const image = groupBase(context, Group.corner) + CORNERS[rotation & 3][part.subtype];
    placeSurfaceSquare(grids, part.gridOffset % MAP_SIDE, Math.floor(part.gridOffset / MAP_SIDE), part.size, part.size, image,
      TERRAIN_BUILDING, rotation * 2, id, surroundOf(state, context));
  }
}

/**
 * Updates the map pictures and the ramp work positions of one part (native PyramidUpdatePieceImage).
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} id part record id
 * @param {number} rotation view turn 0 to 3 (native orientation divided by two)
 * @param {number} kind size variant
 * @param {Object | null} [context] image context (default: the UI's)
 * @returns {void}
 */
export function updatePyramidPieceImage(state, id, rotation, kind, context = imageContextOf(state)) {
  const grids = state.grids;
  const part = state.buildings[id];
  if (!hasMapLayers(grids) || !part) return;
  // Native pyramidTransientImage: the field the part draw keeps the ramp link in is cleared by every update.
  part.rampLink = null;
  if (part.pyramidWorkPhase > 1) {
    updateFinishedPiece(state, id, rotation, kind, context);
    return;
  }
  const mode = state.pyramidStyle ?? 0;
  const piece = part.subtype;
  let shape = mode === PyramidStyle.mastaba ? MASTABA_PART_SHAPES[kind * MASTABA_PARTS + piece] : PYRAMID_PART_SHAPES[kind * REGULAR_PARTS + piece];
  if (shape < 4) {
    shape += rotation;
    if (shape >= 4) shape -= 4;
  } else if (shape < 8) {
    shape += rotation;
    if (shape >= 8) shape -= 4;
  } else if (shape === 9) {
    shape = 9 + rotation;
  }
  const base = groupBase(context, Group.bricks);
  const workShape = mode === PyramidStyle.mastaba ? 0 : shape;
  let workImage = 0;
  let image = 0;
  let groundOnly = false;
  if (mode !== PyramidStyle.mastaba) {
    if (shape === 5) workImage = base + RAMP_PICTURE_FIRST;
    else if (shape === 6) workImage = base + (mode === PyramidStyle.stepped ? 112 : 110);
    else if (mode === PyramidStyle.stepped) {
      if (shape === 1) workImage = base + 115;
      else if (shape === 2) workImage = base + 119;
      else if (shape === 3) workImage = base + 123;
    }
  }
  const step = part.pyramidWorkColumn;
  const layer = part.pyramidWorkRow;
  const roofLayer = isRoofLayer(kind, layer);
  if (part.pyramidWorkPhase === 0 || mode === PyramidStyle.mastaba) {
    if (step === 0) {
      if (piece < BASE_PART_LIMIT && mode !== PyramidStyle.mastaba) image = groupBase(context, Group.corner) + CORNERS[rotation & 3][piece];
      else groundOnly = true;
    } else if (layer < part.pyramidTargetLayers || shape === 8) {
      image = base + step + LAYER_PICTURE_FIRST + (grids.random[part.gridOffset] & 1) * LAYER_PICTURE_VARIANT_STEP;
    } else if (mode === PyramidStyle.bent) {
      image = groupBase(context, isRoofLayer(kind, layer) ? Group.roof : Group.bricks) + step * 8 - 8 + shape;
    } else if (shape < 8) {
      image = base + step * 8 - 8 + shape;
    } else {
      image = base + RAMP_PICTURE_FIRST + (shape & 1);
    }
  } else if (mode === PyramidStyle.bent && roofLayer) {
    image = groupBase(context, Group.roof) + (5 - step) * 8 + shape;
  } else {
    image = base + (11 - step) * 8 + shape;
  }
  if ((part.pyramidRamp1Height === 0 && part.pyramidRamp2Height === 0) || workImage === 0) {
    part.pyramidWorkerImage = 0;
  } else {
    const style = mode === PyramidStyle.bent && roofLayer ? 1 : (mode === PyramidStyle.stepped ? 2 : 0);
    if (part.pyramidRamp1Height) {
      const at = workerOffset(part.pyramidRamp1Height, workShape, style);
      part.pyramidWorkerXA = at.x;
      part.pyramidWorkerYA = at.y;
    }
    if (part.pyramidRamp2Height) {
      const at = workerOffset(part.pyramidRamp2Height, workShape, style);
      part.pyramidWorkerXB = at.x;
      part.pyramidWorkerYB = at.y;
    }
    part.pyramidWorkerImage = workImage;
  }
  if (!groundOnly) {
    placeSurfaceSquare(grids, part.gridOffset % MAP_SIDE, Math.floor(part.gridOffset / MAP_SIDE), part.size, part.size, image,
      TERRAIN_BUILDING, rotation * 2, id, surroundOf(state, context));
    return;
  }
  for (let i = 0; i < 4; i++) {
    const tile = part.gridOffset + QUAD[i];
    grids.buildingIds[tile] = id;
    grids.terrain[tile] = ((grids.terrain[tile] & ~TERRAIN_MONUMENT_SITE) | TERRAIN_BUILDING) >>> 0;
    setConstructionTileImage(state, tile, mode === PyramidStyle.mastaba ? 5 : 10, context);
  }
}

/**
 * Rewrites the complex-temple segment ground of a pyramid (the part of native PyramidPublishSurfaceQueue for one queued
 * root): PyramidMapSegmentUpdate in mode 4 from the complex temple tile, when the style and size have one.
 * @param {Object} state city state with grids, buildings, pyramidStyle, mapWidth and mapHeight
 * @param {Object} root root part record
 * @param {Object | null} context image context
 * @returns {void}
 */
export function refreshComplexTempleSegment(state, root, context) {
  segmentRefresh(state, root, root.pyramidSizeVariant, context);
}

/**
 * Refreshes the complex temple ground of the pyramid a part belongs to (native PyramidQueueSurfaceRefresh followed at once by
 * PyramidPublishSurfaceQueue); any other building is ignored.
 * @param {Object} state city state with grids and buildings
 * @param {number} partId record id of a pyramid part
 * @returns {void}
 */
export function refreshPyramidStrip(state, partId) {
  const part = state.buildings[partId];
  if (part?.buildingType !== BuildingType.Pyramid) return;
  refreshComplexTempleSegment(state, state.buildings[partId - part.subtype], imageContextOf(state));
}

/**
 * Updates the pictures of every part of a monument (native PyramidRefreshPartImages) with the city's view turn.
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} root record id of the root part
 * @param {{context?: Object | null, rotation?: number}} [options] image context and view turn (default: the state's)
 * @returns {void}
 */
export function refreshPyramidPartImages(state, root, options = {}) {
  const record = state.buildings[root];
  if (!record || record.buildingType !== BuildingType.Pyramid) return;
  const kind = record.pyramidSizeVariant;
  const rotation = options.rotation ?? pyramidViewTurn(state);
  const context = options.context ?? imageContextOf(state);
  const count = pyramidPartCount(state.pyramidStyle ?? 0, kind);
  for (let current = root; current < root + count; current++) updatePyramidPieceImage(state, current, rotation, kind, context);
  segmentRefresh(state, record, kind, context);
}

/**
 * Redraws the complex temple ground of a monument (native PyramidMapSegmentUpdate mode 4, the last step of
 * PyramidRefreshPartImages): sizes without a complex temple, and the mastaba, have none.
 * @param {Object} state city state with grids
 * @param {Object} root root part record
 * @param {number} kind size variant
 * @param {Object | null} context image context
 * @returns {void}
 */
function segmentRefresh(state, root, kind, context) {
  if (!hasMapLayers(state.grids) || !pyramidHasComplexTemple(state.pyramidStyle ?? 0, kind)) return;
  const tile = PYRAMID_COMPLEX_TEMPLE_OFFSETS[kind] + root.gridOffset;
  segmentUpdate(state.grids, tile % MAP_SIDE, Math.trunc(tile / MAP_SIDE), SegmentUpdateMode.refresh, groupBase(context, Group.floor),
    mapGridGeometry(state.mapWidth, state.mapHeight));
}

/**
 * Updates the picture of one part with its monument's size variant and the city's view turn (the call of the native block work, ramp
 * and levelling code).
 * @param {Object} state city state
 * @param {number} id part record id
 * @returns {void}
 */
export function updatePyramidPart(state, id) {
  const part = state.buildings[id];
  if (!part) return;
  updatePyramidPieceImage(state, id, pyramidViewTurn(state), state.buildings[id - part.subtype].pyramidSizeVariant);
}

/**
 * Map picture hooks of one levelling step, for the levelling code of pyramidPrep.js (native LevelTileImage and
 * PyramidRefreshPartImages calls of PyramidLevelTile).
 * @param {Object} state city state with grids and gridStart
 * @param {{x: number, y: number} | null} corner map tile of the corner being levelled, or null when no corner is levelled
 * @returns {{tile: number, levelImage: (tile: number) => void, refresh: (rootId: number) => void}} hooks
 */
export function pyramidLevelHooks(state, corner) {
  return {
    tile: corner ? mapTileGridIndex(corner.x, corner.y, state.gridStart ?? 0) : 0,
    levelImage: (tile) => levelTileImage(state, tile),
    refresh: (rootId) => refreshPyramidPartImages(state, rootId),
  };
}

/**
 * Marks the corner parts of a new monument (native PyramidMarkCorners): each corner part enters stage 3 with an empty prep mask and
 * redraws.
 * @param {Object} state city state with grids, buildings and pyramidStyle
 * @param {number} root record id of the root part
 * @returns {void}
 */
export function markPyramidCorners(state, root) {
  const kind = state.buildings[root].pyramidSizeVariant;
  const corners = ((state.pyramidStyle ?? 0) === PyramidStyle.mastaba ? MASTABA_SPECIAL : REGULAR_SPECIAL)[kind] ?? [];
  for (const [part] of corners) {
    const record = state.buildings[root + part];
    record.pyramidWorkPhase = 3;
    record.pyramidPrepMask = 0;
    updatePyramidPieceImage(state, root + part, pyramidViewTurn(state), kind);
  }
  // Native PyramidMarkCorners ends with the placement mode of the complex temple segment update.
  const record = state.buildings[root];
  if (hasMapLayers(state.grids) && pyramidHasComplexTemple(state.pyramidStyle ?? 0, kind)) {
    const tile = PYRAMID_COMPLEX_TEMPLE_OFFSETS[kind] + record.gridOffset;
    segmentUpdate(state.grids, tile % MAP_SIDE, Math.trunc(tile / MAP_SIDE), SegmentUpdateMode.place, groupBase(imageContextOf(state), Group.floor),
      mapGridGeometry(state.mapWidth, state.mapHeight));
  }
}
