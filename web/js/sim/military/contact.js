/**
 * Walker contact: the start of a fight between two walkers that stand on neighbouring tiles, and the damage of a
 * charging soldier (native WalkerScanNeighborContacts, WalkerContactChain, WalkerContactDamage and the pair setup).
 * The scan visits the eight tiles around a walker; the first walker of the chain that the category rules allow becomes
 * the opponent, both walkers enter the fighting action and meleeTick (combat.js) takes over.
 * Original owner: game/walker/Contact.c.
 * The fight sounds (WalkerKindSound, WalkerCombatSound) are requests of sim/walkerSoundRequests.js; the death cry of most
 * walker types draws a number from the C runtime generator.
 * Inputs (state): walkers, formations, walkerTypes, buildings, city (templeComplexPlaced, templeComplexBuildingId,
 * walkerContactCounter), currentPlayer (default 0), grids.walkerIds (tile chain heads).
 */
import { WalkerState } from "../cityState.js";
import { generalDirection } from "../walkers.js";
import { walkerCombatSound, walkerKindSound } from "../walkerSoundRequests.js";
import { BuildingType } from "../buildMenu.js";
import { SoldierAction } from "./soldiers.js";
import {
  WalkerAction, CombatType, formationContactLoss, isDangerousAnimal, isHerdAnimal,
} from "./combat.js";

/** Walker categories of the model table (WalkerTypeProperties.h WalkerCategory). */
const Category = Object.freeze({
  none: 0, citizen: 1, armed: 2, enemy: 3, criminal: 4, native: 5, prey: 6, predator: 7,
});
/** Category value from which a walker takes no part in contacts. */
const CATEGORY_LIMIT = 8;

/** Walker type ids named by the contact rules (WalkerTypeIds.h). */
const ContactType = Object.freeze({
  deliveryMan: 4, priest: 27, herbalist: 33, fishingBoat: 25, transport: 77, warship: 78, plaguedCitizen: 98,
  enemyTransport: 92, enemyWarship: 93, egyptianWarship: 100, egyptianTransport: 101,
});
/** Resource id of gold (ResourceIds.h) carried by a delivery man that a criminal robs. */
const RESOURCE_GOLD = 21;
/** Action of a criminal that makes off with the loot, and the action of an alerted native (WalkerActionIds.h). */
const CRIMINAL_UNSEEN_THEFT = 10;
const NATIVE_GOING_TO_ALERT = 11;
/** Neighbour tile deltas of the walker tile grid, in the native order (walkerSteps). */
const ADJACENT_GRID_OFFSETS = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Contact chain visits at most this many walkers (the native counter starts at one). */
const CHAIN_LIMIT = 1000;
/** Facings of a walker (eight), the combat delay of a new pair, and the charge damage counter window. */
const FACING_COUNT = 8;
const PAIR_COMBAT_DELAY = 12;
const CHARGE_COUNTER_FIRST = 5;
const CHARGE_COUNTER_LAST = 20;
const CHARGE_DAMAGE_FACTOR = 4;
const DAMAGE_REFERENCE = 30;
const DAMAGE_DIVISOR = 20;
const STRENGTH_CAP = 100;
/** Index of the god Bast in the building god groups, and the temple upgrade level that Bast checks (TempleUpgradePresent). */
const TEMPLE_UPGRADE_FIRST = 1;
const TEMPLE_UPGRADE_ALL = 3;

/** The empty walker record 0 that an empty tile reads. */
const EMPTY_WALKER = Object.freeze({ actionState: 0 });

/**
 * Tells whether a walker type takes no part in contacts (the boats and ships, ContactKindSkipped).
 * @param {number} type walker type id
 * @returns {boolean} true for the fishing boat and the transport and warship types
 */
function contactKindSkipped(type) {
  return type === ContactType.fishingBoat || type === ContactType.transport || type === ContactType.warship ||
    type === ContactType.enemyTransport || type === ContactType.enemyWarship ||
    type === ContactType.egyptianWarship || type === ContactType.egyptianTransport;
}

/**
 * Model row of a walker type.
 * @param {Object} state city state with walkerTypes
 * @param {number} type walker type id
 * @returns {{category: number, attack: number, defense: number, maximumDamage: number}} the columns, zeros when absent
 */
function modelOf(state, type) {
  return (state.walkerTypes && state.walkerTypes[type]) || { category: 0, attack: 0, defense: 0, maximumDamage: 0 };
}

/**
 * God group of a building (native BuildingGroupIndex): 0 to 4 for the temples and temple complexes, else -1.
 * @param {Object} state city state with buildings
 * @param {number} buildingId building id
 * @returns {number} the god index, or -1
 */
function buildingGroupIndex(state, buildingId) {
  switch (state.buildings[buildingId]?.buildingType) {
    case BuildingType.TempleBast: case BuildingType.TempleComplexBast: return 4;
    case BuildingType.TempleOsiris: case BuildingType.TempleComplexOsiris: return 0;
    case BuildingType.TempleRa: case BuildingType.TempleComplexRa: return 1;
    case BuildingType.TemplePtah: case BuildingType.TempleComplexPtah: return 2;
    case BuildingType.TempleSeth: case BuildingType.TempleComplexSeth: return 3;
    default: return -1;
  }
}

/**
 * Tells whether the temple complex building has an upgrade (native TempleUpgradePresent): the upgrade value is the
 * asked level or all levels.
 * @param {Object} state city state with buildings
 * @param {number} buildingId building id
 * @param {number} upgrade asked upgrade level
 * @returns {boolean} true when present
 */
function templeUpgradePresent(state, buildingId, upgrade) {
  const current = state.buildings[buildingId]?.templeUpgrade ?? 0;
  return current === TEMPLE_UPGRADE_ALL || current === upgrade;
}

/**
 * Damage of a charging soldier to the walker it runs into (native WalkerContactDamage). The attack of the attacker type
 * is quadrupled while its march counter is in the charge window; the damage reduction uses the defense column of the
 * attacker type, as the native code does. A kill raises the strength of the attacker formation and lowers the morale of
 * the victim formation.
 * @param {Object} state city state
 * @param {number} id attacker walker id
 * @param {number} targetId victim walker id
 * @returns {void}
 */
export function contactDamage(state, id, targetId) {
  const attacker = state.walkers[id];
  const target = state.walkers[targetId];
  const group = attacker.formationIndex;
  const targetGroup = target.formationIndex;
  const currentPlayer = state.currentPlayer ?? 0;
  if (id === targetId) return;
  if ((target.owner ?? 0) === currentPlayer) return;
  const counter = attacker.marchTilesMoved | 0;
  const model = modelOf(state, attacker.type);
  let power = model.attack;
  let damage = 0;
  if (counter > CHARGE_COUNTER_FIRST && counter < CHARGE_COUNTER_LAST) power *= CHARGE_DAMAGE_FACTOR;
  if (power !== 0) {
    const product = Math.trunc((DAMAGE_REFERENCE - model.defense) / DAMAGE_DIVISOR) * power;
    if (product >= 0) damage = product;
  }
  const accumulated = ((target.damage | 0) + (damage & 255)) & 255;
  target.damage = accumulated;
  if (accumulated <= modelOf(state, target.type).maximumDamage) {
    walkerCombatSound(state, attacker);
    return;
  }
  if (!isDangerousAnimal(target.type) && !isHerdAnimal(target.type) && target.type !== CombatType.criminal &&
      attacker.owner === currentPlayer) {
    const formation = state.formations[group];
    formation.strength = Math.min(formation.strength + 1, STRENGTH_CAP);
  }
  target.actionState = WalkerAction.dying;
  target.waitTicks = 0;
  walkerKindSound(state, target);
  formationContactLoss(state, targetGroup);
}

/**
 * Starts a fight between two walkers (the pair setup of native WalkerContactChain): the attacker enters the fighting
 * action facing the target tile, the target enters it facing back unless already fighting, and the target records the
 * attacker as its first or second attacker.
 * @param {number} id attacker walker id
 * @param {number} targetId target walker id
 * @param {Object} attacker attacker record, updated in place
 * @param {Object} target target record, updated in place
 * @returns {void}
 */
function beginPair(id, targetId, attacker, target) {
  attacker.actionStateBeforeWait = attacker.actionState;
  attacker.actionState = WalkerAction.fighting;
  attacker.opponentId = targetId;
  attacker.firstAttackerId = targetId;
  attacker.attackerCount = 1;
  attacker.combatDelay = PAIR_COMBAT_DELAY;
  let targetX = target.previousX;
  let targetY = target.previousY;
  if (target.x === target.destinationX && target.y === target.destinationY) {
    targetX = target.x;
    targetY = target.y;
  }
  let direction = generalDirection(attacker.previousX, attacker.previousY, targetX, targetY);
  attacker.attackDirection = direction >= FACING_COUNT ? 0 : direction;
  if (target.actionState !== WalkerAction.fighting) {
    target.actionStateBeforeWait = target.actionState;
    target.actionState = WalkerAction.fighting;
    target.combatDelay = 0;
    direction = (attacker.attackDirection + 4) & 255;
    target.attackDirection = direction >= FACING_COUNT ? direction - FACING_COUNT : direction;
  }
  if (target.attackerCount === 0) {
    target.firstAttackerId = id;
    target.opponentId = id;
    target.attackerCount = 1;
  } else if (target.attackerCount === 1) {
    target.secondAttackerId = id;
    target.attackerCount = 2;
  }
}

/**
 * Decides whether the walker category rules let an own category fight a target category (the switch of native
 * WalkerContactChain). An armed walker also fights an alerted native.
 * @param {number} ownClass category of the scanning walker
 * @param {Object} target target walker record
 * @param {number} targetClass category of the target
 * @returns {boolean} true when a fight may start
 */
function categoriesFight(ownClass, target, targetClass) {
  switch (ownClass) {
    case Category.armed:
      if (targetClass === Category.native) return target.actionState === NATIVE_GOING_TO_ALERT;
      return targetClass === Category.criminal || targetClass === Category.enemy || targetClass === Category.predator;
    case Category.enemy:
      return targetClass === Category.citizen || targetClass === Category.armed ||
        targetClass === Category.criminal || targetClass === Category.predator;
    case Category.criminal:
      return targetClass === Category.armed || targetClass === Category.enemy || targetClass === Category.predator;
    case Category.citizen: case Category.prey:
      return targetClass === Category.predator;
    case Category.predator:
      return targetClass === Category.citizen || targetClass === Category.armed || targetClass === Category.enemy ||
        targetClass === Category.criminal || targetClass === Category.prey;
    default:
      return false;
  }
}

/**
 * Walks the walker list of one tile and starts the first allowed contact (native WalkerContactChain): a charging
 * soldier damages the first candidate; otherwise the category rules, the robbery of a delivery man carrying gold, the
 * herbalist cure and the Bast priest cure are checked in the native order.
 * @param {Object} state city state
 * @param {number} id scanning walker id
 * @param {number} firstCandidate head walker id of the tile list
 * @returns {void}
 */
export function contactChain(state, id, firstCandidate) {
  const walker = state.walkers[id];
  const ownClass = modelOf(state, walker.type).category;
  let candidate = firstCandidate;
  let steps = 1;
  if (ownClass <= Category.none || ownClass >= CATEGORY_LIMIT) return;
  const ownState = walker.actionState;
  if (ownState === SoldierAction.charging) {
    contactDamage(state, id, candidate);
    return;
  }
  let target = state.walkers[candidate] ?? EMPTY_WALKER;
  if (target.actionState === SoldierAction.charging || ownState === WalkerAction.fighting) return;
  while (candidate > 0) {
    if (candidate === id) {
      candidate = walker.nextWalkerIdOnSameTile ?? 0;
    } else {
      target = state.walkers[candidate];
      if (!contactKindSkipped(target.type)) {
        const targetClass = modelOf(state, target.type).category;
        let eligible = false;
        if (target.state === WalkerState.Alive && target.actionState !== WalkerAction.dying) {
          eligible = categoriesFight(ownClass, target, targetClass);
        }
        const kind = walker.type;
        if (kind === CombatType.criminal && target.type === ContactType.deliveryMan &&
            target.resourceId === RESOURCE_GOLD) {
          walker.actionState = CRIMINAL_UNSEEN_THEFT;
          walker.waitTicks = 0;
          target.state = WalkerState.Dead;
          if (state.city) state.city.walkerContactCounter = ((state.city.walkerContactCounter ?? 0) + 1) >>> 0;
          return;
        }
        if (kind === ContactType.deliveryMan && walker.resourceId === RESOURCE_GOLD &&
            target.type === CombatType.criminal) {
          target.actionState = CRIMINAL_UNSEEN_THEFT;
          target.waitTicks = 0;
          walker.state = WalkerState.Dead;
          return;
        }
        if (kind === ContactType.herbalist && target.type === ContactType.plaguedCitizen) {
          target.state = WalkerState.Dead;
          return;
        }
        if (kind === ContactType.plaguedCitizen && target.type === ContactType.herbalist) {
          walker.state = WalkerState.Dead;
          return;
        }
        const city = state.city;
        if (city && city.templeComplexPlaced) {
          const complexId = city.templeComplexBuildingId;
          if (buildingGroupIndex(state, complexId) === 4 && templeUpgradePresent(state, complexId, TEMPLE_UPGRADE_FIRST)) {
            if (walker.type === ContactType.priest && buildingGroupIndex(state, walker.buildingId) === 4 &&
                target.type === ContactType.plaguedCitizen) {
              target.state = WalkerState.Dead;
              return;
            }
            if (walker.type === ContactType.plaguedCitizen && target.type === ContactType.priest &&
                buildingGroupIndex(state, target.buildingId) === 4) {
              walker.state = WalkerState.Dead;
              return;
            }
          }
        }
        if (eligible) {
          if (target.actionState !== WalkerAction.fighting || target.attackerCount < 2) {
            beginPair(id, candidate, walker, target);
            return;
          }
        }
      }
      candidate = target.nextWalkerIdOnSameTile ?? 0;
    }
    steps += 1;
    if (steps >= CHAIN_LIMIT) return;
  }
}

/**
 * Scans the eight neighbour tiles of a walker for a contact (native WalkerScanNeighborContacts), stopping as soon as
 * the walker is fighting. Boats scan nothing.
 * @param {Object} state city state with grids.walkerIds
 * @param {Object} walker scanning walker record
 * @returns {void}
 */
export function scanNeighborContacts(state, walker) {
  const heads = state.grids?.walkerIds;
  if (!heads) return;
  const id = walker.id ?? state.walkers.indexOf(walker);
  for (let step = 0; step < ADJACENT_GRID_OFFSETS.length; step += 1) {
    if (walker.actionState === WalkerAction.fighting) break;
    if (contactKindSkipped(walker.type)) continue;
    contactChain(state, id, heads[walker.gridOffset + ADJACENT_GRID_OFFSETS[step]] ?? 0);
  }
}

/** Walker types of ships, which start no contact when they move (native WalkerMoveToNextTile). */
const SHIP_TYPES = new Set([77, 78, 92, 93, 100, 101]);

/**
 * Starts the contact of a walker that stepped onto a tile (native WalkerMoveToNextTile: WalkerContactChain on the walkers of
 * the new tile; ships start none).
 * @param {Object} state city state with grids.walkerIds
 * @param {Object} walker the walker that moved
 * @returns {void}
 */
export function moveContact(state, walker) {
  const heads = state.grids?.walkerIds;
  if (!heads || SHIP_TYPES.has(walker.type) || !walker.id) return;
  contactChain(state, walker.id, heads[walker.gridOffset] ?? 0);
}
