/**
 * Obelisk construction on the native walker machines: the first unfinished obelisk, the job finder shared by the
 * carpenter and the stonemason, the work step, the progress byte and the stage library of the picture. There is no
 * web-only walker or delivery: carpenters and stonemasons are the ordinary walkers of their guilds (monumentBuilders.js)
 * and call these functions where the native walkers call their obelisk hooks.
 * Original owners: game/monuments/ObeliskQueries.c (ObeliskFirstUnfinished), game/monuments/LaborerJobFinders.c
 * (LaborerFindObeliskJob), game/building/TypeQueries.c (BuildingObeliskPartNumber), game/monuments/PyramidWorkers.c
 * (ObeliskWalkerWorkTick, ObeliskAddProgress), game/building/ConstructionSupport.c (ConstructionObeliskCreate,
 * ConstructionObeliskUpdateImage, ConstructionMonumentRegister) and game/rendering/MonumentSpotAnimation.c
 * (ObeliskResetWorkSpots).
 *
 * A record holds its progress byte in pyramidWorkPhase (33 when placed, 100 when finished) and its monument slot in
 * subtype. A spot binding of the registry (monumentRegistry.js) holds stage in tag, walker type in aux and the initial
 * work in initialWorkRemaining.
 *
 * The stage library (obeliskLibrary) is recorded on the record and loaded into the obelisk's picture slot (spriteSlots.js);
 * the completion message of a finished obelisk is posted by monumentCompletion.js.
 */
import { loadSpriteLibrarySlot } from "./spriteSlots.js";
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { monumentSpotStart, MonumentSpotMode } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";
import { groupRuntimeId } from "./buildingImages.js";
import { gridTileOfMap } from "../render/cityGeometry.js";
import { placeSurfaceSquare, surroundOf } from "./surfaceImages.js";

/** Progress byte of a finished obelisk (native ObeliskDone). */
export const OBELISK_DONE = 100;
/** Terrain flag of the published footprint (TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Progress byte of a placed obelisk (native ConstructionObeliskCreate). */
export const OBELISK_START = 33;
/** Work spots of the small and the large obelisk (native ObeliskRows). */
export const SMALL_OBELISK_SPOTS = 10;
export const LARGE_OBELISK_SPOTS = 18;
/** Monument definition rows of the small and the large obelisk (native monumentDefinitions rows with kind 2, subkind 2). */
export const SMALL_OBELISK_DEFINITION = 22;
export const LARGE_OBELISK_DEFINITION = 23;
/** Monument slots of a city (native monumentBuildingIds). */
const MONUMENT_SLOTS = 3;

/** Picture libraries of the obelisk stages: small 3x3 stages 0 to 3, large 5x5 stages 0 to 5 (native obeliskScripts). */
export const OBELISK_STAGE_LIBRARIES = Object.freeze([
  "Obelisk3x3a", "Obelisk3x3b", "Obelisk3x3c", "Obelisk3x3d",
  "Obelisk5x5a", "Obelisk5x5b", "Obelisk5x5c", "Obelisk5x5d", "Obelisk5x5e", "Obelisk5x5f",
]);
/** Image groups of the obelisk by monument slot (native ConstructionObeliskUpdateImage; 0 for a slot above 2). */
const OBELISK_SLOT_GROUPS = Object.freeze([564, 565, 566]);

/**
 * Tells whether a record is a small obelisk.
 * @param {{buildingType: number}} record building record
 * @returns {boolean} true for the small obelisk
 */
function isSmall(record) {
  return record.buildingType === BuildingType.SmallObelisk;
}

/**
 * Number of work spots of an obelisk (native ObeliskRows).
 * @param {{buildingType: number}} record obelisk record
 * @returns {number} 10 for the small obelisk, else 18
 */
export function obeliskRows(record) {
  return isSmall(record) ? SMALL_OBELISK_SPOTS : LARGE_OBELISK_SPOTS;
}

/**
 * Spot bindings of the obelisk kind of a record in the registry (native smallObelisk and largeObelisk groups).
 * @param {Object} state city state with monumentAnimation
 * @param {{buildingType: number}} record obelisk record
 * @returns {Array<{spot: Object, tag: number, aux: number, initialWorkRemaining: number}>} the bindings, empty without a registry
 */
export function obeliskBindings(state, record) {
  const obelisks = state.monumentAnimation?.obelisks;
  return (isSmall(record) ? obelisks?.small : obelisks?.large) ?? [];
}

/**
 * First obelisk of the city that is in use and not finished (native ObeliskFirstUnfinished): the monument slots of the
 * city are searched in order.
 * @param {Object} state city state with buildings and city.monumentBuildingIds
 * @returns {number} the building id, or 0 when every obelisk is finished
 */
export function obeliskFirstUnfinished(state) {
  const ids = state.city?.monumentBuildingIds ?? [];
  for (let slot = 0; slot < MONUMENT_SLOTS; slot++) {
    const id = ids[slot] ?? 0;
    const record = id !== 0 ? state.buildings?.[id] : null;
    if (record && record.state === BuildingState.InUse
      && (record.buildingType === BuildingType.SmallObelisk || record.buildingType === BuildingType.LargeObelisk)
      && record.pyramidWorkPhase !== OBELISK_DONE) return id;
  }
  return 0;
}

/**
 * Stage of the obelisk the walkers work now (native BuildingObeliskPartNumber): 1 to the spot count from the progress byte.
 * @param {{buildingType: number, pyramidWorkPhase: number}} record obelisk record
 * @returns {number} the part number
 */
export function obeliskPartNumber(record) {
  const parts = obeliskRows(record);
  const result = Math.trunc(((record.pyramidWorkPhase - OBELISK_START) * parts) / 66) + 1;
  return result < parts ? result : parts;
}

/**
 * Resets the work spots of an obelisk kind (native ObeliskResetWorkSpots): no walker, the start sequence idle, the
 * initial work of the binding.
 * @param {Object} state city state with monumentAnimation and crtRandom
 * @param {{buildingType: number}} record obelisk record
 * @returns {void}
 */
export function obeliskResetWorkSpots(state, record) {
  const registry = state.monumentAnimation;
  if (!registry) return;
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  for (const binding of obeliskBindings(state, record)) {
    binding.spot.walkerId = 0;
    monumentSpotStart(binding.spot, MonumentSpotMode.idle, registry.scripts ?? [], state.crtRandom);
    binding.spot.workRemaining = binding.initialWorkRemaining;
  }
}

/**
 * Registers a placed obelisk in a monument slot (native ConstructionMonumentRegister): the first slot whose scenario goal
 * names the obelisk definition and whose definition is still unset takes the definition and the building id.
 * The native reads the definition array of the second player record at that address; the web has one city record.
 * @param {Object} state city state with city, goalDefinitionIds
 * @param {number} id obelisk record id
 * @returns {number} the slot, or -1 when no slot takes it
 */
export function obeliskRegister(state, id) {
  const record = state.buildings[id];
  if (record.prevPartBuildingId) return -1;
  const definition = isSmall(record) ? SMALL_OBELISK_DEFINITION : LARGE_OBELISK_DEFINITION;
  const city = state.city;
  city.monumentDefinitionIds ??= [0, 0, 0];
  city.monumentBuildingIds ??= [0, 0, 0];
  for (let slot = 0; slot < MONUMENT_SLOTS; slot++) {
    if ((state.goalDefinitionIds?.[slot] ?? 0) !== definition || city.monumentDefinitionIds[slot] !== 0) continue;
    city.monumentDefinitionIds[slot] = definition;
    city.monumentBuildingIds[slot] = id;
    return slot;
  }
  return -1;
}

/**
 * Picture library of an obelisk stage (native ConstructionObeliskUpdateImage): the progress above 66 raises the stage,
 * the small obelisk has four stages and the large one six.
 * @param {{buildingType: number, pyramidWorkPhase: number, subtype: number}} record obelisk record
 * @returns {{library: string, slot: number, group: number}} library name, sprite slot (subtype + 5) and image group
 */
export function obeliskStageImage(record) {
  const progress = Math.max(0, (record.pyramidWorkPhase - 66) * 3);
  const last = isSmall(record) ? 3 : 5;
  const stage = Math.min(last, Math.trunc(((last + 1) * progress) / 100));
  return {
    library: OBELISK_STAGE_LIBRARIES[(isSmall(record) ? 0 : 4) + stage],
    slot: record.subtype + 5,
    group: OBELISK_SLOT_GROUPS[record.subtype] ?? 0,
  };
}

/**
 * Updates the picture of an obelisk (native ConstructionObeliskUpdateImage): the stage library and image group are kept on
 * the record for the renderer, and the footprint is published again with the building terrain. Without map grids only the
 * record and the library change.
 * @param {Object} state city state with buildings
 * @param {number} id obelisk record id
 * @returns {void}
 */
export function obeliskUpdateImage(state, id) {
  const record = state.buildings[id];
  const image = obeliskStageImage(record);
  record.obeliskLibrary = image.library;
  record.obeliskImageGroup = image.group;
  const context = state.spriteSlotContext;
  if (!context) return;
  loadSpriteLibrarySlot(context, image.slot, image.library);
  if (!state.grids?.images) return;
  const tile = gridTileOfMap(record.x, record.y, state.gridStart ?? 0);
  const first = image.group ? groupRuntimeId(context, image.group) ?? 0 : 0;
  placeSurfaceSquare(state.grids, tile.x, tile.y, record.size, record.size, first, TERRAIN_BUILDING, state.cityOrientation ?? 0, id,
    surroundOf(state, context));
}

/**
 * Creates an obelisk record state (native ConstructionObeliskCreate): the monument slot in subtype, the progress byte
 * at its start and the work spots reset. The first picture follows from obeliskUpdateImage.
 * @param {Object} state city state with buildings, city, goalDefinitionIds and monumentAnimation
 * @param {number} id obelisk record id
 * @returns {void}
 */
export function obeliskCreate(state, id) {
  const record = state.buildings[id];
  obeliskRegister(state, id);
  const slot = (state.city?.monumentBuildingIds ?? []).indexOf(id);
  record.subtype = slot;
  record.pyramidWorkPhase = OBELISK_START;
  obeliskResetWorkSpots(state, record);
  obeliskUpdateImage(state, id);
}

/**
 * Adds one step of progress (native ObeliskAddProgress with its inline step): 67 over the spot count, rounded, up to 100,
 * then the picture is updated.
 * @param {Object} state city state with buildings
 * @param {number} id obelisk record id
 * @returns {boolean} true when the obelisk is finished
 */
export function obeliskAddProgress(state, id) {
  const record = state.buildings[id];
  if (record.pyramidWorkPhase === OBELISK_DONE) return true;
  const step = Math.trunc(67 / obeliskRows(record) + 0.5);
  const progress = (record.pyramidWorkPhase + step) & 255;
  record.pyramidWorkPhase = progress > OBELISK_DONE ? OBELISK_DONE : progress;
  obeliskUpdateImage(state, id);
  return record.pyramidWorkPhase === OBELISK_DONE;
}

/**
 * Whether the work of an obelisk's current stage is used up though the stage is not done. All obelisks of a size share one
 * set of work spots, filled when an obelisk is placed: the first of two that were placed together uses up the work of the
 * second, whose construction then stopped for good in the original.
 * @param {Array<{spot: Object, tag: number}>} bindings work spots of the obelisk's size
 * @param {number} part current stage (obeliskPartNumber)
 * @returns {boolean} true when the stage has spots and none has work left
 */
function obeliskStageUsedUp(bindings, part) {
  const spots = bindings.filter((entry) => entry.tag === part);
  return spots.length > 0 && spots.every((entry) => entry.spot.workRemaining <= 0);
}

/**
 * The obelisk job finder of the carpenter and the stonemason (native LaborerFindObeliskJob): the first unfinished obelisk
 * when a spot of its current stage is free for the walker type and has work left. The walker is sent to the obelisk's road
 * access; the spot is not claimed here.
 * @param {Object} state city state with buildings and monumentAnimation
 * @param {Object} walker walker record
 * @returns {number} the obelisk id, or 0 when there is no job
 */
export function obeliskFindWork(state, walker) {
  const id = obeliskFirstUnfinished(state);
  if (id === 0) return 0;
  const record = state.buildings[id];
  const part = obeliskPartNumber(record);
  const bindings = obeliskBindings(state, record);
  if (obeliskStageUsedUp(bindings, part)) obeliskResetWorkSpots(state, record);
  for (let k = 0; k < obeliskRows(record); k++) {
    const entry = bindings[k];
    if (entry && entry.spot.walkerId === 0 && entry.tag === part && entry.aux === walker.type && entry.spot.workRemaining > 0) {
      walker.destinationX = record.roadAccessX;
      walker.destinationY = record.roadAccessY;
      walker.destinationGridOffset = record.gridOffset;
      walker.roamLength = 0;
      return id;
    }
  }
  return 0;
}

/**
 * Work step of a walker at an obelisk (native ObeliskWalkerWorkTick): the walker holds one spot of the current stage and
 * counts its work down; at zero the obelisk gains progress and the walker takes the done action. A walker holding a spot
 * of another stage, or finding none, takes the done action at once.
 * @param {Object} state city state with buildings, monumentAnimation and crtRandom
 * @param {number} id obelisk record id
 * @param {Object} walker carpenter or stonemason record
 * @param {number} doneAction action state the walker takes when released
 * @returns {void}
 */
export function obeliskWalkerWorkTick(state, id, walker, doneAction) {
  const record = state.buildings[id];
  const bindings = obeliskBindings(state, record);
  const rows = obeliskRows(record);
  const part = obeliskPartNumber(record);
  walker.isGhost = 1;
  let entry = null;
  for (let i = 0; i < rows; i++) {
    if (bindings[i]?.spot.walkerId === walker.id) {
      if (bindings[i].tag !== part) {
        walker.actionState = doneAction;
        return;
      }
      entry = bindings[i];
      break;
    }
  }
  if (!entry) {
    for (let i = 0; i < rows; i++) {
      const candidate = bindings[i];
      if (candidate && candidate.spot.walkerId === 0 && candidate.tag === part && candidate.aux === walker.type
        && candidate.spot.workRemaining > 0) {
        entry = candidate;
        break;
      }
    }
    if (!entry) {
      walker.actionState = doneAction;
      return;
    }
  }
  const spot = entry.spot;
  if (spot.walkerId === 0) {
    spot.walkerId = walker.id;
    spot.walkerAction = walker.actionState;
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    monumentSpotStart(spot, 0, state.monumentAnimation?.scripts ?? [], state.crtRandom);
  }
  spot.workRemaining -= 1;
  if (spot.workRemaining < 1) {
    obeliskAddProgress(state, id);
    walker.actionState = doneAction;
  }
}
