/**
 * Planning and update of the invading enemy companies (ArmyUpdate.c: FormationEnemyUpdate, UpdateEnemy, PlanArmy, Flee;
 * EnemyQueries.c: GetMaximumSoldierStrength, SetEnemyTargetBuilding, ResetEnemyWalkers). Once per tick the first company of
 * an invasion plans the destination of the whole army: the strongest Roman soldier spot near the company, otherwise the
 * best target building of the attack priority list. Every company then takes that destination, runs its halt, regroup and
 * advance timers (enemyArmyTiming.js) and its walkers follow the company destination (soldierTick.js).
 *
 * The tick ends with the default destination of formation record 0 (setEnemyDestination, FormationSetEnemyDestination
 * with id 0, which also refills the shared distance grid). That record is the native city guards record that the tower
 * sentry reads for its alert (natives.js).
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { gridOffsetOf } from "../migration.js";
import { nonnegativeDistancesFrom, weightedDistancesFrom } from "../routeSearch.js";
import { crtRandomNext, createCrtRandom } from "../random.js";
import { setEnemiesFleeing } from "./enemyFlee.js";
import { invasionArmy, beginEnemyArmyTick } from "./armyUpdate.js";
import { stepEnemyCycleTimers } from "./enemyArmyTiming.js";
import { enemyMoveTo } from "../herdUpdate.js";
import { ARMY_REGROUP_OFFSETS, ARMY_ATTACK_TARGETS, ATTACK_LIST_LENGTH } from "./enemyPlanTables.js";

/** Width of the map grid rows and the number of formation records. */
const GRID_STRIDE = 228;
/** Largest formation record id (ArmyFormationCount - 1). */
const LAST_FORMATION = 49;
/** Members of one formation record. */
const MEMBER_COUNT = 16;
/** Walker action states used by the army tick (WalkerActionIds.h). */
const Action = Object.freeze({ fleeing: 3, corpse: 4, attack: 5, regrouping: 9 });
/** Walker types of the player soldiers: archer to charioteer (WalkerTypeIds.h). */
const SOLDIER_TYPE_FIRST = 11;
const SOLDIER_TYPE_LAST = 13;
/** Walker type of the enemy archer, which is not counted in the soldier balance test. */
const ARCHER_TYPE = 11;
/** Radii of the soldier strength search around a company: close and far. */
const NEAR_RADIUS = 16;
const FAR_RADIUS = 32;
/** Step limit of the weighted distance fill of the planning. */
const PLAN_FILL_LIMIT = 100000;
/** Ticks without a target after which the company loses its morale (native 48). */
const NO_TARGET_LIMIT = 48;
/** Ticks of a company before its stance timers run and before the enemies may leave. */
const WAIT_BEFORE_LEAVE = 45;
/** Recent fight ticks after a member fights a soldier. */
const RECENT_FIGHT_TICKS = 6;
/** Attack type that chooses one of the four lists at random, and the number of lists. */
const ATTACK_TYPE_RANDOM = 4;
const ATTACK_LIST_MASK = 3;
/** Start distance of the target search (native 10000) and the number of regroup companies per orientation. */
const TARGET_START_DISTANCE = 10000;
const REGROUP_COMPANIES = 20;
const REGROUP_ORIENTATIONS = 4;

/**
 * Grid index of a map tile.
 * @param {Object} state city state
 * @param {number} x column
 * @param {number} y row
 * @returns {number} grid index
 */
function tileOf(state, x, y) {
  return gridOffsetOf(x, y, state.mapOrigin ?? state.gridStart ?? 0);
}

/**
 * Finds the tile with the highest Roman soldier strength within a radius that the last distance fill reached
 * (native GetMaximumSoldierStrength).
 * @param {Object} state city state with soldierStrength and mapWidth, mapHeight
 * @param {Int32Array} reach shared distance grid of the last fill
 * @param {number} x company column
 * @param {number} y company row
 * @param {number} radius search radius
 * @returns {{x: number, y: number} | null} the strongest tile, or null when none has strength
 */
export function maximumSoldierStrength(state, reach, x, y, radius) {
  const strength = state.soldierStrength;
  if (!strength) return null;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  const xMin = Math.max(0, x - radius);
  const yMin = Math.max(0, y - radius);
  const xMax = Math.min((state.mapWidth ?? GRID_STRIDE) - 1, x + radius);
  const yMax = Math.min((state.mapHeight ?? GRID_STRIDE) - 1, y + radius);
  let best = 0;
  let bestX = x;
  let bestY = y;
  for (let yy = yMin; yy <= yMax; yy += 1) {
    for (let xx = xMin; xx <= xMax; xx += 1) {
      const grid = origin + yy * GRID_STRIDE + xx;
      if (reach[grid] > 0 && strength[grid] > best) {
        best = strength[grid];
        bestX = xx;
        bestY = yy;
      }
    }
  }
  return best > 0 ? { x: bestX, y: bestY } : null;
}

/**
 * One pass of the target search over all buildings in use (native FindTarget): a building counts when no Roman soldier
 * strength covers its tile, it is reached, and its type is in the list; a type earlier in the list beats a later one, and of
 * the same position the nearer building wins.
 * @param {Object} state city state with buildings, soldierStrength
 * @param {Int32Array} reach shared distance grid
 * @param {Object} f the company
 * @param {ArrayLike<number>} types the list of building types
 * @param {number} offset first entry of the list
 * @param {{index: number, distance: number, id: number}} best best target so far, updated
 * @returns {void}
 */
function findTarget(state, reach, f, types, offset, best) {
  const strength = state.soldierStrength;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || (strength?.[b.gridOffset] ?? 0) !== 0 || reach[b.gridOffset] <= 0) continue;
    for (let i = 0; i <= best.index && i < ATTACK_LIST_LENGTH; i += 1) {
      const type = types[offset + i];
      if (type === 0) break;
      if (b.buildingType !== type) continue;
      const distance = Math.max(Math.abs(f.x - b.x), Math.abs(f.y - b.y));
      if (i < best.index) {
        best.index = i;
        best.distance = distance;
        best.id = id;
      } else if (distance < best.distance) {
        best.distance = distance;
        best.id = id;
      }
      break;
    }
  }
}

/**
 * Chooses the target building of a company and sets its destination (native SetEnemyTargetBuilding): a reach distance
 * fill from the company, then the priority list of its attack type (a random list for the random type), then the fallback list.
 * A storage yard is entered one column to the east and its building id is one higher.
 * @param {Object} state city state with buildings, grids, formations
 * @param {number} id company id
 * @returns {boolean} true when a target was found
 */
export function setEnemyTargetBuilding(state, id) {
  const f = state.formations[id];
  let kind = f.attackType;
  if (kind === ATTACK_TYPE_RANDOM) {
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    kind = crtRandomNext(state.crtRandom) & ATTACK_LIST_MASK;
  }
  const reach = nonnegativeDistancesFrom(state.grids, tileOf(state, f.x, f.y), state);
  if (!reach) return false;
  const best = { index: ATTACK_LIST_LENGTH, distance: TARGET_START_DISTANCE, id: 0 };
  findTarget(state, reach, f, ARMY_ATTACK_TARGETS, kind * ATTACK_LIST_LENGTH, best);
  if (best.id <= 0) {
    findTarget(state, reach, f, ARMY_ATTACK_TARGETS, ATTACK_LIST_LENGTH * ATTACK_LIST_MASK + ATTACK_LIST_LENGTH, best);
    if (best.id <= 0) return false;
  }
  const b = state.buildings[best.id];
  if (b.buildingType === BuildingType.StorageYard || b.buildingType === BuildingType.StorageYardUp) {
    f.destinationX = b.x + 1;
    f.destinationY = b.y;
    f.destinationBuildingId = best.id + 1;
  } else {
    f.destinationX = b.x;
    f.destinationY = b.y;
    f.destinationBuildingId = best.id;
  }
  return true;
}

/**
 * Puts the walkers of a company back into the regroup action (native ResetEnemyWalkers) unless they attack or are corpses.
 * @param {Object} state city state with formations and walkers
 * @param {number} id company id
 * @returns {void}
 */
export function resetEnemyWalkers(state, id) {
  const f = state.formations[id];
  for (let i = 0; i < MEMBER_COUNT; i += 1) {
    const walker = f.memberIds[i] > 0 ? state.walkers[f.memberIds[i]] : null;
    if (walker && walker.actionState !== Action.attack && walker.actionState !== Action.corpse) {
      walker.actionState = Action.regrouping;
      walker.waitTicks = 0;
    }
  }
}

/**
 * Sends the members of a company fleeing (native Flee): those that do not fight or lie dead flee and leave the slot chain.
 * @param {Object} state city state with walkers and optional soldierHooks
 * @param {Object} f the company
 * @returns {void}
 */
function fleeCompany(state, f) {
  for (let n = 0; n < MEMBER_COUNT; n += 1) {
    const walker = state.walkers[f.memberIds[n]];
    if (!walker) continue;
    if (walker.actionState !== Action.attack && walker.actionState !== Action.corpse && walker.actionState !== Action.fleeing) {
      walker.actionState = Action.fleeing;
      state.soldierHooks?.detachSlot?.(state, walker);
    }
  }
}

/**
 * Chooses the destination of a whole army once per tick from its first company (native PlanArmy). Without a Roman strength
 * spot nearby (or when the soldiers are ignored) the army marches to a target building; a strong Roman spot within 16
 * tiles becomes the destination directly.
 * @param {Object} state city state
 * @param {Object} f first company of the army
 * @param {number} id company id
 * @param {Object} army army view of the invasion event
 * @returns {number} the Roman distance 0, 1 or 2
 */
function planArmy(state, f, id, army) {
  army.firstFormationId = id;
  army.homeX = f.x;
  army.homeY = f.y;
  army.layout = f.layout;
  let romanDistance = 0;
  const reach = weightedDistancesFrom(state.grids, tileOf(state, f.x, f.y), PLAN_FILL_LIMIT, state);
  let spot = null;
  if (reach) {
    spot = maximumSoldierStrength(state, reach, f.x, f.y, NEAR_RADIUS);
    if (spot) romanDistance = 1;
    else if (maximumSoldierStrength(state, reach, f.x, f.y, FAR_RADIUS)) romanDistance = 2;
  }
  if (army.ignoreSoldiers !== 0) {
    romanDistance = 0;
  } else if (romanDistance === 1) {
    army.destinationX = spot.x;
    army.destinationY = spot.y;
    army.destinationBuildingId = 0;
    return romanDistance;
  }
  if (setEnemyTargetBuilding(state, id)) {
    f.ticksWithoutTarget = 0;
  } else {
    f.ticksWithoutTarget += 1;
    if (f.ticksWithoutTarget > NO_TARGET_LIMIT) f.monthsLowMorale = 1;
  }
  army.destinationX = f.destinationX;
  army.destinationY = f.destinationY;
  army.destinationBuildingId = f.destinationBuildingId;
  return romanDistance;
}

/**
 * Sets the recent fight timer of a company when a member fights a living soldier of the player.
 * @param {Object} state city state with walkers
 * @param {Object} f the company
 * @returns {void}
 */
function markRecentFight(state, f) {
  for (let n = 0; n < MEMBER_COUNT; n += 1) {
    const walker = state.walkers[f.memberIds[n]];
    if (!walker || walker.actionState !== Action.attack) continue;
    const opponent = state.walkers[walker.opponentId];
    if (opponent && opponent.state === WalkerState.Alive && opponent.actionState !== Action.corpse
      && opponent.type >= SOLDIER_TYPE_FIRST && opponent.type <= SOLDIER_TYPE_LAST) {
      f.recentFight = RECENT_FIGHT_TICKS;
    }
  }
}

/**
 * Runs one invading company of the army tick (native UpdateEnemy).
 * @param {Object} state city state with formations, walkers, formationTotals, scenarioEvents
 * @param {Object} f the company
 * @param {number} id company id
 * @param {{romanDistance: number}} shared Roman distance carried from company to company, as the native local does
 * @returns {void}
 */
function updateEnemy(state, f, id, shared) {
  let army = invasionArmy(state.scenarioEvents, f.invasionEventId);
  if (!army) return;
  const totals = state.formationTotals;
  if (totals[0] * 2 < totals[2] && f.walkerType !== ARCHER_TYPE) army.ignoreSoldiers = 1;
  if (f.missileFired !== 0) f.missileFired -= 1;
  if (f.missileAttackTimeout !== 0) f.missileAttackTimeout -= 1;
  if (f.recentFight !== 0) f.recentFight -= 1;
  if ((state.city?.soldiers ?? 0) <= 0) {
    f.recentFight = 0;
    f.missileAttackTimeout = 0;
    f.missileFired = 0;
  }
  markRecentFight(state, f);
  if (f.monthsVeryLowMorale !== 0 || f.monthsLowMorale !== 0) {
    fleeCompany(state, f);
    return;
  }
  const leader = f.memberIds[0] !== 0 ? state.walkers[f.memberIds[0]] : null;
  if (leader && leader.state === WalkerState.Alive) {
    f.x = leader.x;
    f.y = leader.y;
  }
  army = invasionArmy(state.scenarioEvents, f.invasionEventId);
  if (army.firstFormationId === 0) shared.romanDistance = planArmy(state, f, id, army);
  f.enemyLegionIndex = army.formationCount;
  army.formationCount += 1;
  f.waitTicks += 1;
  f.destinationX = army.destinationX;
  f.destinationY = army.destinationY;
  f.destinationBuildingId = army.destinationBuildingId;
  const stance = stepEnemyCycleTimers(f, army, shared.romanDistance, () => resetEnemyWalkers(state, id));
  if (f.waitTicks > WAIT_BEFORE_LEAVE) setEnemiesFleeing(state);
  if (stance.halt) {
    f.destinationX = f.x;
    f.destinationY = f.y;
  } else if (stance.attack) {
    const target = f.missileAttackFormationId;
    if (target < 1) {
      f.destinationX = army.destinationX;
      f.destinationY = army.destinationY;
    } else if (state.formations[target].memberCount !== 0) {
      f.destinationX = state.formations[target].x;
      f.destinationY = state.formations[target].y;
    }
  } else if (stance.regroup) {
    const index = (f.enemyLegionIndex + ((f.orientation >> 1) + army.layout * REGROUP_ORIENTATIONS) * REGROUP_COMPANIES) * 2;
    const spot = enemyMoveTo(state, f, id, ARMY_REGROUP_OFFSETS[index] + army.homeX, ARMY_REGROUP_OFFSETS[index + 1] + army.homeY);
    if (spot) {
      f.destinationX = spot.x;
      f.destinationY = spot.y;
    }
  }
}

/** Largest building record id scanned by the destination search (native BuildingRecordCount). */
const BUILDING_RECORD_COUNT = 4000;
/** Distance a destination candidate has to beat (native EnemyStartDistance). */
const ENEMY_START_DISTANCE = 10000;
/** Building types an invading army never picks as its destination (native IsIgnoredEnemyTarget). */
const IGNORED_TARGETS = new Set([
  BuildingType.MissionPost, BuildingType.NativeHut, BuildingType.NativeMeeting, BuildingType.NativeCrops,
  BuildingType.StorageYard, BuildingType.StorageYardUp, BuildingType.Fort,
]);

/**
 * Sets the destination of a company to the reachable building nearest to the meeting point of the natives (native
 * FormationSetEnemyDestination): the shared distance grid is filled from the company and buildings it does not reach are
 * skipped. The destination stays unchanged when no building qualifies.
 * @param {Object} state city state with formations, buildings, grids, cities and mapOrigin
 * @param {number} id formation record id
 * @returns {void}
 */
export function setEnemyDestination(state, id) {
  const f = state.formations?.[id];
  const city = state.cities?.[state.currentCity ?? 0];
  if (!f || !city || !state.grids) return;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  const reach = nonnegativeDistancesFrom(state.grids, gridOffsetOf(f.x, f.y, origin), state);
  if (!reach) return;
  const meetingX = city.meetingPointX ?? 0;
  const meetingY = city.meetingPointY ?? 0;
  let bestId = 0;
  let best = ENEMY_START_DISTANCE;
  const count = Math.min(BUILDING_RECORD_COUNT, state.buildings.length);
  for (let buildingId = 1; buildingId < count; buildingId += 1) {
    const b = state.buildings[buildingId];
    if (!b || b.state !== BuildingState.InUse || IGNORED_TARGETS.has(b.buildingType)) continue;
    if (reach[gridOffsetOf(b.x, b.y, origin)] <= 0) continue;
    const distance = Math.max(Math.abs(meetingX - b.x), Math.abs(meetingY - b.y));
    if (distance < best) {
      bestId = buildingId;
      best = distance;
    }
  }
  if (bestId > 0) {
    f.destinationX = state.buildings[bestId].x;
    f.destinationY = state.buildings[bestId].y;
    f.destinationBuildingId = bestId;
  }
}

/**
 * The enemy part of the army tick (native FormationEnemyUpdate): with enemy figures present every invasion starts the tick
 * unplanned and each company in use is updated in record order.
 * @param {Object} state city state with scenarioEvents, formations, walkers, grids, formationTotals
 * @returns {void}
 */
export function updateEnemyArmies(state) {
  if (!state.scenarioEvents || !state.formations || !state.walkers || !state.grids) return;
  if (!beginEnemyArmyTick(state)) {
    setEnemyDestination(state, 0);
    return;
  }
  const shared = { romanDistance: 0 };
  for (let id = 1; id <= LAST_FORMATION; id += 1) {
    const f = state.formations[id];
    if (f && f.state === BuildingState.InUse && f.isLegion === 0 && f.herdKind === 0) updateEnemy(state, f, id, shared);
  }
  setEnemyDestination(state, 0);
}
