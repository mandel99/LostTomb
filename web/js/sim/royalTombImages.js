/**
 * Map images of the royal tomb parts: the image query (native RoyalTombImages.c Query, bound per size class) and the
 * map update of one part (native RoyalTombUpdateMap, game/monuments/ImageUpdates.c). A part that has not started shows its
 * tombground variant; a started part takes the sprite group of its chamber kind, the phase of its stage and the view turned
 * by the city orientation. The update writes the part tiles of the surface grids: the image, the building flags, the
 * building id, and the walker-blocking tiles of the finished chambers.
 */
import { BuildingType } from "./buildMenu.js";
import { royalTombWorkerActive, tombGoodsComplete } from "./royalTombWorkers.js";
import { royalTombPercent } from "./monumentCompletion.js";
import { TOMB_IMAGE_RULES, TOMB_SHAPE_RULES, TOMB_SPRITE_NONE, TOMB_BLOCKED_TILES } from "./royalTombImageRules.js";
import { groupRuntimeId } from "./buildingImages.js";
import { monumentRockVariant, placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { mapTileGridIndex, MAP_SIDE } from "../render/cityGeometry.js";
import { OVERLAYS } from "../render/overlays.js";

/** Royal tomb size classes by building type (native RoyalTombImageClass: small, medium, large, grand). */
const TOMB_CLASS = new Map([
  [BuildingType.SmallRoyalTomb, 0],
  [BuildingType.MediumRoyalTomb, 1],
  [BuildingType.LargeRoyalTomb, 2],
  [BuildingType.GrandRoyalTomb, 3],
]);

/** Chamber count of each size class (native SmallRoyalTombChamberCount to GrandRoyalTombChamberCount). */
export const CHAMBER_COUNTS = Object.freeze([9, 10, 21, 31]);

/** Special (last) part of each size class (native tombLastPart: the part whose tile stays ground). */
const LAST_PART = Object.freeze([166, 10, 436, 31]);

/** Native sprite group of the unstarted tombground variants (native TombGroundGroup). */
const TOMB_GROUND_GROUP = 805;
/** Native sprite groups of the monument ground and the monument rock (ImageGroupMonumentGround, ImageGroupMonumentRock). */
const MONUMENT_GROUND_GROUP = 500;
const MONUMENT_ROCK_GROUP = 743;

/** Chamber kinds the image query and the tile update test (native TombChamber values). */
const ChamberKind = Object.freeze({ entrance: 18, cliff1: 27, cliff2: 28, hallwayEnd: 29 });
/** Stage of a part whose first work is done, and the phase steps of the later stages (native phaseDelta 4, 8 and 12). */
const STAGE_PHASE_DELTA = Object.freeze({ 3: 4, 4: 8, 5: 12 });
/** Phase step added by a completed tomb or a claimed one (native phaseDelta += 4). */
const COMPLETED_PHASE_STEP = 4;
/** Percent at which every part of a tomb is done. */
const FULL_PERCENT = 100;
/** Root stage (monumentStage) of a tomb whose site is still rock. */
const ROCK_STAGE = 1;
/** Serial number that marks a tomb claimed by robbers (native UINT16_MAX read as a WORD). */
const CLAIMED_SERIAL = 65535;

/** Terrain flags the update writes (native TerrainFlagBuilding and TerrainFlagMonumentFloor). */
const TERRAIN_BUILDING = 8;
const TERRAIN_MONUMENT_FLOOR = 1073741824;
/** Property bits kept on a rewritten tile (native propertyFlags mask 224) and the draw flag of the edge byte. */
const PROPERTY_KEPT_BITS = 224;
const EDGE_DRAW_FLAG = 64;
/** Pattern index of each finished chamber kind whose tiles block walkers (native switch of RoyalTombUpdateMap). */
const BLOCKED_PATTERN = new Map([
  [1, 0], [29, 0], [2, 1], [9, 2], [10, 2], [13, 2], [14, 2], [11, 3], [19, 4], [22, 5], [24, 6], [26, 7],
]);
/** Number of views of a chamber (native tombShapes second index). */
const VIEW_COUNT = 4;
/** Tiles per chamber row (native tombShapes index / 6 and % 6). */
const CHAMBER_SIDE = 6;
/** Bit that makes the image of a part ground-only (native query flag 1). */
const FLAG_GROUND_ONLY = 1;

/**
 * Returns the size class of a royal tomb part.
 * @param {Object} record tomb part record
 * @returns {number} 0 small, 1 medium, 2 large, 3 grand, or -1 for another building
 */
export function royalTombClass(record) {
  return TOMB_CLASS.get(record?.buildingType) ?? -1;
}

/**
 * Tells whether the tomb of a part stands idle (native RoyalTombIsIdle): its main part holds no stock and none of the
 * chambers has an active worker.
 * @param {Object} state city state with buildings and walkers
 * @param {number} id tomb part id
 * @param {number} chambers chamber count of the size class
 * @returns {boolean} true when idle
 */
export function tombIsIdle(state, id, chambers) {
  const main = id - state.buildings[id].subtype;
  if ((state.buildings[main].royalTombStock ?? 0) > 0) return false;
  for (let index = 0; index < chambers; index++) {
    if (royalTombWorkerActive(state, id + index)) return false;
  }
  return true;
}

/**
 * Image query of a tomb part (native Query of RoyalTombImages.c). The result carries the runtime image id (0 for none) and
 * whether the part shows only ground (flag bit one of the native result).
 * @param {Object} state city state with buildings, walkers, cityOrientation, tombIdle and the image context
 * @param {Object | null} context game context with imageTags and runtimeImages
 * @param {number} id tomb part id
 * @returns {{image: number, groundOnly: boolean}} the image and the ground-only flag
 */
export function royalTombQueryImage(state, context, id) {
  const record = state.buildings[id];
  const kind = royalTombClass(record);
  const chambers = CHAMBER_COUNTS[kind];
  const stage = record.royalTombProgress;
  if (!stage) {
    const shape = record.royalTombChamberKind;
    if (shape !== ChamberKind.entrance && shape !== ChamberKind.cliff1 && shape !== ChamberKind.cliff2) {
      return { image: record.royalTombClosedImage + groupBase(context, TOMB_GROUND_GROUP), groundOnly: true };
    }
  }
  const orientation = state.cityOrientation ?? 0;
  let relative = record.royalTombView - Math.floor(orientation / 2);
  if (relative < 0) relative += VIEW_COUNT;
  let phaseDelta = STAGE_PHASE_DELTA[stage] ?? 0;
  if (kind !== 0 && record.subtype === LAST_PART[kind]) phaseDelta = 0;
  const complete = tombGoodsComplete(state) && record.royalTombCompletedImage
    && royalTombPercent(state.buildings, id, kind) === FULL_PERCENT;
  if (complete) phaseDelta += COMPLETED_PHASE_STEP;
  else if ((record.serialNumber & CLAIMED_SERIAL) === CLAIMED_SERIAL && record.royalTombCompletedImage) {
    phaseDelta += COMPLETED_PHASE_STEP;
  }
  const shape = record.royalTombChamberKind;
  if (shape > ChamberKind.hallwayEnd) return { image: 0, groundOnly: false };
  const rule = TOMB_IMAGE_RULES[TOMB_SHAPE_RULES[kind][shape]];
  let group = rule.cold;
  let phase = rule.coldPhase;
  let orientationStep = rule.coldOrientation;
  if (rule.hot !== TOMB_SPRITE_NONE && state.tombIdle?.[kind]) {
    group = rule.hot;
    phase = rule.hotPhase;
    orientationStep = rule.hotOrientation;
  }
  if (group === TOMB_SPRITE_NONE) return { image: 0, groundOnly: false };
  return { image: groupBase(context, group) + phaseDelta * phase + relative * orientationStep, groundOnly: false };
}

/**
 * Runtime image id of the first image of a native sprite group, or 0 when it is not loaded (native groups[id].firstImage).
 * @param {Object | null} context game context with imageTags and runtimeImages
 * @param {number} group native sprite group number
 * @returns {number} runtime image id or 0
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/**
 * Redraws the map tiles of one royal tomb part (native RoyalTombUpdateMap). The first part refreshes the idle word of its
 * tomb. While the root is at stage one, the part shows monument rock (the last part shows monument ground); otherwise the
 * query decides: ground-only parts mark their tiles as building, the others place their image as a monument floor square
 * and mark the walker-blocking tiles of their finished chamber.
 * @param {Object} state city state with buildings, walkers, grids, gridStart and cityOrientation
 * @param {number} id tomb part id
 * @param {{grids?: Object, context?: Object | null, overlay?: number}} [options] grids (default state.grids), game context for
 *   the image groups and the city overlay
 * @returns {void}
 */
export function royalTombUpdateMap(state, id, options = {}) {
  const grids = options.grids ?? state.grids;
  const record = state.buildings[id];
  const kind = royalTombClass(record);
  if (!grids || kind < 0) return;
  const context = options.context ?? state.evolveContext?.imageContext ?? null;
  const overlay = options.overlay ?? OVERLAYS.None;
  const orientation = state.cityOrientation ?? 0;
  if (record.subtype === 0) {
    state.tombIdle ??= [false, false, false, false];
    state.tombIdle[kind] = tombIsIdle(state, id, CHAMBER_COUNTS[kind]);
  }
  const root = id - record.subtype;
  const size = record.size;
  const base = mapTileGridIndex(record.x, record.y, state.gridStart ?? 0);
  const at = (row, column) => base + row * MAP_SIDE + column;
  if (state.buildings[root].monumentStage === ROCK_STAGE && overlay !== OVERLAYS.HideCliffs) {
    if (record.subtype === LAST_PART[kind]) {
      const tile = at(0, 0);
      grids.footprints[tile] &= PROPERTY_KEPT_BITS;
      grids.edges[tile] |= EDGE_DRAW_FLAG;
      grids.images[tile] = (grids.random[tile] & 7) + groupBase(context, MONUMENT_GROUND_GROUP);
      return;
    }
    for (let row = 0; row < size; row++) {
      for (let column = 0; column < size; column++) {
        const tile = at(row, column);
        const variant = monumentRockVariant(grids, tile, orientation, state.buildings);
        grids.footprints[tile] &= PROPERTY_KEPT_BITS;
        grids.edges[tile] |= EDGE_DRAW_FLAG;
        grids.images[tile] = variant + groupBase(context, MONUMENT_ROCK_GROUP);
      }
    }
    return;
  }
  const query = royalTombQueryImage(state, context, id);
  if (query.groundOnly) {
    for (let row = 0; row < size; row++) {
      for (let column = 0; column < size; column++) {
        const tile = at(row, column);
        grids.terrain[tile] = TERRAIN_BUILDING;
        grids.buildingIds[tile] = id;
        grids.footprints[tile] &= PROPERTY_KEPT_BITS;
        grids.edges[tile] |= EDGE_DRAW_FLAG;
        if (query.image !== 0) {
          grids.images[tile] = query.image === groupBase(context, MONUMENT_GROUND_GROUP)
            ? query.image + (grids.random[tile] & 7) : query.image;
        }
      }
    }
    return;
  }
  const corner = base % MAP_SIDE;
  placeSurfaceSquare(grids, corner, Math.floor(base / MAP_SIDE), size, size, query.image, TERRAIN_MONUMENT_FLOOR, orientation, id,
    surroundOf(state, context));
  const shape = record.royalTombChamberKind;
  if (shape === ChamberKind.cliff1 || shape === ChamberKind.cliff2) {
    grids.terrain[at(0, 0)] = TERRAIN_BUILDING;
    return;
  }
  const pattern = BLOCKED_PATTERN.get(shape);
  if (pattern === undefined || record.royalTombView >= VIEW_COUNT) return;
  for (const index of TOMB_BLOCKED_TILES[pattern][record.royalTombView]) {
    grids.terrain[at(Math.floor(index / CHAMBER_SIDE), index % CHAMBER_SIDE)] = TERRAIN_BUILDING;
  }
}

/**
 * Redraws the chambers of a tomb (native RoyalTombUpdatePartImages): the parts from the main part on, one per chamber.
 * @param {Object} state city state
 * @param {number} building id of any part of the tomb
 * @param {{context?: Object | null, overlay?: number}} [options] game context and city overlay
 * @returns {void}
 */
export function royalTombUpdatePartImages(state, building, options = {}) {
  const main = building - state.buildings[building].subtype;
  const kind = royalTombClass(state.buildings[main]);
  if (kind < 0) return;
  for (let id = main; id < main + CHAMBER_COUNTS[kind]; id++) royalTombUpdateMap(state, id, options);
}

/**
 * Redraws every royal tomb after goods were delivered to the monument (native MonumentsOverseerBurialGoodsConsumeGoods
 * once the provisions are complete): the later parts are redrawn, and a main part that reached full progress takes stage one
 * first. The caller refreshes the surface afterwards (native MapRefreshAllTiles).
 * @param {Object} state city state with buildings
 * @param {{context?: Object | null, overlay?: number}} [options] game context and city overlay
 * @returns {void}
 */
export function royalTombRefreshAfterDelivery(state, options = {}) {
  for (let id = 1; id < state.buildings.length; id++) {
    const record = state.buildings[id];
    const kind = royalTombClass(record);
    if (kind < 0) continue;
    if (record.subtype !== 0) {
      royalTombUpdateMap(state, id, options);
    } else if (royalTombPercent(state.buildings, id, kind) === FULL_PERCENT) {
      record.monumentStage = ROCK_STAGE;
      royalTombUpdateMap(state, id, options);
    }
  }
}
