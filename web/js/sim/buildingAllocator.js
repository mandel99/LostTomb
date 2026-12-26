/**
 * Building record allocator for house records (native BuildingAllocate, game/building/Allocation.c). Picks the record
 * slot in the native order (the lowest free slot, or a run of free slots for a multi-tile building), then writes the
 * record fields that houses use. Original owner: game/building/Allocation.c, with the house parts of the allocation
 * definitions (game/building/AllocationDefinitions.c).
 *
 * Only house kinds are ported. Industry, farm, ferry, shrine, statue and other kinds throw, because their
 * resource, link and repair branches: the records of the other kinds are written by allocateBuildingRecord (the ferry
 * landing link stays with ferry.js). The native serial counter is state.allocation.nextSerial
 * (initNewGameAllocation sets it for a new city); when state.allocation is absent it is not written. The reserved id
 * is the allocationReservedId field of the city record (state.city, native players[owner]). The undo list is read from
 * state.undoTimer (undoIdsOf). A full record table posts the data-limit warning (cityWarnings.js). The water-nearby
 * flag uses the perimeter table of the footprint size (native MapPatternHasWater).
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { WorkshopInput } from "./workshopInputIds.js";
import { BuildingField, BuildingState, linkRecordAliases } from "./cityState.js";
import { postCityWarning, WARNING_DATA_LIMIT } from "./cityWarnings.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { updateHouseHealth } from "./disease.js";
import { PERIMETER_TILE_DELTAS } from "./buildingAccess.js";
import { TERRAIN_WATER } from "./shipRouting.js";
import { buildingFireProof, buildingSize } from "./buildingSizes.js";
import { isFloodplainFarm } from "./farmTypes.js";
import { enqueueRepair } from "./shipyardQueue.js";
import { resetBazaarRecord } from "./bazaarStock.js";
import { buildingTypesChanged } from "./recordIndex.js";

/** Number of building record slots of the native table (the allocator fails at this id). */
const RECORD_SLOTS = 4000;
/** Number of entries of the native undo id table (BuildingAllocationUndo ids, 525 entries). */
const UNDO_ID_SLOTS = 525;
/** Workshop input model without a secondary input (native WorkshopInputNone). */
const WORKSHOP_INPUT_NONE = WorkshopInput.None;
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
 * count the native undo count; undoArming.js sets them (without a record the list is empty).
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

/** Orientation byte of a statue: the build rotation is split in an angle and a quarter (native BuildingAllocate). */
const STATUE_QUARTERS = 4;

/**
 * Workshop input models and resources a new record of a kind starts with (the native switch of BuildingAllocate):
 * the resource id, the primary input model (subtype) and the secondary input model. A missing entry keeps the default
 * (no resource, subtype and secondary model unchanged).
 */
const RECORD_KIND_FIELDS = Object.freeze(new Map([
  [BuildingType.GrainFarm, { resourceId: ResourceId.Grain }],
  [BuildingType.LettuceFarm, { resourceId: ResourceId.Lettuce }],
  [BuildingType.PomegranatesFarm, { resourceId: ResourceId.Pomegranates }],
  [BuildingType.FlaxFarm, { resourceId: ResourceId.Flax }],
  [BuildingType.HennaFarm, { resourceId: ResourceId.Henna }],
  [BuildingType.ChickpeasFarm, { resourceId: ResourceId.Chickpeas }],
  [BuildingType.BarleyFarm, { resourceId: ResourceId.Barley }],
  [BuildingType.CattleRanch, { resourceId: ResourceId.Meat, subtype: WorkshopInput.Straw }],
  [BuildingType.FigFarm, { resourceId: ResourceId.Figs }],
  [BuildingType.ReedGatherer, { resourceId: ResourceId.Reeds }],
  [BuildingType.StoneQuarry, { resourceId: ResourceId.PlainStone }],
  [BuildingType.SandstoneQuarry, { resourceId: ResourceId.Sandstone }],
  [BuildingType.LimestoneQuarry, { resourceId: ResourceId.Limestone }],
  [BuildingType.GraniteQuarry, { resourceId: ResourceId.Granite }],
  [BuildingType.GoldMine, { resourceId: ResourceId.Gold }],
  [BuildingType.CopperMine, { resourceId: ResourceId.Copper }],
  [BuildingType.GemstoneMine, { resourceId: ResourceId.Gems }],
  [BuildingType.WoodCutter, { resourceId: ResourceId.Wood }],
  [BuildingType.ClayPit, { resourceId: ResourceId.Clay }],
  [BuildingType.Brewery, { resourceId: ResourceId.Beer, subtype: WorkshopInput.Barley }],
  [BuildingType.Weaver, { resourceId: ResourceId.Linen, subtype: WorkshopInput.Flax }],
  [BuildingType.PapyrusMaker, { resourceId: ResourceId.Papyrus, subtype: WorkshopInput.Reeds }],
  [BuildingType.Brickworks, { resourceId: ResourceId.Bricks, subtype: WorkshopInput.Clay, secondary: WorkshopInput.Straw }],
  [BuildingType.LampMaker, { resourceId: ResourceId.Lamps, subtype: WorkshopInput.Oil, secondary: WorkshopInput.Pottery }],
  [BuildingType.PaintMaker, { resourceId: ResourceId.Paint, subtype: WorkshopInput.Henna }],
  [BuildingType.ChariotMaker, { resourceId: ResourceId.Chariots, subtype: WorkshopInput.Wood }],
  [BuildingType.Weaponsmith, { resourceId: ResourceId.Weapons, subtype: WorkshopInput.Copper }],
  [BuildingType.Jeweler, { resourceId: ResourceId.LuxuryGoods, subtype: WorkshopInput.Gems }],
  [BuildingType.Potter, { resourceId: ResourceId.Pottery, subtype: WorkshopInput.Clay }],
  [BuildingType.CarpentersGuild, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Wood }],
  [BuildingType.ArtisansGuild, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Paint, secondary: WorkshopInput.Clay }],
  [BuildingType.BricklayersGuild, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.None }],
  [BuildingType.StonemasonsGuild, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.None }],
  [BuildingType.Recruiter, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Weapons, secondary: WorkshopInput.Chariots }],
  [BuildingType.Shipwright, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Wood, repairQueue: true }],
  [BuildingType.VillagePalaceUp, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Gold }],
  [BuildingType.TownPalaceUp, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Gold }],
  [BuildingType.CityPalace, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Gold }],
  [BuildingType.Library, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Papyrus }],
  [BuildingType.ScribalSchool, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Papyrus }],
  [BuildingType.Mortuary, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Linen }],
  [BuildingType.SenetHouse, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.Beer }],
  [BuildingType.Zoo, { resourceId: ResourceId.ResourceNone, subtype: WorkshopInput.GameMeat, secondary: WorkshopInput.Straw }],
]));

/** Stock words of a granary record (granary resource stock, the first word is the free space). */
const GRANARY_STOCK_WORDS = 36;
/** Free space a new granary record starts with (native 3200). */
const GRANARY_FREE_SPACE = 3200;
/** Building types whose assigned walker count starts at zero (native list of BuildingAllocate; floodplain farms too). */
const ASSIGNED_WALKER_RESET_TYPES = Object.freeze([
  BuildingType.HuntingLodge, BuildingType.WoodCutter, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild,
  BuildingType.StonemasonsGuild, BuildingType.ArtisansGuild, BuildingType.ReedGatherer, BuildingType.WorkCamp,
]);

/**
 * Orientation byte of a new record: shrines and the upward gatehouse take the build rotation, statues combine the
 * rotation angle with the city orientation (native BuildingAllocate).
 * @param {Object} record the building record
 * @param {number} rotation build rotation (state.buildRotation, 0 when the port has no rotation yet)
 * @param {number} orientation city orientation (state.cityOrientation)
 * @returns {void}
 */
function writeOrientation(record, rotation, orientation) {
  const type = record.buildingType;
  if ((type >= BuildingType.ShrineOsiris && type <= BuildingType.ShrineGod9) || type === BuildingType.GatehouseUp) {
    record.orientation = rotation & 255;
  } else if (type >= BuildingType.SmallStatue && type <= BuildingType.LargeStatue) {
    const angle = rotation % STATUE_QUARTERS;
    let quarter = Math.trunc((rotation + STATUE_QUARTERS) / STATUE_QUARTERS);
    if (quarter >= STATUE_QUARTERS) quarter = 0;
    let value = Math.trunc(orientation / 2) + quarter + 1;
    if (value >= STATUE_QUARTERS) value -= STATUE_QUARTERS;
    record.orientation = ((angle << 4) + value) & 255;
  }
}

/**
 * Allocates a building record of any kind at a tile (native BuildingAllocate). Writes the state (created), owner, type,
 * size, serial, sentiment, house size, subtype, risks, orientation, resource and input models, tile position, spawn
 * random fields, fire proof flag, nearby-water flag and the per-type starting fields, then raises the highest building
 * id. The ferry landing link is made by ferry.js. A shipwright takes a repair queue slot.
 * @param {Object} state city state with buildings, grids, houseModels (houses only), gridStart and highestBuildingId
 * @param {number} owner player index
 * @param {number} kind BuildingType
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} contiguous run length of the footprint (0 for a single slot)
 * @param {number} selected record id to use, or 0 to search for a free slot
 * @param {Iterable<number> | null | undefined} undoIds ids of the undo list; undefined or null reads undoIdsOf(state)
 * @param {Object} [grids] city grids (terrain and random), by default state.grids
 * @returns {number} the record id, or 0 when no slot is free or the selected record is taken (the data-limit warning
 *   is posted then)
 */
export function allocateBuildingRecord(state, owner, kind, x, y, contiguous = 0, selected = 0, undoIds = null,
  grids = state.grids) {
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
  const record = state.buildings[id] ?? (state.buildings[id] = linkRecordAliases({ id }, BuildingField));
  const allocation = state.allocation ?? null;
  record.state = BuildingState.Created;
  record.player = owner;
  if (state.city?.allocationReservedId !== undefined) record.reservedId = state.city.allocationReservedId;
  record.buildingType = kind;
  buildingTypesChanged();
  record.size = buildingSize(kind);
  if (allocation) {
    record.serialNumber = allocation.nextSerial;
    allocation.nextSerial += 1;
  }
  record.houseSentiment = NEW_HOUSE_SENTIMENT;
  record.distanceFromEntry = 0;
  const house = isPortedHouseKind(kind);
  record.houseSize = house ? houseFootprintSize(kind) : 0;
  record.subtype = house ? kind - BuildingType.HouseCrudeHut : WORKSHOP_INPUT_NONE;
  record.secondaryResourceModel = WORKSHOP_INPUT_NONE;
  if (house) {
    record.houseCrimeRisk = state.houseModels?.[record.subtype]?.crimeBase ?? 0;
    record.houseMalariaRisk = 0;
    record.housePlagueRisk = 0;
    updateHouseHealth(state, id, 1);
  } else {
    record.houseCrimeRisk = 0;
  }
  writeOrientation(record, state.buildRotation ?? 0, state.cityOrientation ?? 0);
  const fields = RECORD_KIND_FIELDS.get(kind);
  record.resourceId = fields?.resourceId ?? ResourceId.ResourceNone;
  if (fields?.subtype !== undefined) record.subtype = fields.subtype;
  if (fields?.secondary !== undefined) record.secondaryResourceModel = fields.secondary;
  if (fields?.repairQueue) enqueueRepair(state, id);
  if (kind === BuildingType.Granary || kind === BuildingType.GranaryUp) (record.granaryResourceStored ??= new Array(GRANARY_STOCK_WORDS).fill(0))[0] = GRANARY_FREE_SPACE;
  const cell = mapTileGridIndex(x, y, state.gridStart);
  record.x = x;
  record.y = y;
  record.gridOffset = cell;
  const random = grids?.random?.[cell] ?? 0;
  const value = random & SPAWN_WAIT_MASK;
  record.spawnWaitRandom = value;
  record.walkerRoamDirection = value & ROAM_DIRECTION_MASK;
  record.isFireProof = buildingFireProof(kind);
  record.hasWaterNearby = ringHasWater(grids.terrain, cell, record.size);
  if (kind === BuildingType.Booth || kind === BuildingType.Bandstand || kind === BuildingType.Pavilion) {
    record.bazaarPotterySupply = 0;
    record.bazaarJewelrySupply = 0;
    record.bazaarLinenSupply = 0;
    record.bazaarBeerSupply = 0;
    record.jugglerShowDays = 0;
    record.musicianShowDays = 0;
    record.templeUpgrade = 0;
  }
  if (kind === BuildingType.Bazaar || kind === BuildingType.BazaarUp) {
    /* A new bazaar starts with empty market slots, no demand timers and no buyer fetch slot. */
    resetBazaarRecord(record);
  }
  if (ASSIGNED_WALKER_RESET_TYPES.includes(kind) || isFloodplainFarm(state, id)) record.assignedWalkerCount = 0;
  if ((state.highestBuildingId ?? 0) <= id) state.highestBuildingId = id;
  return id;
}

/**
 * Allocates a house record at a tile (native BuildingAllocate for the house kinds; allocateBuildingRecord does the
 * work). The house population and stock are left to the caller.
 * @param {Object} state city state with buildings, grids, houseModels, gridStart and highestBuildingId
 * @param {number} owner player index
 * @param {number} kind house BuildingType
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} contiguous run length of the footprint (0 for a single slot)
 * @param {number} selected record id to use, or 0 to search for a free slot
 * @param {Iterable<number> | null | undefined} undoIds ids of the undo list; undefined or null reads undoIdsOf(state)
 * @returns {number} the record id, or 0 on failure
 */
export function allocateHouseRecord(state, owner, kind, x, y, contiguous = 0, selected = 0, undoIds = null) {
  if (!isPortedHouseKind(kind)) {
    throw new Error(`allocateHouseRecord: building kind ${kind} is not a house`);
  }
  return allocateBuildingRecord(state, owner, kind, x, y, contiguous, selected, undoIds);
}

/**
 * Clears the building records of a new custom scenario (native BuildingClearAll, called only by the custom scenario
 * setup of game/platform/WindowsCustomScenario.c): every record is zeroed, and the highest id ever and the next
 * serial are 0. The highest building id (a different saved cell) is not touched. A mission start keeps the serial of
 * its saved game (hostConfig.js reads nextBuildingSerial), so it does not call this.
 * @param {Object} state city state with buildings
 * @returns {void}
 */
export function initNewGameAllocation(state) {
  buildingTypesChanged();
  state.buildings = Array.from({ length: RECORD_SLOTS }, (_, id) => ({ id, state: BuildingState.Unused }));
  state.allocation = { nextSerial: 0 };
  state.highestBuildingEver = 0;
}
