/**
 * Melee combat of a fighting soldier (native WalkerMeleeTick), the wait of a dying walker (native WalkerWaitTick) and
 * the morale loss of a formation that loses a member (native FormationContactLoss). createSoldierCombatHooks returns
 * the melee and corpseTick hooks that soldiers.js calls for a soldier in the fighting or dying state.
 * Walker type columns come from state.walkerTypes (hostConfig.js, the figure model rows).
 * Original owners: game/walker/CombatSteps.c (WalkerMeleeTick), game/walker/RecordQueries.c (WalkerCombatResumeActivityAfterAttack,
 * DirectionIsSameOrAdjacent, WalkerMovementAdvanceTick, WalkerTypeIsHerdAnimal, WalkerWaitTick), game/walker/Contact.c
 * (FormationContactLoss), game/building/TypeQueries.c (WalkerTypeIsDangerousAnimal), game/military/LegionOrders.c
 * (FormationMoraleApply).
 * The fight sounds are WalkerKindSound and WalkerCombatSound (walkerSoundRequests.js); the slot link detach is
 * state.soldierHooks.detachSlot (hostConfig.js, detachRouteSlot). The melee does not recount the formation figures,
 * as in the native step.
 */
import { WalkerState } from "../cityState.js";
import { SOLDIER_TYPES } from "./soldiers.js";
import { FormationLayout } from "./formationIds.js";
import { scaleValueToPercent } from "../percentage.js";
import { walkerCombatSound, walkerKindSound } from "../walkerSoundRequests.js";

/** Walker action states shared with the soldiers (WalkerMotionIds.h WalkerAction). */
export const WalkerAction = Object.freeze({ dying: 4, fighting: 5 });

/** Walker categories of the model table (WalkerCategory in walker/WalkerTypeProperties.h). */
export const WalkerCategory = Object.freeze({ citizen: 1, criminal: 4 });

/** Walker type ids used by the melee rules (game/walker/WalkerTypeIds.h). */
export const CombatType = Object.freeze({
  criminal: 23,
  birds: 68,
  antelope: 70,
  crocodile: 82,
  hyena: 83,
  hippo: 84,
  asp: 102,
  lion: 103,
  scorpion: 104,
  kingdomSoldier: 57,
});

/** Walker type ids of the wild animals that attack (WalkerTypeIsDangerousAnimal). */
const DANGEROUS_ANIMAL_TYPES = Object.freeze([
  CombatType.crocodile, CombatType.hyena, CombatType.hippo, CombatType.asp, CombatType.lion, CombatType.scorpion,
]);

/** Attack and defense rules of the melee tick: strike delay, citizen delay, defense cap, strength limits. */
const STRIKE_DELAY = 24;
const CITIZEN_STRIKE_DELAY = 12;
const DEFENSE_CAP = 20;
const STRENGTH_CAP = 100;
const STRENGTH_PER_KILL = 1;
/** Progress values at or below which an approaching soldier steps forward (the native check is 5). */
const APPROACH_PROGRESS_LAST = 5;
/** Ticks a dead walker waits before it is removed (the native cap is 127). */
const WAIT_TICKS_CAP = 127;
/** Morale maximum by unit kind and training (FormationMoraleApply). */
const MORALE_CHARIOT = 80;
const MORALE_CHARIOT_TRAINED = 100;
const MORALE_KINGDOM = 100;
const MORALE_LIGHT_TRAINED = 80;
const MORALE_LIGHT = 60;
const MORALE_OTHER_CHARIOT = 80;
const MORALE_OTHER = 70;
/** Morale loss by the share of a formation that remains (FormationContactLoss, percent of members). */
const MORALE_LOSS_STEPS = Object.freeze([
  { below: 8, loss: -5 }, { below: 10, loss: -7 }, { below: 14, loss: -10 }, { below: 20, loss: -12 }, { below: 30, loss: -15 },
]);
const MORALE_LOSS_LARGEST = -20;
/** Walker directions of the cross-country step, eight directions, indexed by the walker direction. */
const DIRECTION_STEPS = Object.freeze([
  { dx: 0, dy: -1 }, { dx: 1, dy: -1 }, { dx: 1, dy: 0 }, { dx: 1, dy: 1 },
  { dx: 0, dy: 1 }, { dx: -1, dy: 1 }, { dx: -1, dy: 0 }, { dx: -1, dy: -1 },
]);
const NO_PROPERTIES = Object.freeze({ category: 0, maximumDamage: 0, attack: 0, defense: 0 });
const DIRECTION_COUNT = 8;

/**
 * Wraps a number to a signed 16-bit value, as the native WORD arithmetic does.
 * @param {number} value the value
 * @returns {number} the value in the signed 16-bit range
 */
function wrapInt16(value) {
  return ((value + 32768) & 65535) - 32768;
}

/**
 * Tells whether two facings are the same or next to each other (native DirectionIsSameOrAdjacent): the second facing
 * with its two neighbours on the eight-facing circle.
 * @param {number} first facing 0 to 7
 * @param {number} second facing 0 to 7
 * @returns {boolean} true when first equals second, or is one step away from it
 */
export function directionIsSameOrAdjacent(first, second) {
  if (first === second) return true;
  const previous = second - 1 < 0 ? DIRECTION_COUNT - 1 : second - 1;
  if (first === previous) return true;
  const next = second + 1 > DIRECTION_COUNT - 1 ? 0 : second + 1;
  return first === next;
}

/**
 * Tells whether a walker type is a dangerous wild animal (native WalkerTypeIsDangerousAnimal).
 * @param {number} type walker type id
 * @returns {boolean} true for the crocodile, hyena, hippo, asp, lion and scorpion
 */
export function isDangerousAnimal(type) {
  return DANGEROUS_ANIMAL_TYPES.includes(type);
}

/**
 * Tells whether a walker type is a herd animal (native WalkerTypeIsHerdAnimal: the birds to the antelope).
 * @param {number} type walker type id
 * @returns {boolean} true for the herd animal range
 */
export function isHerdAnimal(type) {
  return type >= CombatType.birds && type <= CombatType.antelope;
}

/**
 * Returns the model columns of a walker type, or zeros when the type has no row.
 * @param {{walkerTypes?: Object<number, Object>}} state city state with the walker type table
 * @param {number} type walker type id
 * @returns {{category: number, maximumDamage: number, attack: number, defense: number}} the columns
 */
function propertiesOf(state, type) {
  return (state.walkerTypes && state.walkerTypes[type]) || NO_PROPERTIES;
}

/**
 * Tells whether a walker can still fight: alive and not dying.
 * @param {Object|undefined} walker walker record, or undefined for an empty slot
 * @returns {boolean} true for a living walker that is not dying
 */
function isFighter(walker) {
  return Boolean(walker) && walker.state === WalkerState.Alive && walker.actionState !== WalkerAction.dying;
}

/**
 * Moves a walker one step across the tile (native WalkerMovementAdvanceTick): the cross-country position follows its
 * facing. Facings outside the eight directions leave the position unchanged.
 * @param {{direction: number, crossCountryX: number, crossCountryY: number}} walker walker record, updated in place
 */
function advanceCrossCountry(walker) {
  const step = DIRECTION_STEPS[walker.direction];
  if (!step) return;
  walker.crossCountryX = wrapInt16(walker.crossCountryX + step.dx);
  walker.crossCountryY = wrapInt16(walker.crossCountryY + step.dy);
}

/**
 * Ends the melee of a walker (native WalkerCombatResumeActivityAfterAttack): clears the attackers and the opponent,
 * returns the walker to the activity it had before the wait and detaches it from its slot.
 * @param {{soldierHooks?: {detachSlot?: Function}}} state city state with the optional detachSlot hook
 * @param {Object} walker walker record, updated in place
 */
function resumeAfterAttack(state, walker) {
  walker.attackerCount = 0;
  walker.actionState = walker.actionStateBeforeWait;
  walker.opponentId = 0;
  walker.firstAttackerId = 0;
  walker.secondAttackerId = 0;
  const detach = state.soldierHooks && state.soldierHooks.detachSlot;
  if (detach) detach(state, walker);
}

/**
 * Applies a morale change to a formation, bounded by the maximum of its kind (native FormationMoraleApply).
 * @param {Object} formation formation record, updated in place (morale)
 * @param {number} delta morale change, negative to lower it
 */
export function applyFormationMorale(formation, delta) {
  let maximum;
  if (formation.walkerType === SOLDIER_TYPES.charioteer) {
    maximum = formation.hasMilitaryTraining !== 0 ? MORALE_CHARIOT_TRAINED : MORALE_CHARIOT;
  } else if (formation.walkerType === CombatType.kingdomSoldier) {
    maximum = MORALE_KINGDOM;
  } else if (formation.walkerType === SOLDIER_TYPES.infantry || formation.walkerType === SOLDIER_TYPES.archer) {
    maximum = formation.hasMilitaryTraining !== 0 ? MORALE_LIGHT_TRAINED : MORALE_LIGHT;
  } else {
    maximum = formation.enemyType === SOLDIER_TYPES.charioteer ? MORALE_OTHER_CHARIOT : MORALE_OTHER;
  }
  let morale = formation.morale + delta;
  if (morale > maximum) morale = maximum;
  if (morale < 0) morale = 0;
  formation.morale = morale;
}

/**
 * Lowers the morale of a formation that lost a member, by the share of its members that remain (native
 * FormationContactLoss). Formation 0 is the empty record and is skipped; the formations are recounted first (the
 * recount of the recruitment hooks), so the share counts the members left after the loss.
 * @param {{formations: Object[], recruitHooks?: {recountFigures?: Function}}} state city state with the formation records
 * @param {number} formationId formation record index that lost a member
 */
export function formationContactLoss(state, formationId) {
  if (formationId === 0) return;
  state.recruitHooks?.recountFigures?.();
  const formation = state.formations[formationId];
  if (!formation) return;
  const percentage = scaleValueToPercent(1, formation.memberCount).value;
  let loss = MORALE_LOSS_LARGEST;
  for (const step of MORALE_LOSS_STEPS) {
    if (percentage < step.below) {
      loss = step.loss;
      break;
    }
  }
  applyFormationMorale(formation, loss);
}

/**
 * Attack bonus of a soldier that strikes a victim from the front of its formation or a formation neighbour (the
 * native melee tick adds these to the attack): a fighting infantry or charioteer whose attacker and victim share a
 * facing gets 4; the layouts of the attacker's own formation add more.
 * @param {Object} state city state
 * @param {Object} walker attacker record
 * @param {Object} victim victim record
 * @param {Object} attackerFormation the attacker's formation record
 * @param {boolean} victimOpposesAttacker true when the victim's opponent is the attacker
 * @returns {number} the attack bonus
 */
function attackBonusOf(walker, victim, attackerFormation, victimOpposesAttacker) {
  let bonus = 0;
  const kind = attackerFormation.walkerType;
  if (!victimOpposesAttacker &&
      directionIsSameOrAdjacent(walker.attackDirection, victim.attackDirection) &&
      (kind === SOLDIER_TYPES.infantry || kind === SOLDIER_TYPES.charioteer)) {
    bonus += 4;
  }
  if (attackerFormation.allMembersInPlace !== 0) {
    const facing = directionIsSameOrAdjacent(walker.attackDirection, attackerFormation.direction);
    const layout = attackerFormation.layout;
    if (kind === SOLDIER_TYPES.infantry && facing && layout > FormationLayout.Column) {
      if (layout <= FormationLayout.TightLineTurned) bonus += 4;
      else if (layout === FormationLayout.MopUp) bonus += 2;
    } else if ((kind === SOLDIER_TYPES.archer || kind === SOLDIER_TYPES.charioteer) && facing &&
        layout === FormationLayout.MopUp) {
      bonus += 2;
    }
  }
  if (kind === CombatType.kingdomSoldier && directionIsSameOrAdjacent(walker.attackDirection, attackerFormation.direction)) {
    const layout = attackerFormation.layout;
    if (layout > FormationLayout.Column && layout <= FormationLayout.TightLineTurned) bonus += 4;
  }
  return bonus;
}

/**
 * Defense change of the victim from its formation: the victim's formation layout and facing toward the attacker
 * change its defense (native WalkerMeleeTick, the victim formation block and the kingdom soldier rule).
 * @param {Object} victim victim record
 * @param {Object} victimFormation the victim's formation record
 * @returns {number} the defense change
 */
function defenseChangeOf(victim, victimFormation) {
  let change = 0;
  const kind = victimFormation.walkerType;
  const facing = directionIsSameOrAdjacent(victim.attackDirection, victimFormation.direction);
  const layout = victimFormation.layout;
  if (victimFormation.allMembersInPlace !== 0) {
    if (kind === SOLDIER_TYPES.infantry) {
      if (facing) {
        if (layout > FormationLayout.Column) {
          if (layout <= FormationLayout.TightLineTurned) change += 4;
          else if (layout === FormationLayout.MopUp) change -= 2;
        }
      } else {
        change -= 4;
      }
    } else if (kind === SOLDIER_TYPES.archer || kind === SOLDIER_TYPES.charioteer) {
      if (facing) {
        if (layout === FormationLayout.MopUp) change -= 2;
      } else {
        change -= 4;
      }
    }
  }
  if (kind === CombatType.kingdomSoldier && facing && layout > FormationLayout.Column &&
      layout <= FormationLayout.TightLineTurned) {
    change += 4;
  }
  return change;
}

/**
 * Runs one melee tick of a fighting soldier (native WalkerMeleeTick): the approach step, the choice of the opponent
 * when one attacker stands alone or the second attacker takes over, the strike every STRIKE_DELAY ticks with the
 * attack and defense of both sides, the damage, the strength of a formation that kills, and the death of the victim
 * (its action becomes dying, its wait starts and its formation loses morale).
 * @param {Object} state city state: walkers, formations, walkerTypes, currentPlayer (default 0), soldierHooks
 * @param {Object} walker attacking soldier record, updated in place
 */
export function meleeTick(state, walker) {
  if (walker.progressOnTile <= APPROACH_PROGRESS_LAST) {
    walker.progressOnTile += 1;
    advanceCrossCountry(walker);
  }
  if (walker.attackerCount === 0) {
    resumeAfterAttack(state, walker);
    return;
  }
  let victim = state.walkers[walker.opponentId];
  if (walker.attackerCount === 1) {
    if (!isFighter(victim)) {
      resumeAfterAttack(state, walker);
      return;
    }
  } else if (walker.attackerCount === 2 && !isFighter(victim)) {
    const first = walker.firstAttackerId;
    if (walker.opponentId === first) walker.opponentId = walker.secondAttackerId;
    else if (walker.opponentId === walker.secondAttackerId) walker.opponentId = first;
    victim = state.walkers[walker.opponentId];
    if (!isFighter(victim)) {
      resumeAfterAttack(state, walker);
      return;
    }
    walker.attackerCount = 1;
    walker.firstAttackerId = walker.opponentId;
    walker.secondAttackerId = 0;
  }

  walker.combatDelay = (walker.combatDelay + 1) & 255;
  if (walker.combatDelay < STRIKE_DELAY) return;

  const victimType = propertiesOf(state, victim.type);
  walker.combatDelay = victimType.category === WalkerCategory.citizen || victimType.category === WalkerCategory.criminal
    ? CITIZEN_STRIKE_DELAY : 0;

  const attackerFormation = state.formations[walker.formationIndex];
  const victimFormation = state.formations[victim.formationIndex];
  const currentPlayer = state.currentPlayer ?? 0;
  const bonus = victim.owner === currentPlayer ? Math.trunc((attackerFormation.strength + 10) / 20) : 0;
  const attackerType = propertiesOf(state, walker.type);
  const victimOpposesAttacker = victim.opponentId === state.walkers.indexOf(walker);
  let attack = attackerType.attack + attackBonusOf(walker, victim, attackerFormation, victimOpposesAttacker);
  let defense = Math.min(victimType.defense + bonus, DEFENSE_CAP);
  defense += defenseChangeOf(victim, victimFormation);
  defense = Math.min(Math.max(defense, 0), DEFENSE_CAP);

  const limit = victimType.maximumDamage;
  const damage = attack ? Math.max(Math.trunc(((DEFENSE_CAP - defense) * attack) / DEFENSE_CAP), 0) : 0;
  const total = (victim.damage + (damage & 255)) & 255;
  victim.damage = total;
  if (total <= limit) {
    walkerCombatSound(state, walker);
    return;
  }

  if (!isDangerousAnimal(victim.type) && !isHerdAnimal(victim.type) && victim.type !== CombatType.criminal &&
      walker.owner === currentPlayer) {
    attackerFormation.strength = Math.min(attackerFormation.strength + STRENGTH_PER_KILL, STRENGTH_CAP);
  }
  victim.actionState = WalkerAction.dying;
  victim.waitTicks = 0;
  walkerKindSound(state, victim);
  formationContactLoss(state, victim.formationIndex);
}

/**
 * Runs one tick of a dying walker (native WalkerWaitTick): the wait counter rises, and at the cap the walker is dead
 * and its record is removed by the walker tick.
 * @param {Object} _state city state (unused)
 * @param {Object} walker dying walker record, updated in place
 */
export function corpseWaitTick(_state, walker) {
  if (walker.waitTicks < 0) walker.waitTicks = 0;
  walker.waitTicks += 1;
  if (walker.waitTicks > WAIT_TICKS_CAP) {
    walker.waitTicks = WAIT_TICKS_CAP;
    walker.state = WalkerState.Dead;
  }
}

/**
 * Creates the soldier hooks of the melee and the corpse, for state.soldierHooks (soldiers.js calls them).
 * @returns {{melee: Function, corpseTick: Function}} the hooks
 */
export function createSoldierCombatHooks() {
  return { melee: meleeTick, corpseTick: corpseWaitTick };
}
