/**
 * Formation figures: the recount of every formation's roster, hit points and damage from the live walkers, the soldier
 * totals saved in the formation total chunks, the player military counters, and the soldier strength tick counter.
 *
 * Original owners: game/military/FormationCounts.c (FormationCalculateFigures, the recount run by ArmyUpdateAll before the
 * legion and enemy updates), game/military/ArmyUpdate.c (FormationEnemyUpdate: the counter of the soldier strength update)
 * and game/platform/WindowsSimulation.c (the saved cells of the four totals and of the tick counter).
 *
 * The four totals are the saved formationTotal0..3 chunks: [0] soldiers of the player legions (a charioteer legion adds half
 * its members again), [1] player legions with members, [2] soldiers of enemy companies, [3] enemy companies with members.
 * The strength update the counter triggers is soldierStrength.js (UpdateSoldierStrength). Not ported here: the
 * invasion event data (first formation id, formation count, ignore-soldiers flag) of the enemy update, which the event
 * records of the port do not name.
 */
import { WalkerState } from "../cityState.js";
import { FORMATION_FIELDS, LEGION_WALKER_COUNT } from "./formations.js";
import { SOLDIER_TYPES } from "./soldiers.js";
import { WalkerAction, isDangerousAnimal, isHerdAnimal } from "./combat.js";
import { legionIsOnShip } from "../legionRequests.js";

/** Formation records searched (native loop over 1 to 49). */
const FORMATION_LAST = 49;
/** Formation state of a record in use (FormationStateInUse). */
const FORMATION_IN_USE = 1;
/** Walker direction of a walker that has arrived (WalkerDirectionArrived). */
const DIRECTION_ARRIVED = 8;
/** Enemy soldier walker types (EnemyArcher to EnemyEliteInfantry) and the other types a formation counts. */
const ENEMY_FIRST = 43;
const ENEMY_LAST = 53;
const EGYPTIAN_TYPES = Object.freeze([54, 55, 56]);
const KINGDOM_SOLDIER = 57;
const BEDOUIN_INFANTRY = 99;
/** Value of a member's formationAtRest flag when it stands at its fort. */
const AT_REST = 1;
/** Indexes of the player military counters (PlayerCount in scenario/PlayerRecord.h). */
export const PlayerCount = Object.freeze({
  LegionsReadyOnShip: 0, LegionsReadyOnLand: 1, LegionsOnShip: 5, LegionsOnLand: 6, Legions: 7, LegionsReady: 8, Soldiers: 10,
});
/** Order in which the counters are reset (native resetOrder). */
const RESET_ORDER = Object.freeze([8, 10, 7, 5, 6, 0, 1]);
/** Ticks of the soldier strength counter above which it wraps (native > 4). */
const STRENGTH_TICKS_LIMIT = 4;

/**
 * Wraps a value to the unsigned 16-bit range the native WORD sums keep, as the signed 16-bit value the decoded records hold.
 * @param {number} value the sum
 * @returns {number} the wrapped value
 */
function wrapWord(value) {
  return ((value + 32768) & 65535) - 32768;
}

/**
 * Tells whether a walker counts as a formation member (the native Eligible test): the player soldiers, the enemy
 * soldiers, the kingdom soldier, the herd and dangerous animals, and the Bedouin and Egyptian soldiers.
 * @param {{type: number}} walker walker record
 * @returns {boolean} true for a walker a formation recount counts
 */
export function isFormationMember(walker) {
  const type = walker.type;
  if ((type >= SOLDIER_TYPES.archer && type <= SOLDIER_TYPES.charioteer) || (type >= ENEMY_FIRST && type <= ENEMY_LAST) || type === KINGDOM_SOLDIER) return true;
  if (isHerdAnimal(type) || isDangerousAnimal(type)) return true;
  return type === BEDOUIN_INFANTRY || EGYPTIAN_TYPES.includes(type);
}

/**
 * Clears a formation record to zero in place (the native fill of the whole record), keeping its id.
 * @param {Object} formation decoded record
 * @returns {void}
 */
function clearFormation(formation) {
  for (const field of FORMATION_FIELDS) {
    if (Array.isArray(formation[field.name])) formation[field.name].fill(0);
    else if (field.name in formation) formation[field.name] = 0;
  }
}

/**
 * Rebuilds the roster of every formation from the walkers (first pass of FormationCalculateFigures): member ids in the
 * first free slot, member count, hit point total, damage total and the at-fort flag; sets each member's slot.
 * @param {{formations: Object[], walkers: Object[], walkerTypes?: Object}} state city state
 * @returns {void}
 */
function recountRosters(state) {
  for (let id = 1; id <= FORMATION_LAST; id += 1) {
    const formation = state.formations[id];
    if (!formation) continue;
    formation.memberIds.fill(0);
    formation.memberCount = 0;
    formation.isAtFort = 1;
    formation.damageTotal = 0;
    formation.hitPointsTotal = 0;
  }
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state !== WalkerState.Alive || walker.actionState === WalkerAction.dying || !isFormationMember(walker)) continue;
    const formation = state.formations[walker.formationIndex];
    if (!formation) continue;
    formation.memberCount = (formation.memberCount + 1) & 255;
    formation.hitPointsTotal = wrapWord(formation.hitPointsTotal + (state.walkerTypes?.[walker.type]?.maximumDamage ?? 0));
    formation.damageTotal = wrapWord(formation.damageTotal + walker.damage);
    if (walker.formationAtRest !== AT_REST) formation.isAtFort = 0;
    const slot = formation.memberIds.indexOf(0);
    if (slot >= 0 && slot < LEGION_WALKER_COUNT) {
      walker.indexInFormation = slot;
      formation.memberIds[slot] = id;
    }
  }
}

/**
 * Sums the soldier totals (second pass): enemy companies and player legions with members, their soldiers, the arrival
 * flag of each legion (the native member scan is not clamped to the sixteen roster slots; here it is), and the removal of an enemy company without members, which records its invasion event.
 * @param {Object} state city state
 * @param {number[]} totals the four totals, reset and summed in place
 * @returns {{ids: number[], active: boolean[]}} the invasion events of the removed companies, in removal order
 */
function sumTotals(state, totals) {
  totals.fill(0);
  const removed = { ids: [], active: [] };
  for (let id = 1; id <= FORMATION_LAST; id += 1) {
    const formation = state.formations[id];
    if (!formation || formation.state !== FORMATION_IN_USE || formation.herdKind !== 0) continue;
    if (formation.isLegion === 0) {
      if (formation.memberCount !== 0) {
        totals[3] += 1;
        totals[2] += formation.memberCount;
      } else {
        const event = formation.invasionEventId;
        if (!removed.ids.includes(event)) {
          removed.ids.push(event);
          removed.active.push(true);
        }
        clearFormation(formation);
      }
    } else if (formation.memberCount !== 0) {
      formation.allMembersInPlace = 1;
      for (let i = 0; i < formation.memberCount && i < LEGION_WALKER_COUNT; i += 1) {
        const walkerId = formation.memberIds[i];
        if (walkerId !== 0 && state.walkers[walkerId]?.direction !== DIRECTION_ARRIVED) formation.allMembersInPlace = 0;
      }
      totals[1] += 1;
      totals[0] += formation.memberCount;
      if (formation.walkerType === SOLDIER_TYPES.charioteer) totals[0] += formation.memberCount >> 1;
    }
  }
  return removed;
}

/**
 * Resets and rebuilds the player military counters from the legions in use, and clears the removed invasion companies'
 * events that still have a company in use (third pass), then marks the other removed events inactive (last pass).
 * @param {Object} state city state with city.militaryCounts and scenarioEvents
 * @param {{ids: number[], active: boolean[]}} removed the removed companies' events
 * @returns {void}
 */
function updateCounters(state, removed) {
  const counts = state.city?.militaryCounts;
  if (counts) for (const index of RESET_ORDER) counts[index] = 0;
  for (let id = 1; id <= FORMATION_LAST; id += 1) {
    const formation = state.formations[id];
    if (!formation || formation.state !== FORMATION_IN_USE) continue;
    if (formation.isLegion === 0) {
      removed.ids.forEach((event, i) => { if (event === formation.invasionEventId) removed.active[i] = false; });
    } else if (counts) {
      const onShip = legionIsOnShip(state, formation);
      counts[PlayerCount.Legions] += 1;
      counts[onShip ? PlayerCount.LegionsOnShip : PlayerCount.LegionsOnLand] += 1;
      if (formation.empireService !== 0 && formation.memberCount !== 0) {
        counts[PlayerCount.LegionsReady] += 1;
        counts[onShip ? PlayerCount.LegionsReadyOnShip : PlayerCount.LegionsReadyOnLand] += 1;
      }
      counts[PlayerCount.Soldiers] += formation.memberCount;
    }
  }
  removed.ids.forEach((event, i) => {
    if (removed.active[i] && event >= 0 && event < (state.scenarioEvents?.length ?? 0)) state.scenarioEvents[event].isActive = 0;
  });
}

/**
 * Recounts the formations from the walkers (FormationCalculateFigures) and stores the totals in state.formationTotals.
 * @param {{formations?: Object[], walkers?: Object[], formationTotals?: number[]}} state city state; the totals are created at zero
 * @returns {void}
 */
export function calculateFigures(state) {
  if (!state.formations || !state.walkers) return;
  recountRosters(state);
  state.formationTotals ??= [0, 0, 0, 0];
  const removed = sumTotals(state, state.formationTotals);
  updateCounters(state, removed);
}

/**
 * Counts the soldier strength ticks of the enemy update (FormationEnemyUpdate): nothing counts while no enemy company has
 * members; otherwise the counter wraps to zero after four ticks and the strength update runs (hook, when supplied).
 * @param {{formationTotals?: number[], soldierStrengthTicks?: number, soldierHooks?: {updateSoldierStrength?: Function}}} state city state
 * @returns {void}
 */
export function stepSoldierStrengthTicks(state) {
  if (!state.formationTotals || state.formationTotals[3] < 1) return;
  state.soldierStrengthTicks = (state.soldierStrengthTicks ?? 0) + 1;
  if (state.soldierStrengthTicks > STRENGTH_TICKS_LIMIT) {
    state.soldierStrengthTicks = 0;
    state.soldierHooks?.updateSoldierStrength?.(state);
  }
}
