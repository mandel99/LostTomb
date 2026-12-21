/**
 * The arrow of a hunter (walker type hunter spear): it flies to the tile of the prey and kills the first herd animal on
 * its tile, then sends its hunter to the carcass.
 *
 * Original owner: game/walker/ChainCallbacks.c (WalkerHunterSpearTick, WalkerFindTypeOnCurrentTile); the arrow is created
 * by WalkerProjectileCreate (military/projectiles.js createProjectile).
 *
 * The animal on the tile is found by scanning the walkers of the same tile in id order (the native walks the tile chain
 * of the arrow, whose tile the web cross-country step does not keep).
 */
import { WalkerState } from "../cityState.js";
import { registerWalkerUpdate } from "../walkers.js";
import { walkerCrossCountryAdvance } from "../military/projectiles.js";
import { ensureTileChain } from "../tileChain.js";
import { AnimalAction } from "./herdAnimals.js";
import { HunterAction } from "./hunters.js";
import { huntPalette } from "../animalTerrain.js";

/** Walker type of the hunter arrow (WalkerTypeIds.h HunterSpear). */
export const HUNTER_SPEAR_TYPE = 74;
/** Walker types of the animals an arrow can hit, in the order the native tries them: antelope, birds, ostrich. */
const PREY_TYPES = Object.freeze([70, 68, 69]);
/** Ticks after which the arrow expires (native age above 104). */
const MAX_AGE = 104;
/** Cross-country pixel steps of the arrow per tick. */
const ARROW_STEPS = 3;
/** Animation frames of the plain arrow sprite. */
const ARROW_FRAMES = 5;
/** Facings of the rotated arrow sprite. */
const ARROW_DIRECTIONS = 32;
/** Motion state of a dying walker. */
const DYING = 4;
/** Image group of the plain arrow sprite (ImageGroups.h SpearSprite), used when the scenario climate is 0. */
export const HUNTER_ARROW_GROUP = 50;
/** Image groups of the rotated arrow and its shadow (ImageGroups.h HunterSpear and HunterSpearShadow). */
const ROTATED_GROUP = 39;
const SHADOW_GROUP = 40;

/**
 * Finds the first walker of a type in the walker list of a walker's tile (native WalkerFindTypeOnCurrentTile).
 * @param {Object} state city state with walkers
 * @param {Object} arrow the arrow walker
 * @param {number} type walker type to find
 * @returns {number} walker id, or 0 when none stands on the tile
 */
function findTypeOnTile(state, arrow, type) {
  const chain = ensureTileChain(state);
  let id = chain ? chain.gridHeads[arrow.gridOffset] ?? 0 : 0;
  while (id > 0) {
    if (state.walkers[id].type === type) return id;
    id = state.walkers[id].nextWalkerIdOnSameTile ?? 0;
  }
  return 0;
}

/**
 * Runs one tick of a hunter arrow (native WalkerHunterSpearTick): ages, flies, kills the first animal on its tile or ends
 * at the target, and sets its sprite.
 * @param {Object} state city state with walkers, orientation, climate palette and imageGroupBases
 * @param {Object} arrow the arrow walker, updated in place
 * @returns {void}
 */
export function hunterSpearTick(state, arrow) {
  arrow.useCrossCountry = 1;
  arrow.progressOnTile += 1;
  if (arrow.progressOnTile > MAX_AGE) arrow.state = WalkerState.Dead;
  arrow.animationFrame += 1;
  if (arrow.animationFrame >= ARROW_FRAMES) arrow.animationFrame = 0;
  const arrived = walkerCrossCountryAdvance(state, arrow, ARROW_STEPS);
  let target = 0;
  for (const type of PREY_TYPES) {
    target = findTypeOnTile(state, arrow, type);
    if (target) break;
  }
  const prey = state.walkers[target];
  const owner = state.walkers[arrow.ownerWalkerId];
  if (target && prey.actionState !== AnimalAction.killed && prey.actionState !== DYING) {
    prey.actionState = AnimalAction.killed;
    prey.waitTicks = 0;
    if (owner) {
      owner.hunterPreyId = target;
      owner.actionState = HunterAction.toCarcass;
      owner.destinationX = prey.x;
      owner.destinationY = prey.y;
    }
    arrow.state = WalkerState.Dead;
  } else if (arrived) {
    if (owner) owner.actionState = HunterAction.searching;
    arrow.state = WalkerState.Dead;
  }
  let direction = arrow.direction - (state.orientation ?? 0) * 4;
  if (direction < 0) direction += ARROW_DIRECTIONS;
  const bases = state.imageGroupBases ?? {};
  if (!huntPalette(state)) {
    if (bases[HUNTER_ARROW_GROUP] !== undefined) arrow.imageId = bases[HUNTER_ARROW_GROUP] + arrow.animationFrame;
    arrow.cartImageId = 0;
  } else {
    if (bases[ROTATED_GROUP] !== undefined) arrow.imageId = bases[ROTATED_GROUP] + direction;
    if (bases[SHADOW_GROUP] !== undefined) arrow.cartImageId = bases[SHADOW_GROUP] + direction;
  }
}

registerWalkerUpdate(HUNTER_SPEAR_TYPE, hunterSpearTick);
