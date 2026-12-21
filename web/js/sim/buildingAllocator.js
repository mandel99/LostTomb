/**
 * Building record allocator for house records (native BuildingAllocate, game/building/Allocation.c). Picks the record
 * slot in the native order (the lowest free slot, or a run of free slots for a multi-tile building), then writes the
 * record fields that houses use. Original owner: game/building/Allocation.c, with the house parts of the allocation
 * definitions (game/building/AllocationDefinitions.c).
 *
 * Only house kinds are ported. Industry, farm, ferry, shrine, statue and other kinds throw, because their
 * resource, link and repair branches are not ported. The native serial counter is state.allocation.nextSerial
 * (initNewGameAllocation sets it for a new city); when state.allocation is absent it is not written. The reserved id
 * is the allocationReservedId field of the city record (state.city, native players[owner]). The undo list is read from
 * state.undoTimer (undoIdsOf). A full record table posts the data-limit warning (cityWarnings.js). The water-nearby
 * flag uses the perimeter table of the footprint size (native MapPatternHasWater).
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { postCityWarning, WARNING_DATA_LIMIT } from "./cityWarnings.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { updateHouseHealth } from "./disease.js";
import { PERIMETER_TILE_DELTAS } from "./buildingAccess.js";
import { TERRAIN_WATER } from "./shipRouting.js";

/** Number of building record slots of the native table (the allocator fails at this id). */
const RECORD_SLOTS = 4000;
/** Number of entries of the native undo id table (BuildingAllocationUndo ids, 525 entries). */
const UNDO_ID_SLOTS = 525;
/** Workshop input model without a secondary input (native WorkshopInputNone). */
const WORKSHOP_INPUT_NONE = 0;
/** Initial house sentiment of a new house record (native 50). */
const NEW_HOUSE_SENTIMENT = 50;
/** Mask of the random byte that gives the spawn wait (native & 127). */
const SPAWN_WAIT_MASK = 127;
/** Mask of the random byte that gives the walker roam direction (native & 6). */
const ROAM_DIRECTION_MASK = 6;

/**
 * Whether any tile of the footprint ring of a building has the water flag (native MapPatternHasWater on the
 * perimeter table of the footprint size). The ring ends at the first zero delta, at most 24 slots.
 * @param {Uint32Array} terrain terrain grid
 * @param {number} base grid index of the footprint origin tile
 * @param {number} size footprint size (row of the perimeter table)
 * @returns {number} 1 when a ring tile is water, else 0
 */
function ringHasWater(terrain, base, size) {
  const deltas = PERIMETER_TILE_DELTAS[size];
  for (let index = 0; index < 24 && deltas[index] !== 0; index++) {
    if ((terrain[base + deltas[index]] & TERRAIN_WATER) !== 0) return 1;
  }
  return 0;
}

/**
 * State byte of a building record; a missing record counts as unused (0).
 * @param {Object} state city state with buildings
 * @param {number} id building record index
 * @returns {number} the state byte
 */
function recordState(state, id) {
  return state.buildings[id]?.state ?? BuildingState.Unused;
}

/**
 * Whether a record id is in the construction undo list (native UndoContains). The caller passes the ids of the
 * undo list when it is armed, else nothing.
 * @param {Iterable<number> | null} undoIds ids of the undo list, or null when none
 * @param {number} id building record index
 * @returns {boolean} true when the id is in the list
 */
function undoContains(undoIds, id) {
  if (!undoIds || id <= 0) return false;
  for (const value of undoIds) if (value === id) return true;
  return false;
}

/**
 * The undo id list the allocator reads (native NativeUndoContains arguments): the ids of state.undoTimer when its
 * ready flag and mode flag are both 1 and its count is above 0. The first UNDO_ID_SLOTS ids count (native 525-entry
 * table). The ready flag is the native undoReady cell, the mode flag the native buildingUndo available cell, and the
 * count the native undo count; the undo tool that sets them is not ported, so without them the list is empty.
 * @param {Object} state city state; state.undoTimer holds ready, mode, count and ids
 * @returns {number[] | null} the armed ids, or null when the undo list is not armed
 */
export function undoIdsOf(state) {
  const undo = state.undoTimer;
  if (!undo || undo.ready !== 1 || undo.mode !== 1 || !(undo.count > 0)) return null;
  const count = Math.min(undo.count, UNDO_ID_SLOTS);
  return Array.from(undo.ids.slice(0, count));
}

/**
 * Finds the record slot of a new building (the id search of BuildingAllocate). Without a selected id, the first id
 * whose record is unused and not in the undo list is taken; for a run of contiguous tiles the following
 * contiguous - 1 ids must be unused and not in the undo list too.
 * @param {Object} state city state with buildings
 * @param {number} contiguous run length of the building (0 or 1 for a single slot)
 * @param {Iterable<number> | null} undoIds ids of the undo list, or null
 * @returns {number} the slot id, or 0 when the record table is full
 */
export function findFreeRecordSlot(state, contiguous, undoIds = null) {
  let id = 1;
  let limit = contiguous + 1;
  for (;;) {
    if (recordState(state, id) === BuildingState.Unused && !undoContains(undoIds, id)) {
      if (contiguous <= 1) return id;
      const start = limit + (1 - contiguous);
      if (start >= limit) return id;
      let blocked = false;
      for (let i = start; i < limit && !blocked; i++) {
        if (recordState(state, i) !== BuildingState.Unused || undoContains(undoIds, i)) blocked = true;
      }
      if (!blocked) return id;
    }
    id++;
    limit++;
    if (id >= RECORD_SLOTS) return 0;
  }
}

/**
 * House size (footprint side) of a house kind, from the native size ranges of BuildingAllocate.
 * @param {number} type house BuildingType
 * @returns {number} the house footprint size
 */
function houseFootprintSize(type) {
  if (type >= BuildingType.HouseCrudeHut && type <= BuildingType.HouseSpaciousApartment) return 1;
  if (type >= BuildingType.HouseCommonResidence && type <= BuildingType.HouseFancyResidence) return 2;
  if (type >= BuildingType.HouseCommonManor && type <= BuildingType.HouseStatelyManor) return 3;
  return 4;
}

/**
 * Whether a building kind is a house that this allocator ports.
 * @param {number} kind building kind
 * @returns {boolean} true for the house kinds
 */
export function isPortedHouseKind(kind) {
  return kind >= BuildingType.HouseCrudeHut && kind <= BuildingType.HousePalatialEstate;
}

/**
 * Allocates a house record at a tile (native BuildingAllocate for the house kinds). Writes the state (created),
 * owner, type, size, house size, level, sentiment, risks, tile position and the spawn random fields in the native
 * order, then raises the highest building id. The house population and stock are left to the caller.
 * @param {Object} state city state with buildings, grids, houseModels, gridStart and highestBuildingId
 * @param {number} owner player index
 * @param {number} kind house BuildingType
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} contiguous run length of the footprint (0 for a single slot)
 * @param {number} selected record id to use, or 0 to search for a free slot
 * @param {Iterable<number> | null | undefined} undoIds ids of the undo list; undefined or null reads undoIdsOf(state)
 * @returns {number} the record id, or 0 when no slot is free or the selected record is taken (the data-limit warning
 *   is posted then)
 */
export function allocateHouseRecord(state, owner, kind, x, y, contiguous = 0, selected = 0, undoIds = null) {
  if (!isPortedHouseKind(kind)) {
    throw new Error(`allocateHouseRecord: building kind ${kind} is not ported`);
  }
  const undo = undoIds ?? undoIdsOf(state);
  let id = selected;
  if (!id) {
    id = findFreeRecordSlot(state, contiguous, undo);
  } else if (recordState(state, id) !== BuildingState.Unused || undoContains(undo, id)) {
    id = 0;
  }
  if (!id) {
    // Native failure label: the data-limit warning is posted for a full table and for a taken selected record.
    postCityWarning(state, WARNING_DATA_LIMIT);
    return 0;
  }
  const record = state.buildings[id] ?? (state.buildings[id] = { id });
  const allocation = state.allocation ?? null;
  record.state = BuildingState.Created;
  record.player = owner;
  if (state.city?.allocationReservedId !== undefined) record.reservedId = state.city.allocationReservedId;
  record.buildingType = kind;
  record.size = houseFootprintSize(kind);
  if (allocation) {
    record.serialNumber = allocation.nextSerial;
    allocation.nextSerial += 1;
  }
  record.houseSentiment = NEW_HOUSE_SENTIMENT;
  record.distanceFromEntry = 0;
  record.houseSize = houseFootprintSize(kind);
  record.subtype = kind - BuildingType.HouseCrudeHut;
  record.secondaryResourceModel = WORKSHOP_INPUT_NONE;
  record.resourceId = ResourceId.ResourceNone;
  record.houseCrimeRisk = state.houseModels[record.subtype].crimeBase;
  record.houseMalariaRisk = 0;
  record.housePlagueRisk = 0;
  updateHouseHealth(state, id, 1);
  record.isFireProof = 0;
  const cell = mapTileGridIndex(x, y, state.gridStart);
  record.x = x;
  record.y = y;
  record.gridOffset = cell;
  const random = state.grids?.random?.[cell] ?? 0;
  const value = random & SPAWN_WAIT_MASK;
  record.spawnWaitRandom = value;
  record.walkerRoamDirection = value & ROAM_DIRECTION_MASK;
  record.hasWaterNearby = ringHasWater(state.grids.terrain, cell, record.size);
  if ((state.highestBuildingId ?? 0) <= id) state.highestBuildingId = id;
  return id;
}

/**
 * Starts the serial counter and the highest building id of a new city (native BuildingClearAll, which zeroes the
 * highest id ever and the next building serial). Sets state.allocation to {nextSerial: 0} and state.highestBuildingId
 * to 0; the record table itself is not cleared here.
 * @param {Object} state city state
 * @returns {void}
 */
export function initNewGameAllocation(state) {
  state.allocation = { nextSerial: 0 };
  state.highestBuildingId = 0;
}
