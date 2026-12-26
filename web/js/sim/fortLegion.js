/**
 * The legion of a new fort: placing a fort creates its formation, its standard bearer and its parade ground, and takes over the
 * soldiers a legion of the same kind carried out of the last mission.
 * Original owners: game/building/ConstructionLoad.c (ConstructionPlaceFort), game/military/FormationCreateLive.c
 * (FormationCreateLegionLive), game/military/FormationSpawnLive.c (FormationSpawnMembers) and game/walker/RecordQueries.c
 * (FormationCalculateLegionTotals).
 *
 * Inputs: state.formations (decoded records), state.walkers, state.buildings, state.carriedLegions (the three records of
 * applyMissionRecords: legionId, experience, soldiers) and the kingdom entry and exit of the city record.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { WalkerDirection } from "./walkers.js";
import { createWalkerRecord, spawnedRecord } from "./walkerSpawn.js";
import { FormationLayout } from "./military/formationIds.js";
import { SoldierAction, SOLDIER_TYPES, STANDARD_BEARER_TYPE } from "./military/soldiers.js";
import { calculateFigures } from "./military/formationFigures.js";
import { legionCitizenRouteNoFerry } from "./legionRoute.js";
import { LEGION_WALKER_COUNT } from "./military/formations.js";
import { buildingTypesChanged } from "./recordIndex.js";

/** Walker actions whose position does not place the legion: on a ferry, waiting for one, joining a legion (also from an academy). */
const NOT_PLACE_ACTIONS = new Set([6, 7, SoldierAction.joiningLegion, 23]);
/** Formations searched (the loops run from the first record to the last of the 50). */
const FORMATION_COUNT = 50;
/** Legion slots of the original (eight ids) and the value of an unused legion id. */
const LEGION_SLOTS = 8;
const NO_LEGION_ID = 255;
/** Starting morale of a new legion. */
const NEW_LEGION_MORALE = 50;
/** Offsets from the fort to the standard of the legion, to the parade ground and to the fallback place of the soldiers. */
const STANDARD_OFFSET = Object.freeze({ dx: 3, dy: -1 });
const GROUND_OFFSET = Object.freeze({ dx: 3, dy: -1 });
const SOLDIER_FALLBACK_OFFSET = Object.freeze({ dx: 4, dy: 1 });
/** Fort kind to the walker type of its soldiers and the index of the carried legion record. */
const FORT_KINDS = Object.freeze({
  [BuildingType.FortCharioteers]: { walkerType: SOLDIER_TYPES.charioteer, saved: 2 },
  [BuildingType.FortArchers]: { walkerType: SOLDIER_TYPES.archer, saved: 1 },
  [BuildingType.FortInfantry]: { walkerType: SOLDIER_TYPES.infantry, saved: 0 },
});

/**
 * Tells whether a building type is a fort kind.
 * @param {number} type BuildingType
 * @returns {boolean} true for the infantry, archer and charioteer forts
 */
export function isFortKind(type) {
  return FORT_KINDS[type] !== undefined;
}

/**
 * Offsets of the parade ground from the fort.
 * @returns {{dx: number, dy: number}} the offsets
 */
export function fortGroundOffset() {
  return GROUND_OFFSET;
}

/**
 * Recounts the legions and moves each legion's place to its first member that is on the map (FormationCalculateLegionTotals).
 * The id of the last legion stays in state.lastLegionId until the next recount (the native cell of the saved chunk): a new
 * fort does not change it.
 * @param {Object} state city state with formations and walkers
 * @returns {void}
 */
export function updateLegionPlaces(state) {
  let last = 0;
  for (let id = 1; id < FORMATION_COUNT; id += 1) {
    const formation = state.formations[id];
    if (!formation || formation.state !== BuildingState.InUse || formation.isLegion === 0) continue;
    last = id;
    if (formation.missileAttackTimeout > 0) continue;
    for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
      const walkerId = formation.memberIds[member];
      if (walkerId === 0) break;
      const walker = state.walkers[walkerId];
      if (walker?.state === WalkerState.Alive && !NOT_PLACE_ACTIONS.has(walker.actionState)) {
        formation.x = walker.x;
        formation.y = walker.y;
        break;
      }
    }
  }
  state.lastLegionId = last;
}

/**
 * Creates the formation of a new fort (FormationCreateLegionLive): the legion id is the first of the eight that no legion and no
 * carried record uses, and the standard bearer is created at the map corner.
 * @param {Object} state city state
 * @param {number} buildingId record id of the fort
 * @returns {number} the formation id, or 0 when no formation is free
 */
export function createLegionFormation(state, buildingId) {
  updateLegionPlaces(state);
  const used = new Array(LEGION_SLOTS).fill(false);
  for (const record of state.carriedLegions ?? []) if (record.legionId < LEGION_SLOTS) used[record.legionId] = true;
  for (let id = 0; id < FORMATION_COUNT; id += 1) {
    const formation = state.formations[id];
    if (formation.state && formation.isLegion === 1) used[formation.legionId] = true;
  }
  let slot = used.indexOf(false);
  if (slot < 0) slot = 0;
  const fort = state.buildings[buildingId];
  for (let id = 1; id < FORMATION_COUNT; id += 1) {
    const formation = state.formations[id];
    if (formation.state) continue;
    const x = fort.x + STANDARD_OFFSET.dx;
    const y = fort.y + STANDARD_OFFSET.dy;
    Object.assign(formation, {
      state: BuildingState.InUse, isLegion: 1, owner: state.currentCity, walkerType: fort.subtype, buildingId,
      layout: FormationLayout.TightLine, morale: NEW_LEGION_MORALE, isAtFort: 1, requestEventId: -1, layoutToggled: 0,
      legionId: slot, x, y, orderX: x, orderY: y, homeX: x, homeY: y, moveOrderTicks: 0, moveOrderActive: 0,
    });
    const walkerId = createWalkerRecord(state, { type: STANDARD_BEARER_TYPE, x: 0, y: 0, direction: WalkerDirection.top, owner: fort.player, maxRoamLength: 0 });
    formation.standardWalkerId = walkerId;
    const bearer = spawnedRecord(state, walkerId);
    bearer.buildingId = buildingId;
    bearer.formationIndex = id;
    return id;
  }
  return 0;
}

/**
 * Adds soldiers to a legion (FormationSpawnMembers): each enters at the kingdom entry when it can reach the legion's place on foot,
 * else at the exit, else at the fallback place. The native loop runs for every soldier asked for, also with a full walker table.
 * @param {Object} state city state with the city record
 * @param {number} count number of soldiers
 * @param {number} formationId the legion's formation id
 * @param {{x: number, y: number}} fallback where the soldiers enter when neither kingdom door reaches the legion
 * @returns {void}
 */
export function spawnLegionMembers(state, count, formationId, fallback) {
  const formation = state.formations[formationId];
  const fort = state.buildings[formation.buildingId];
  const city = state.city;
  for (let left = count; left > 0; left -= 1) {
    let at = { x: city.kingdomEntryX, y: city.kingdomEntryY };
    if (!legionCitizenRouteNoFerry(state, at.x, at.y, formation.x, formation.y)) {
      at = { x: city.kingdomExitX, y: city.kingdomExitY };
      if (!legionCitizenRouteNoFerry(state, at.x, at.y, formation.x, formation.y)) at = fallback;
    }
    const id = createWalkerRecord(state, { type: formation.walkerType, x: at.x, y: at.y, direction: WalkerDirection.top, owner: fort.player, maxRoamLength: 0 });
    const walker = spawnedRecord(state, id);
    walker.formationIndex = formationId;
    walker.formationAtRest = 1;
    walker.actionState = JOINING_ACTION;
  }
  calculateFigures(state);
}

/** Action state of a soldier that has just entered for its legion (the value the original writes). */
const JOINING_ACTION = 16;

/**
 * The legion part of placing a fort (ConstructionPlaceFort, creating branch): the formation, the walker type of the fort, the
 * soldiers a legion of the same kind carried over, and the record of the parade ground.
 * @param {Object} state city state with formations, walkers, buildings and carriedLegions
 * @param {number} fortId record id of the new fort
 * @param {Function} allocateGround callback taking the map tile of the ground and returning its record id (0 when none is free)
 * @returns {number} the record id of the parade ground, or 0 when none could be made
 */
export function createFortLegion(state, fortId, allocateGround) {
  const fort = state.buildings[fortId];
  const kind = FORT_KINDS[fort.buildingType];
  // The menu sorts of a fort only pick the soldiers; the record is a plain fort (ConstructionCommit allocates Fort).
  fort.buildingType = BuildingType.Fort;
  buildingTypesChanged();
  const formationId = createLegionFormation(state, fortId);
  fort.prevPartBuildingId = 0;
  fort.formationId = formationId;
  fort.subtype = kind.walkerType;
  const formation = state.formations[formationId];
  const carried = state.carriedLegions?.[kind.saved];
  formation.walkerType = kind.walkerType;
  if (carried && carried.soldiers) {
    formation.legionId = carried.legionId;
    spawnLegionMembers(state, carried.soldiers, formationId, { x: fort.x + SOLDIER_FALLBACK_OFFSET.dx, y: fort.y + SOLDIER_FALLBACK_OFFSET.dy });
    formation.strength = (carried.experience << 16) >> 16;
    Object.assign(carried, { experience: -1, soldiers: 0, legionId: NO_LEGION_ID });
  }
  const groundId = allocateGround({ x: fort.x + GROUND_OFFSET.dx, y: fort.y + GROUND_OFFSET.dy });
  if (groundId > 0) {
    const ground = state.buildings[groundId];
    ground.formationId = formationId;
    ground.prevPartBuildingId = fortId;
    fort.nextPartBuildingId = groundId;
    ground.nextPartBuildingId = 0;
  }
  return groundId;
}
