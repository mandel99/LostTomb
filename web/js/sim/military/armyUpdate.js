/**
 * Army tick for the invading enemy companies (ArmyUpdate.c, FormationEnemyUpdate and UpdateEnemy). Each in-use
 * enemy company counts its timers down, takes the stance chosen by the phase timers (enemyArmyTiming.js) and,
 * when it halts, stops on its current tile. Native sources: game/military/ArmyUpdate.c.
 * The full enemy tick of the game (PlanArmy, the walker resets, the regroup and attack moves, the flee of a company
 * without morale) is enemyArmyPlan.js; the helpers here are the shared army views and the timer step. legionUpdate (the player legions)
 * is ported; the positions, morale and regroup of the legions are other natives, not this function.
 * The caller supplies the invasion armies (state.invasionArmies, keyed by invasion event id) and the Roman
 * distance of a company (state.romanDistanceOf(formation)); without both, the step does nothing.
 */
import { isEnemyCompany, LEGION_WALKER_COUNT } from "./formations.js";
import { WalkerState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { stepEnemyCycleTimers } from "./enemyArmyTiming.js";
import { SoldierAction, SOLDIER_TYPES } from "./soldiers.js";
import { FormationLayout } from "./formationIds.js";
import { WalkerAction } from "./combat.js";

/** Formation state of a record in use (BuildingStateInUse) and the count of player legions (records 1 to 6). */
const FORMATION_IN_USE = 1;
const LEGION_COUNT = 6;
/** Recent-fight timer after a member fights (the native value is 6). */
const RECENT_FIGHT_TICKS = 6;

/**
 * Counts down the one-shot timers that the native UpdateEnemy decrements before the phase timers run.
 * @param {{missileFired: number, missileAttackTimeout: number, recentFight: number}} f company record, updated in place
 */
function countDownFightTimers(f) {
  if (f.missileFired !== 0) f.missileFired -= 1;
  if (f.missileAttackTimeout !== 0) f.missileAttackTimeout -= 1;
  if (f.recentFight !== 0) f.recentFight -= 1;
}

/**
 * Runs one enemy company of the army tick: the wait counter, the timers and the halt stop.
 * @param {Object} f company record (formations.js field names), updated in place
 * @param {{layout: number, ignoreSoldiers: number, formationCount: number, destinationX: number,
 *   destinationY: number, destinationBuildingId: number}} army the invasion army of the company
 * @param {number} romanDistance 0, 1 or 2 from the Roman soldiers near the company
 */
export function updateEnemyCompany(f, army, romanDistance) {
  if (f.monthsVeryLowMorale !== 0 || f.monthsLowMorale !== 0) return;
  countDownFightTimers(f);
  f.enemyLegionIndex = army.formationCount;
  army.formationCount += 1;
  f.waitTicks += 1;
  f.destinationX = army.destinationX;
  f.destinationY = army.destinationY;
  f.destinationBuildingId = army.destinationBuildingId;
  const stance = stepEnemyCycleTimers(f, army, romanDistance, () => {});
  if (stance.halt) {
    f.destinationX = f.x;
    f.destinationY = f.y;
  }
}

/** Event type of an invasion and the event slot the native store reserves for the army of every invasion (140). */
const INVASION_EVENT_TYPE = 2;
const INVASION_DATA_SLOT = 140;
/** Army fields and the event record field that stores each of them (ScenarioInvasionData in the event record). */
const ARMY_FIELDS = Object.freeze({
  firstFormationId: "invasionFirstFormationId", homeX: "invasionHomeX", homeY: "invasionHomeY",
  layout: "invasionLayout", destinationX: "invasionDestinationX", destinationY: "invasionDestinationY",
  destinationBuildingId: "invasionDestinationBuildingId", formationCount: "invasionFormationCount",
  ignoreSoldiers: "invasionIgnoreSoldiers",
});

/**
 * Returns the invasion event record of an index (ScenarioInvasionEventAt): the reserved slot is always valid, any
 * other index must name an invasion event inside the table.
 * @param {Object[]} events the scenario event records
 * @param {number} index event index
 * @returns {Object|null} the record, or null
 */
function invasionEventAt(events, index) {
  if (index === INVASION_DATA_SLOT) {
    if (events[INVASION_DATA_SLOT]) return events[INVASION_DATA_SLOT];
    if (!events.reservedInvasion) {
      const slot = { type: INVASION_EVENT_TYPE };
      for (const field of Object.values(ARMY_FIELDS)) slot[field] = 0;
      // The slot lies past the counted events, so the passes over the table must not meet it.
      Object.defineProperty(events, "reservedInvasion", { value: slot });
    }
    return events.reservedInvasion;
  }
  if (index < 0 || index >= events.length) return null;
  return events[index].type === INVASION_EVENT_TYPE ? events[index] : null;
}

/**
 * Returns the army record of an invasion event (InvasionArmy): a view whose fields read and write the event record.
 * @param {Object[]} events the scenario event records
 * @param {number} index event index of the invasion
 * @returns {{firstFormationId: number, homeX: number, homeY: number, layout: number, destinationX: number,
 *   destinationY: number, destinationBuildingId: number, formationCount: number, ignoreSoldiers: number}|null} view
 */
export function invasionArmy(events, index) {
  const event = invasionEventAt(events, index);
  if (!event) return null;
  const view = {};
  for (const [name, field] of Object.entries(ARMY_FIELDS)) {
    Object.defineProperty(view, name, {
      get: () => event[field] ?? 0,
      set: (value) => { event[field] = value; },
    });
  }
  return view;
}

/**
 * Applies the start of the native enemy army tick to the invasion events (the top of FormationEnemyUpdate): without
 * formations of the fourth total the soldiers are no longer ignored; otherwise every invasion starts the tick with
 * no first formation and no counted companies.
 * @param {{scenarioEvents: Object[], formationTotals?: number[]}} state city state
 * @returns {boolean} false when the tick stops after the reset (no enemy figures)
 */
export function beginEnemyArmyTick(state) {
  const events = state.scenarioEvents;
  const idle = (state.formationTotals?.[3] ?? 0) < 1;
  for (const event of events) {
    if (event.type !== INVASION_EVENT_TYPE) continue;
    if (idle) event.invasionIgnoreSoldiers = 0;
    else {
      event.invasionFirstFormationId = 0;
      event.invasionFormationCount = 0;
    }
  }
  return !idle;
}

/**
 * Runs the enemy-company part of the army tick over every formation record of the state (ArmyUpdate.c, FormationEnemyUpdate).
 * The armies are the invasion events of state.scenarioEvents (state.invasionArmies, when given, replaces them).
 * @param {{formations?: Object[], scenarioEvents?: Object[], invasionArmies?: Object<number, Object>,
 *   romanDistanceOf?: (f: Object) => number}} state city state
 */
export function stepEnemyCompanies(state) {
  const formations = state.formations;
  if (!formations || !state.romanDistanceOf || !(state.invasionArmies || state.scenarioEvents)) return;
  if (!state.invasionArmies && !beginEnemyArmyTick(state)) return;
  for (let id = 1; id < formations.length; id += 1) {
    const f = formations[id];
    if (!isEnemyCompany(f)) continue;
    const army = state.invasionArmies ? state.invasionArmies[f.invasionEventId]
      : invasionArmy(state.scenarioEvents, f.invasionEventId);
    if (!army) continue;
    updateEnemyCompany(f, army, state.romanDistanceOf(f));
  }
}

/**
 * Counts one of the one-shot timers of a legion down to zero (the native decrements are skipped at zero).
 * @param {Object} legion legion record, updated in place
 * @param {string} field name of the timer field
 */
function countDown(legion, field) {
  if (legion[field] !== 0) legion[field] -= 1;
}

/**
 * Runs the native legionUpdate of one player legion (FormationLegionUpdate, LegionOrders.c): the timers count down,
 * a legion without enemies clears its fight and missile timers, a legion with a member in a fight keeps its recent
 * fight timer, a healthy legion in mop-up returns to its previous layout when nothing is left to mop up (and
 * otherwise sends its idle members to mop up), and a legion with low morale sends its idle members back to the rest
 * spot (retreating, and detached from its slot).
 * @param {{formations: Object[], walkers: Object[], soldierHooks?: {detachSlot?: Function}}} state city state
 * @param {{enemies: number, rioters: number, attackingNatives: number, enemyFormations: number}} threats counts of
 *   enemies, rioters, attacking natives and enemy formations; the caller supplies them
 * @returns {void}
 */
export function legionUpdate(state, threats) {
  const detach = state.soldierHooks && state.soldierHooks.detachSlot;
  const mopUpTargets = threats.rioters + threats.attackingNatives + threats.enemyFormations;
  for (let legionId = 1; legionId <= LEGION_COUNT; legionId += 1) {
    const legion = state.formations[legionId];
    if (!legion || legion.state !== FORMATION_IN_USE || legion.isLegion === 0) continue;
    countDown(legion, "cursedBySeth");
    countDown(legion, "missileFired");
    countDown(legion, "missileAttackTimeout");
    countDown(legion, "recentFight");
    if (threats.enemies < 1) {
      legion.recentFight = 0;
      legion.missileAttackTimeout = 0;
      legion.missileFired = 0;
    }
    for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
      const walker = state.walkers[legion.memberIds[member]];
      if (walker && walker.actionState === WalkerAction.fighting) legion.recentFight = RECENT_FIGHT_TICKS;
    }
    if (legion.monthsVeryLowMorale === 0 && legion.monthsLowMorale === 0) {
      if (legion.layout !== FormationLayout.MopUp) continue;
      if (mopUpTargets < 1) {
        legion.layout = legion.previousLayout;
        continue;
      }
      for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
        const walkerId = legion.memberIds[member];
        const walker = walkerId > 0 ? state.walkers[walkerId] : null;
        // The original sent the soldiers aboard a ship to mop up as well: they left the ship and hunted from its tile.
        if (walker && walker.actionState !== WalkerAction.fighting && walker.actionState !== WalkerAction.dying
          && walker.actionState !== SoldierAction.onShip) {
          walker.actionState = SoldierAction.moppingUp;
        }
      }
    } else {
      for (let member = 0; member < LEGION_WALKER_COUNT; member += 1) {
        const walker = state.walkers[legion.memberIds[member]];
        if (!walker) continue;
        const action = walker.actionState;
        if (action !== WalkerAction.fighting && action !== WalkerAction.dying && action !== SoldierAction.retreating) {
          walker.actionState = SoldierAction.retreating;
          if (detach) detach(state, walker);
        }
      }
    }
  }
}

/** Highest formation record of the army passes (records 1 to 49). */
const LAST_FORMATION = 49;
/** Members a player legion can hold (LegionsSetMaxWalkers). */
const LEGION_MAXIMUM_WALKERS = 16;
/** Layouts without a name in FormationLayout that the facing pass tests: the herd, the alternate mob and the wide column. */
const LAYOUT_HERD = 9;
const LAYOUT_ALTERNATE_MOB = 12;
const LAYOUT_WIDE_COLUMN = 5;
/** Layouts that keep the facing of the formation. */
const KEEP_FACING = new Set([FormationLayout.MopUp, FormationLayout.AtRest, FormationLayout.Mob, LAYOUT_HERD, LAYOUT_ALTERNATE_MOB]);

/**
 * Turns a formation towards its vertical movement since the last pass; without one the facing stays.
 * @param {Object} f formation record, updated in place
 */
function faceVertical(f) {
  if (f.y < f.previousY) f.direction = WalkerDirection.top;
  else if (f.previousY < f.y) f.direction = WalkerDirection.bottom;
}

/**
 * Turns a formation towards its horizontal movement since the last pass; without one the facing stays.
 * @param {Object} f formation record, updated in place
 */
function faceHorizontal(f) {
  if (f.x < f.previousX) f.direction = WalkerDirection.left;
  else if (f.previousX < f.x) f.direction = WalkerDirection.right;
}

/**
 * Updates the facing of every legion and enemy company from its movement and layout, and keeps its place for the next
 * pass (FormationUpdateDirections, game/walker/RecordQueries.c).
 * @param {{formations: Object[], walkers: Object[]}} state city state
 */
export function updateFormationDirections(state) {
  for (let id = 1; id <= LAST_FORMATION; id += 1) {
    const f = state.formations[id];
    if (!f || f.state !== FORMATION_IN_USE || f.herdKind !== 0) continue;
    if (f.directionDelay !== 0) {
      f.directionDelay -= 1;
    } else if (f.missileFired !== 0) {
      f.direction = state.walkers[f.memberIds[0]]?.direction ?? 0;
    } else if (!KEEP_FACING.has(f.layout)) {
      if (f.layout === FormationLayout.TightLine || f.layout === FormationLayout.LooseLine) {
        faceVertical(f);
      } else if (f.layout === FormationLayout.TightLineTurned || f.layout === FormationLayout.LooseLineTurned) {
        faceHorizontal(f);
      } else if (f.layout === FormationLayout.Column || f.layout === LAYOUT_WIDE_COLUMN) {
        if (Math.abs(f.y - f.previousY) < Math.abs(f.x - f.previousX)) faceHorizontal(f);
        else faceVertical(f);
      }
    }
    f.previousX = f.x;
    f.previousY = f.y;
  }
}

/**
 * Heals the soldiers that rest at their fort by one point of damage (LegionDecreaseWalkerDamage, RecordQueries.c).
 * @param {{walkers: Object[]}} state city state
 */
export function healRestingSoldiers(state) {
  for (const walker of state.walkers) {
    if (walker && walker.state === WalkerState.Alive && walker.type >= SOLDIER_TYPES.archer
      && walker.type <= SOLDIER_TYPES.charioteer && walker.actionState === SoldierAction.atRest && walker.damage) {
      walker.damage -= 1;
    }
  }
}

/**
 * Gives every legion in use its full strength of sixteen places (LegionsSetMaxWalkers, LegionOrders.c).
 * @param {Object[]} formations formation records
 */
export function setLegionMaximumWalkers(formations) {
  for (let id = 1; id <= LAST_FORMATION; id += 1) {
    const f = formations[id];
    if (f && f.state === FORMATION_IN_USE && f.isLegion !== 0) f.maximumWalkers = LEGION_MAXIMUM_WALKERS;
  }
}
