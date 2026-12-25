/**
 * Recruiting of legion soldiers at a fort (LegionOrders.c FormationUpdateRecruitType, RecruitmentLive.c
 * RecruiterCreateSoldierLive): the recruit type a legion asks for from its fort, the legion that a new recruit joins,
 * the weapon that the recruit consumes and the legion strength after a recruit. The walker creation, the academy and
 * road routing are not here; the caller creates the walker and sets its action state.
 * Original owners: game/military/LegionOrders.c, game/military/RecruitmentLive.c, game/core/IntegerRoundUp.c.
 */
import { SOLDIER_TYPES, SoldierAction } from "./soldiers.js";
import { BuildingState } from "../cityState.js";
import { createWalkerRecord, findRoadAccess, spawnedRecord } from "../walkerSpawn.js";
import { BuildingType, buildingGroupIndex } from "../buildMenu.js";

/** Recruit type numbers of a legion (LegionRecruitType in FormationIds.h). */
export const LegionRecruit = Object.freeze({ None: 0, Archers: 1, Infantry: 2, Charioteers: 3 });
/** Number of formation records searched for a legion that wants a recruit (native loop over 1 to 49). */
const RECRUIT_RECORD_COUNT = 49;
/** Initial search distance of a recruit (the native value 10000). */
const FAR_DISTANCE = 10000;
/** Weapon stock consumed by one recruit. */
const WEAPON_COST = 100;
/** Strength below which a training bonus of exactly this value raises the legion strength (native rule). */
const LOW_STRENGTH = 25;
/** Training bonus that triggers the low-strength rule. */
const TRAINING_BONUS = 25;
/** Maximum strength of a legion. */
const MAX_STRENGTH = 100;

/**
 * Integer division rounded up, as Int32DivideRoundUp: truncates, then adds one for a remainder; a zero divisor gives 0.
 * @param {number} value dividend
 * @param {number} divisor divisor
 * @returns {number} the rounded quotient
 */
export function divideRoundUp(value, divisor) {
  if (divisor === 0) return 0;
  let result = Math.trunc(value / divisor);
  if (value % divisor !== 0) result += 1;
  return result;
}

/**
 * Sets the recruit type that a legion asks from its fort (FormationUpdateRecruitType). A legion below its maximum
 * takes the type of the fort; a legion above its maximum dismisses its last members and recounts its figures.
 * @param {{isAtFort: number, cursedBySeth: number, memberCount: number, maximumWalkers: number, memberIds: number[], recruitType: number}} legion legion record, updated in place
 * @param {{subtype: number}} fort the fort building of the legion
 * @param {Object[]} walkers walker records, indexed by id; dismissed members get the dismissed action
 * @param {Function} [recountFigures] called after members were dismissed
 */
export function updateRecruitType(legion, fort, walkers, recountFigures) {
  legion.recruitType = LegionRecruit.None;
  if (legion.isAtFort === 0 || legion.cursedBySeth !== 0) return;
  if (legion.memberCount === legion.maximumWalkers) return;
  if (legion.memberCount < legion.maximumWalkers) {
    if (fort.subtype === SOLDIER_TYPES.charioteer) legion.recruitType = LegionRecruit.Charioteers;
    if (fort.subtype === SOLDIER_TYPES.archer) legion.recruitType = LegionRecruit.Archers;
    if (fort.subtype === SOLDIER_TYPES.infantry) legion.recruitType = LegionRecruit.Infantry;
    return;
  }
  let excess = legion.memberCount - legion.maximumWalkers;
  for (let index = legion.memberIds.length - 1; index >= 0; index -= 1) {
    const walkerId = legion.memberIds[index];
    if (walkerId > 0) {
      walkers[walkerId].actionState = SoldierAction.dismissed;
      excess -= 1;
      if (excess < 1) break;
    }
  }
  if (recountFigures) recountFigures();
}

/**
 * Chooses the legion that a fort recruits into (RecruiterCreateSoldierLive): the highest recruit type first, then
 * the nearest fort. Charioteers need secondary weapon stock and infantry need the main weapon stock.
 * @param {Object[]} formations formation records, index 0 unused
 * @param {{x: number, y: number, storedAmount: number, secondaryInputStock: number}} building the recruiting fort
 * @param {Object[]} buildings building records, indexed by id
 * @returns {number} formation id of the chosen legion, or 0 when none wants a recruit
 */
export function chooseRecruitLegion(formations, building, buildings) {
  const noMainStock = building.storedAmount <= 0;
  const noSecondaryStock = building.secondaryInputStock <= 0;
  let best = 0;
  let bestType = 0;
  let bestDistance = FAR_DISTANCE;
  for (let id = 1; id <= RECRUIT_RECORD_COUNT; id += 1) {
    const f = formations[id];
    if (!f || f.state !== BuildingState.InUse || f.isLegion === 0 || f.requestEventId >= 0) continue;
    const type = f.recruitType;
    if (type <= LegionRecruit.None || f.shipWalkerId !== 0) continue;
    if (type === LegionRecruit.Charioteers && noSecondaryStock) continue;
    if (type === LegionRecruit.Infantry && noMainStock) continue;
    const fort = buildings[f.buildingId];
    const dx = Math.abs(building.x - fort.x);
    const dy = Math.abs(building.y - fort.y);
    const distance = Math.max(dx, dy);
    if (type > bestType || (type === bestType && distance < bestDistance)) {
      best = id;
      bestType = type;
      bestDistance = distance;
    }
  }
  return best;
}

/**
 * Takes the weapon a new recruit of the given walker type uses from the fort stock (RecruiterCreateSoldierLive):
 * charioteers take from the secondary stock and infantry from the main stock, each only while it is above zero.
 * @param {{storedAmount: number, secondaryInputStock: number}} building the recruiting fort, updated in place
 * @param {number} walkerType walker type of the recruit
 */
export function consumeRecruitWeapon(building, walkerType) {
  if (walkerType === SOLDIER_TYPES.charioteer && building.secondaryInputStock > 0) {
    building.secondaryInputStock -= WEAPON_COST;
  } else if (walkerType === SOLDIER_TYPES.infantry && building.storedAmount > 0) {
    building.storedAmount -= WEAPON_COST;
  }
}

/**
 * Sets the legion strength after a recruit joins (RecruiterCreateSoldierLive): the average over the members, with
 * the training bonus, capped at the maximum strength.
 * @param {{strength: number, memberCount: number}} legion legion record, updated in place
 * @param {number} bonus training bonus of the academy (0 without one, 25 for a trained recruit)
 */
export function updateStrengthAfterRecruit(legion, bonus) {
  const members = legion.memberCount;
  const strength = legion.strength;
  if (strength < LOW_STRENGTH && bonus === TRAINING_BONUS) {
    legion.strength = divideRoundUp((members - 1) * strength + TRAINING_BONUS, members);
  } else {
    const rounded = divideRoundUp((2 * members - 1) * strength + bonus, 2 * members);
    legion.strength = rounded < MAX_STRENGTH ? rounded : MAX_STRENGTH;
  }
}

/** Terrain usage of a recruit that walks to its academy (TerrainUsageSoldier, TerrainUsageIds.h). */
const TERRAIN_USAGE_SOLDIER = 10;
/** Direction of a newly created recruit (WalkerDirectionTop). */
const DIRECTION_TOP = 0;
/** Map grid row width in tiles (the native grid stride, 228). */
const GRID_WIDTH = 228;

/** Distance that no academy reaches (native AcademyNoDistance). */
const ACADEMY_NO_DISTANCE = 10000;
/** The three military academy types. */
const ACADEMY_TYPES = Object.freeze([BuildingType.MilitaryAcademy, BuildingType.MilitaryAcademy2,
  BuildingType.MilitaryAcademy3]);
/** God index of Seth (BuildingGroupIndex). */
const SETH = 3;
/** Training bonus of a recruit with and without an academy, and with the temple complex of Seth. */
const ACADEMY_BONUS = 25;
const SETH_ACADEMY_BONUS = 35;
const SETH_BONUS = 10;

/**
 * The closest fully staffed military academy to the fort of a legion (native FindClosestAcademy): the larger of the
 * two axis distances decides, the first academy wins a tie.
 * @param {Object} state city state with buildings, buildingModels and formations
 * @param {number} formationId legion index
 * @param {{distanceX?: number, distanceY?: number}} [scratch] receives the axis distances of every staffed academy
 *   that is checked, the last one wins (native distanceX and distanceY globals)
 * @returns {number} the academy building id, or 0
 */
export function findClosestAcademy(state, formationId, scratch = null) {
  const fort = state.buildings[state.formations[formationId].buildingId];
  let bestId = 0;
  let bestDistance = ACADEMY_NO_DISTANCE;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !ACADEMY_TYPES.includes(b.buildingType)) continue;
    if (b.numWorkers < (state.buildingModels?.[b.buildingType]?.laborers ?? 0)) continue;
    const dx = Math.abs(fort.x - b.x);
    const dy = Math.abs(fort.y - b.y);
    if (scratch) {
      scratch.distanceX = dx;
      scratch.distanceY = dy;
    }
    const distance = dx >= dy ? dx : dy;
    if (distance < bestDistance) {
      bestDistance = distance;
      bestId = id;
    }
  }
  return bestId;
}

/**
 * Strength bonus of a new recruit (native training bonus of the host): 25 with an academy, none without; with a temple
 * complex of Seth 35 and 10.
 * @param {Object} state city state with buildings and city (templeComplexPlaced, templeComplexBuildingId)
 * @param {number} academy academy building id, or 0
 * @returns {number} the bonus
 */
export function recruitTrainingBonus(state, academy) {
  const city = state.city;
  if (city?.templeComplexPlaced && buildingGroupIndex(state.buildings[city.templeComplexBuildingId]) === SETH) {
    return academy ? SETH_ACADEMY_BONUS : SETH_BONUS;
  }
  return academy ? ACADEMY_BONUS : 0;
}

/**
 * Creates the recruit of a fort (native RecruiterCreateSoldierLive): picks the legion, creates the soldier at the fort
 * road, consumes the weapon, sends the recruit to the closest academy with road access or to the legion, recounts the
 * formations and raises the legion strength with the training bonus. Walker creation uses the road access of the fort
 * (MapHasRoadAccess). The recount (FormationCalculateFigures) is the host's recountFigures hook (state.recruitHooks);
 * the other hooks replace the academy search and the training bonus in tests.
 * Original owner: game/military/RecruitmentLive.c (RecruiterCreateSoldierLive).
 * @param {Object} state city state with formations, buildings, grids, walkers and mapOrigin
 * @param {number} buildingId fort building id
 * @param {{findAcademy?: (formationId: number) => number, trainingBonus?: (academy: number) => number,
 *   recountFigures?: () => void}} hooks academy lookup, training bonus of an academy (0 without one), and the figure recount
 * @returns {number} 1 when a recruit was created, 0 otherwise
 */
export function createRecruitSoldier(state, buildingId, hooks = {}) {
  const building = state.buildings[buildingId];
  const origin = state.mapOrigin ?? 0;
  const best = chooseRecruitLegion(state.formations, building, state.buildings);
  let academy = 0;
  if (best !== 0) {
    const legion = state.formations[best];
    const at = findRoadAccess(state.grids, building, origin, state) ?? { x: building.x, y: building.y };
    const id = createWalkerRecord(state, { owner: building.player ?? 0, type: legion.walkerType, x: at.x, y: at.y,
      direction: DIRECTION_TOP, maxRoamLength: 0 });
    // The native step does not test the new id: with a full walker table it writes the unused record zero.
    const recruit = spawnedRecord(state, id);
    recruit.formationIndex = best;
    recruit.formationAtRest = 1;
    consumeRecruitWeapon(building, legion.walkerType);
    academy = hooks.findAcademy ? hooks.findAcademy(best) : findClosestAcademy(state, best);
    if (!academy) {
      recruit.actionState = SoldierAction.joiningLegion;
    } else {
      const place = findRoadAccess(state.grids, state.buildings[academy], origin, state);
      if (!place) {
        recruit.actionState = SoldierAction.returningToRest;
      } else {
        recruit.terrainUsage = TERRAIN_USAGE_SOLDIER;
        recruit.actionState = SoldierAction.goingToAcademy;
        recruit.destinationX = place.x;
        recruit.destinationY = place.y;
        recruit.destinationGridOffset = origin + place.y * GRID_WIDTH + place.x;
      }
    }
  }
  if (hooks.recountFigures) hooks.recountFigures();
  const bonus = hooks.trainingBonus ? hooks.trainingBonus(academy) : recruitTrainingBonus(state, academy);
  if (best === 0) return 0;
  updateStrengthAfterRecruit(state.formations[best], bonus);
  return 1;
}
