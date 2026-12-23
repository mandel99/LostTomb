/**
 * Enemy and kingdom soldier actions (EnemySoldierLive.c): the walker updates of the invading infantry, archers and
 * chariots and of the Egyptian kingdom infantry, archers and chariots. Each action advances the walk frame, publishes
 * the facing relative to the city orientation, and sets the figure image from the walk, fight or cart group.
 * Original owners: game/walker/EnemySoldierLive.c (SoldierAdvance, SoldierPrepare, SoldierFacing, PublishDirection,
 * SoldierImage, FightImage, SoldierCart and the action functions), game/walker/EnemySoldierLive.h.
 *
 * The movement and combat tick (game/walker/SoldierTickLive.c) is state.enemySoldierTick(state, walker), installed by
 * hostConfig.js from military/soldierTick.js; a missing hook skips the tick.
 * Image variants: fight, volley (regrouping archers), dying (death group), walk, and the one-sheet types 46, 47, 48
 * and 52 (walkerImages.js sheet helpers). Types 49, 50, 51 and 53 only publish their facing and are not listed here.
 * The fight sounds are queued for the host (native WalkerSoundPlay).
 * Inputs (state): walkers, formations, imageGroupBases, orientation, openPlay.
 */
import {
  EnemySoldierImageGroup, dyingSoldierImage, sheetArcherImage, sheetHeavyArcherImage,
  sheetHeavyInfantryImage, volleySoldierImage,
} from "../walkerImages.js";
import { InvaderType, LaunchTerrain } from "./invasionLaunch.js";
import { WalkerAction } from "./combat.js";
import { WalkerState } from "../cityState.js";
import { requestWalkerSound } from "../walkerSoundRequests.js";

/** Walk frames of a soldier before it wraps to frame 0 (native SoldierFrames). */
const SOLDIER_FRAMES = 12;
/** Direction value of a walker that fights a fixed facing (native SoldierFightFacing). */
const FIGHT_FACING = 11;
/** Facings in one image frame (eight directions). */
const DIRECTIONS = 8;
/** Walk frames that the fight image uses before its second half (native fight frame split). */
const FIGHT_FRAME_SPLIT = 12;
/** Action state of an enemy archer that regroups after a volley (native EnemyActionRegrouping). */
const REGROUPING_ACTION = 9;
/** One-sheet image groups of the sheet types: infantry walk alternate and chariot walk alternate (ImageGroups.h). */
const SHEET_GROUP = Object.freeze({ infantryWalkAlternate: 257, chariotWalkAlternate: 266 });
/** Walker type ids of the one-sheet soldiers (WalkerTypeIds.h): skirmisher, heavy archer, heavy infantry, barbarian heavy archer. */
const SheetType = Object.freeze({ skirmisher: 46, heavyArcher: 47, heavyInfantry: 48, barbarianHeavyArcher: 52 });
/** Terrain usage of the preferred-roads route of the heavy types (TerrainUsagePreferRoads). */
const PREFER_ROADS = 3;
/** Cart sprite offsets per facing, as signed x and y pairs (SoldierCart table). */
const CART_OFFSETS = Object.freeze([
  [22, -18], [27, -3], [23, 17], [0, 11], [-21, 17], [-25, -1], [-17, -17], [0, -12],
]);
/** Walk and fight group numbers of the open and the second image sets, as [first, second]. */
const ENEMY_SET = Object.freeze({
  [InvaderType.enemyArcher]: [100, 253],
  [InvaderType.enemyInfantry]: [103, 257],
  [InvaderType.enemyChariot]: [106, 266],
});
/** Kingdom walk groups: walk, then the death and fight groups 1 and 2 after it (native KingdomImages). */
const KINGDOM_GROUP = Object.freeze({
  [InvaderType.egyptianInfantry]: EnemySoldierImageGroup.kingdomInfantry,
  [InvaderType.egyptianArcher]: EnemySoldierImageGroup.kingdomArcher,
  [InvaderType.egyptianChariot]: EnemySoldierImageGroup.kingdomChariot,
});

/**
 * Base image id of a native image group, 0 when the group is not known to the host.
 * @param {Object} state city state with imageGroupBases
 * @param {number} group native image group number
 * @returns {number} first runtime image id of the group
 */
function groupBase(state, group) {
  const base = state.imageGroupBases ? state.imageGroupBases[group] : undefined;
  return base === undefined ? 0 : base;
}

/**
 * Signed 8-bit reading of a stored direction (the native int8 casts).
 * @param {number} value stored direction
 * @returns {number} the value as a signed byte
 */
function asInt8(value) {
  const byte = ((value % 256) + 256) % 256;
  return byte >= 128 ? byte - 256 : byte;
}

/**
 * Advances the walk frame of a soldier and resets its cart image (native SoldierAdvance).
 * @param {Object} walker soldier record, updated in place
 * @param {number} routeMode terrain usage of the route (TerrainUsageIds.h)
 * @returns {Object} the same walker
 */
export function soldierAdvance(walker, routeMode) {
  walker.animationFrame += 1;
  if (walker.animationFrame >= SOLDIER_FRAMES) walker.animationFrame = 0;
  walker.cartImageId = 0;
  walker.crossCountrySpeedMultiplier = routeMode;
  return walker;
}

/**
 * Marks a soldier that stands on a flooded water tile dead (native SoldierRemove, WalkerSetStateDead; the walker tick
 * then deletes it), or advances it (native SoldierPrepare).
 * @param {Object} state city state with walkers and grids
 * @param {Object} walker soldier record
 * @param {number} routeMode terrain usage of the route
 * @param {number} floodplainMask water and floodplain flags that remove the soldier
 * @returns {Object | null} the advanced walker, or null when it was removed
 */
export function soldierPrepare(state, walker, routeMode, floodplainMask) {
  const flags = state.grids.terrain[walker.gridOffset];
  if ((flags & floodplainMask) === floodplainMask) {
    walker.state = WalkerState.Dead;
    return null;
  }
  return soldierAdvance(walker, routeMode);
}

/**
 * Facing of a soldier before it is published (native SoldierFacing): the attack direction while fighting, the previous
 * direction for a walker that has arrived, and otherwise its direction.
 * @param {Object} walker soldier record
 * @returns {number} facing, 0 to 7 (or a special value of the walker)
 */
export function soldierFacing(walker) {
  if (walker.actionState === WalkerAction.fighting) return asInt8(walker.attackDirection);
  if (asInt8(walker.direction) >= DIRECTIONS) return asInt8(walker.previousDirection);
  return asInt8(walker.direction);
}

/**
 * Facing of a volley soldier (native VolleyFacing): a formation that fired a missile keeps its walking direction.
 * @param {Object} state city state with formations
 * @param {Object} walker soldier record
 * @param {number} formationId formation of the soldier
 * @returns {number} facing
 */
export function volleyFacing(state, walker, formationId) {
  if (walker.actionState !== WalkerAction.fighting && state.formations[formationId]?.missileFired) {
    return asInt8(walker.direction);
  }
  return soldierFacing(walker);
}

/**
 * Publishes a facing relative to the city orientation into state.imageDirection (native PublishDirection); a negative
 * result wraps by eight facings.
 * @param {Object} state city state with orientation, updated (imageDirection)
 * @param {number} direction facing before the orientation
 * @returns {number} the published image direction, 0 to 7
 */
export function publishDirection(state, direction) {
  let value = direction - (state.orientation ?? 0);
  state.imageDirection = value;
  if (value < 0) {
    value += DIRECTIONS;
    state.imageDirection = value;
  }
  return value;
}

/**
 * Image offset of a fight frame (native FightImage): the first half of the walk frames fights in place, the second
 * half steps through the fight frames.
 * @param {number} frame combat delay of the soldier
 * @param {number} direction image direction
 * @param {number} fight first image of the fight group
 * @returns {number} image id
 */
export function fightImage(frame, direction, fight) {
  if (frame < FIGHT_FRAME_SPLIT) return direction + fight;
  return direction + Math.trunc((frame - FIGHT_FRAME_SPLIT) / 2) * DIRECTIONS + fight;
}

/**
 * Sets the image of a soldier of a walk group (native SoldierImage): the fight image while fighting, the volley image
 * of a regrouping archer when volley is set, the dying image, the fight-facing image, or the walk image of the frame.
 * @param {Object} walker soldier record, imageId updated in place
 * @param {number} direction image direction
 * @param {{walk: number, death: number, fight: number}} images first image of the walk, death and fight groups
 * @param {boolean} [volley=false] true for an archer, whose regrouping state draws the volley
 */
export function setSoldierImage(walker, direction, images, volley = false) {
  if (walker.actionState === WalkerAction.fighting) {
    walker.imageId = fightImage(walker.combatDelay, direction, images.fight);
  } else if (volley && walker.actionState === REGROUPING_ACTION) {
    walker.imageId = volleySoldierImage(walker.combatDelay, direction, images.fight);
  } else if (walker.actionState === WalkerAction.dying) {
    walker.imageId = dyingSoldierImage(walker.waitTicks, images.death);
  } else if (walker.direction === FIGHT_FACING) {
    walker.imageId = images.fight + Math.trunc(walker.animationFrame / 2) * DIRECTIONS + direction;
  } else {
    walker.imageId = images.walk + walker.animationFrame * DIRECTIONS + direction;
  }
}

/**
 * Sets the cart image and offsets of a chariot (native SoldierCart).
 * @param {Object} state city state with imageGroupBases
 * @param {Object} walker chariot record
 * @param {number} direction image direction
 */
export function setCartImage(state, walker, direction) {
  walker.cartImageId = groupBase(state, EnemySoldierImageGroup.chariotCart) + walker.animationFrame * DIRECTIONS + direction;
  walker.cartOffsetX = CART_OFFSETS[direction][0];
  walker.cartOffsetY = CART_OFFSETS[direction][1];
}

/**
 * Image group of a soldier set: the first group when the open play set is active, otherwise the second.
 * @param {Object} state city state with openPlay
 * @param {number[]} set [open play first group, second group]
 * @returns {{walk: number, death: number, fight: number}} the three group numbers
 */
function enemyGroups(state, set) {
  const group = state.openPlay ? set[0] : set[1];
  return { walk: group, death: group + 1, fight: group + 2 };
}

/**
 * Shared body of the walking enemy actions: prepare, tick, publish the facing and set the walk image.
 * @param {Object} state city state
 * @param {Object} walker soldier record
 * @param {number} routeMode terrain usage of the route
 * @param {number} floodplainMask flags that remove a soldier on a flooded tile
 * @param {Function} facingOf facing of the soldier after its tick
 * @param {Function} imageOf sets the image of the soldier, given the published direction
 */
function walkingAction(state, walker, routeMode, floodplainMask, facingOf, imageOf) {
  const prepared = soldierPrepare(state, walker, routeMode, floodplainMask);
  if (prepared === null) return;
  state.enemySoldierTick?.(state, walker);
  const direction = publishDirection(state, facingOf());
  imageOf(direction);
}

/** Terrain usage numbers of the enemy routes (TerrainUsageIds.h). */
const ROUTE = Object.freeze({ roads: 1, attack: 2 });
/** Floodplain removal mask: water and floodplain flags together (TerrainMaskWaterFloodplain). */
const WATER_FLOODPLAIN = LaunchTerrain.water | LaunchTerrain.floodplain;

/**
 * Enemy archer action (WalkerEnemyArcherActionLive, type 43): a volley facing and the archer walk image of the set.
 * @param {Object} state city state
 * @param {Object} walker archer record
 * @returns {void}
 */
export function updateEnemyArcher(state, walker) {
  const set = ENEMY_SET[InvaderType.enemyArcher];
  walkingAction(state, walker, ROUTE.roads, WATER_FLOODPLAIN,
    () => volleyFacing(state, walker, walker.formationIndex),
    (direction) => setSoldierImage(walker, direction, enemyImages(state, set), true));
}

/**
 * Enemy infantry action (WalkerEnemyInfantryActionLive, type 44): the facing and the infantry walk image.
 * @param {Object} state city state
 * @param {Object} walker infantry record
 * @returns {void}
 */
export function updateEnemyInfantry(state, walker) {
  walkingAction(state, walker, ROUTE.roads, WATER_FLOODPLAIN,
    () => soldierFacing(walker),
    (direction) => setSoldierImage(walker, direction, enemyImages(state, ENEMY_SET[InvaderType.enemyInfantry])));
}

/**
 * Enemy chariot action (WalkerEnemyChariotActionLive, type 45): the facing, the chariot walk image and its cart.
 * @param {Object} state city state
 * @param {Object} walker chariot record
 * @returns {void}
 */
export function updateEnemyChariot(state, walker) {
  walkingAction(state, walker, ROUTE.roads, WATER_FLOODPLAIN,
    () => soldierFacing(walker),
    (direction) => {
      setSoldierImage(walker, direction, enemyImages(state, ENEMY_SET[InvaderType.enemyChariot]));
      setCartImage(state, walker, direction);
    });
}

/**
 * Kingdom infantry action (WalkerKingdomInfantryActionLive, Egyptian infantry): the fight plays the sound and uses
 * the attack direction; the image is the kingdom infantry group.
 * @param {Object} state city state
 * @param {Object} walker infantry record
 * @returns {void}
 */
export function updateKingdomInfantry(state, walker) {
  const prepared = soldierPrepare(state, walker, ROUTE.attack, WATER_FLOODPLAIN);
  if (prepared === null) return;
  state.enemySoldierTick?.(state, walker);
  let facing = soldierFacing(walker);
  if (walker.actionState === WalkerAction.fighting) {
    requestWalkerSound(state, walker, 12, 2);
    facing = asInt8(walker.attackDirection);
  }
  const direction = publishDirection(state, facing);
  setSoldierImage(walker, direction, kingdomImages(state, KINGDOM_GROUP[InvaderType.egyptianInfantry]));
}

/**
 * Kingdom archer action (WalkerKingdomArcherActionLive): the fight uses the archer attack group with the published
 * image direction and returns early; otherwise the archer walk image is set.
 * @param {Object} state city state
 * @param {Object} walker archer record
 * @returns {void}
 */
export function updateKingdomArcher(state, walker) {
  const prepared = soldierPrepare(state, walker, ROUTE.attack, WATER_FLOODPLAIN);
  if (prepared === null) return;
  state.enemySoldierTick?.(state, walker);
  const direction = publishDirection(state, soldierFacing(walker));
  if (walker.actionState === WalkerAction.fighting) {
    requestWalkerSound(state, walker, 11, 2);
    walker.imageId = fightImage(walker.combatDelay, state.imageDirection,
      groupBase(state, EnemySoldierImageGroup.kingdomArcherAttack));
    return;
  }
  setSoldierImage(walker, direction, kingdomImages(state, KINGDOM_GROUP[InvaderType.egyptianArcher]));
}

/**
 * Kingdom chariot action (WalkerKingdomChariotActionLive): the fight uses the chariot attack group, otherwise the
 * chariot walk image; the cart follows in both cases.
 * @param {Object} state city state
 * @param {Object} walker chariot record
 * @returns {void}
 */
export function updateKingdomChariot(state, walker) {
  const prepared = soldierPrepare(state, walker, ROUTE.attack, WATER_FLOODPLAIN);
  if (prepared === null) return;
  state.enemySoldierTick?.(state, walker);
  let direction = publishDirection(state, soldierFacing(walker));
  if (walker.actionState === WalkerAction.fighting) {
    requestWalkerSound(state, walker, 13, 2);
    direction = state.imageDirection;
    walker.imageId = fightImage(walker.combatDelay, direction, groupBase(state, EnemySoldierImageGroup.kingdomChariotAttack));
  } else {
    setSoldierImage(walker, direction, kingdomImages(state, KINGDOM_GROUP[InvaderType.egyptianChariot]));
  }
  setCartImage(state, walker, direction);
}

/**
 * Image set of an enemy company: the first or second group of its set, with its death and fight groups.
 * @param {Object} state city state
 * @param {number[]} set [open play group, second group]
 * @returns {{walk: number, fight: number}} the first image of the walk and fight groups
 */
function enemyImages(state, set) {
  const groups = enemyGroups(state, set);
  return { walk: groupBase(state, groups.walk), death: groupBase(state, groups.death), fight: groupBase(state, groups.fight) };
}

/**
 * Image set of a kingdom soldier: the walk group with its death group and fight group after it.
 * @param {Object} state city state
 * @param {number} walkGroup walk group of the kingdom soldier
 * @returns {{walk: number, death: number, fight: number}} the first image of the walk, death and fight groups
 */
function kingdomImages(state, walkGroup) {
  return { walk: groupBase(state, walkGroup), death: groupBase(state, walkGroup + 1), fight: groupBase(state, walkGroup + 2) };
}

/**
 * Sheet archer action (WalkerEnemySkirmisherActionLive, WalkerBarbarianHeavyArcherActionLive): the volley facing, then
 * the sheet image of the walk or the fight, the volley, the corpse.
 * @param {Object} state city state
 * @param {Object} walker archer record
 * @param {number} routeMode terrain usage of the route
 * @param {boolean} prepare true to remove a soldier on a flooded tile first (SoldierPrepare)
 * @returns {void}
 */
function sheetArcherAction(state, walker, routeMode, prepare) {
  if (prepare && soldierPrepare(state, walker, routeMode, WATER_FLOODPLAIN) === null) return;
  if (!prepare) soldierAdvance(walker, routeMode);
  const formation = walker.formationIndex;
  state.enemySoldierTick?.(state, walker);
  const direction = publishDirection(state, volleyFacing(state, walker, formation));
  walker.imageId = sheetArcherImage(walker, direction, groupBase(state, SHEET_GROUP.infantryWalkAlternate));
}

/**
 * Skirmisher action (WalkerEnemySkirmisherActionLive, type 46): a sheet archer on the roads.
 * @param {Object} state city state
 * @param {Object} walker skirmisher record
 * @returns {void}
 */
export function updateEnemySkirmisher(state, walker) {
  sheetArcherAction(state, walker, ROUTE.roads, false);
}

/**
 * Barbarian heavy archer action (WalkerBarbarianHeavyArcherActionLive, type 52): a sheet archer on the preferred roads.
 * @param {Object} state city state
 * @param {Object} walker archer record
 * @returns {void}
 */
export function updateBarbarianHeavyArcher(state, walker) {
  sheetArcherAction(state, walker, PREFER_ROADS, true);
}

/**
 * Heavy archer action (WalkerEnemyHeavyArcherActionLive, type 47): the walk on the roads, the facing, and the sheet image
 * (the short corpse of a dying walker).
 * @param {Object} state city state
 * @param {Object} walker archer record
 * @returns {void}
 */
export function updateEnemyHeavyArcher(state, walker) {
  soldierAdvance(walker, ROUTE.roads);
  state.enemySoldierTick?.(state, walker);
  const direction = publishDirection(state, soldierFacing(walker));
  walker.imageId = sheetHeavyArcherImage(walker, direction, groupBase(state, SHEET_GROUP.infantryWalkAlternate));
}

/**
 * Heavy infantry action (WalkerEnemyHeavyInfantryActionLive, type 48): the walk on the preferred roads, the facing, and
 * the sheet image of the chariot walk alternate group.
 * @param {Object} state city state
 * @param {Object} walker infantry record
 * @returns {void}
 */
export function updateEnemyHeavyInfantry(state, walker) {
  soldierAdvance(walker, PREFER_ROADS);
  state.enemySoldierTick?.(state, walker);
  const direction = publishDirection(state, soldierFacing(walker));
  walker.imageId = sheetHeavyInfantryImage(walker, direction, groupBase(state, SHEET_GROUP.chariotWalkAlternate));
}

/** Walker type ids of the soldiers that only publish a facing (WalkerTypeIds.h). */
const FacingType = Object.freeze({ barbarianInfantry: 49, barbarianChariot: 50, barbarianArcher: 51, eliteInfantry: 53 });

/**
 * Barbarian infantry and chariot action (native FacingOnly): advance, tick and publish the facing; the native routine
 * sets no image.
 * @param {number} routeMode terrain usage of the route
 * @returns {(state: Object, walker: Object) => void} the update
 */
function facingOnly(routeMode) {
  return (state, walker) => {
    soldierAdvance(walker, routeMode);
    state.enemySoldierTick?.(state, walker);
    publishDirection(state, soldierFacing(walker));
  };
}

/**
 * Barbarian archer action (WalkerBarbarianArcherActionLive, type 51): advance, tick and publish the volley facing.
 * @param {Object} state city state
 * @param {Object} walker archer record
 * @returns {void}
 */
function updateBarbarianArcher(state, walker) {
  soldierAdvance(walker, ROUTE.attack);
  const formation = walker.formationIndex;
  state.enemySoldierTick?.(state, walker);
  publishDirection(state, volleyFacing(state, walker, formation));
}

/**
 * Elite infantry action (WalkerEnemyEliteInfantryActionLive, type 53): removed on a flooded tile, else advance, tick and
 * publish the facing.
 * @param {Object} state city state
 * @param {Object} walker infantry record
 * @returns {void}
 */
function updateEliteInfantry(state, walker) {
  if (soldierPrepare(state, walker, ROUTE.roads, WATER_FLOODPLAIN) === null) return;
  state.enemySoldierTick?.(state, walker);
  publishDirection(state, soldierFacing(walker));
}

/** Walker type ids of the bedouin and the formation sentry (WalkerTypeIds.h BedouinInfantry, KingdomSoldier). */
const BEDOUIN_TYPE = 99;
const FORMATION_SENTRY_TYPE = 57;
/** Action states of a bedouin: attack and corpse (BedouinLive.c). */
const BEDOUIN_ATTACK = 5;
const BEDOUIN_CORPSE = 4;
/** Image groups of the bedouin: walk, corpse and attack (ImageGroupBedouinWalk, Corpse, Attack). */
const BEDOUIN_GROUP = Object.freeze({ walk: 590, death: 591, fight: 592 });
/** Sound group and variant of a fighting bedouin. */
const BEDOUIN_SOUND = 10;
const BEDOUIN_SOUND_VARIANT = 2;
/** Image groups of the formation sentry: the infantry alternate sheet and the chariot walk of a deployed sentry. */
const SENTRY_SHEET_GROUP = 257;
const SENTRY_DEPLOYED_GROUP = 106;
/** Action state of a deployed soldier (SoldierActionDeployed). */
const DEPLOYED_ACTION = 12;
/** Image offsets in the sentry sheet: the corpse images and the walk images (MarkerWalkersLive.c). */
const SENTRY_CORPSE_OFFSET = 152;
const SENTRY_WALK_OFFSET = 48;

/**
 * Bedouin action (native WalkerBedouinActionLive, type 99): removed on a flooded tile; a member of a formation marked
 * by its herd byte dies; after the soldier tick the attack plays its sound and draws the attack frames, the corpse its
 * corpse frame, a walker facing the fight its fight frames, else the walk frame.
 * @param {Object} state city state
 * @param {Object} walker bedouin record
 * @returns {void}
 */
function updateBedouin(state, walker) {
  if (soldierPrepare(state, walker, ROUTE.attack, WATER_FLOODPLAIN) === null) return;
  if (state.formations?.[walker.formationIndex]?.herdKind) walker.state = WalkerState.Dead;
  state.enemySoldierTick?.(state, walker);
  let facing;
  if (walker.actionState === BEDOUIN_ATTACK) facing = asInt8(walker.attackDirection);
  else if (asInt8(walker.direction) >= DIRECTIONS) facing = asInt8(walker.previousDirection);
  else facing = asInt8(walker.direction);
  const direction = publishDirection(state, facing);
  const fight = groupBase(state, BEDOUIN_GROUP.fight);
  if (walker.actionState === BEDOUIN_ATTACK) {
    requestWalkerSound(state, walker, BEDOUIN_SOUND, BEDOUIN_SOUND_VARIANT);
    walker.imageId = fightImage(walker.combatDelay, state.imageDirection, fight);
  } else if (walker.actionState === BEDOUIN_CORPSE) {
    walker.imageId = dyingSoldierImage(walker.waitTicks, groupBase(state, BEDOUIN_GROUP.death));
  } else if (walker.direction === FIGHT_FACING) {
    walker.imageId = fight + (walker.animationFrame >> 1) * DIRECTIONS + direction;
  } else {
    walker.imageId = groupBase(state, BEDOUIN_GROUP.walk) + walker.animationFrame * DIRECTIONS + direction;
  }
}

/**
 * Formation sentry action (native WalkerFormationSentryActionLive, type 57): marked dead on a flooded tile; else it
 * counts as a kingdom soldier in the city, runs the soldier tick and draws from the infantry alternate sheet (the
 * chariot walk while deployed).
 * @param {Object} state city state with city
 * @param {Object} walker sentry record
 * @returns {void}
 */
function updateFormationSentry(state, walker) {
  if ((state.grids.terrain[walker.gridOffset] & WATER_FLOODPLAIN) === WATER_FLOODPLAIN) {
    walker.state = WalkerState.Dead;
    return;
  }
  if (state.city) state.city.kingdomSoldiersPresent = (state.city.kingdomSoldiersPresent ?? 0) + 1;
  soldierAdvance(walker, ROUTE.roads);
  state.enemySoldierTick?.(state, walker);
  const direction = publishDirection(state, soldierFacing(walker));
  const base = groupBase(state, SENTRY_SHEET_GROUP);
  if (walker.direction === FIGHT_FACING) walker.imageId = base + Math.trunc((walker.combatDelay - FIGHT_FRAME_SPLIT) / 2) * DIRECTIONS + direction;
  if (walker.actionState === WalkerAction.fighting) {
    walker.imageId = fightImage(walker.combatDelay, direction, base);
  } else if (walker.actionState === DEPLOYED_ACTION) {
    walker.imageId = groupBase(state, SENTRY_DEPLOYED_GROUP) + direction;
  } else if (walker.actionState === WalkerAction.dying) {
    walker.imageId = dyingSoldierImage(walker.waitTicks, base + SENTRY_CORPSE_OFFSET);
  } else {
    walker.imageId = base + walker.animationFrame * DIRECTIONS + SENTRY_WALK_OFFSET + direction;
  }
}

/**
 * Walker updates of the enemy and kingdom soldiers, keyed by walker type id; the walker tick uses them instead of the
 * generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const ENEMY_SOLDIER_UPDATES = Object.freeze({
  [FacingType.barbarianInfantry]: facingOnly(ROUTE.attack),
  [FacingType.barbarianChariot]: facingOnly(ROUTE.roads),
  [FacingType.barbarianArcher]: updateBarbarianArcher,
  [FacingType.eliteInfantry]: updateEliteInfantry,
  [BEDOUIN_TYPE]: updateBedouin,
  [FORMATION_SENTRY_TYPE]: updateFormationSentry,
  [SheetType.skirmisher]: updateEnemySkirmisher,
  [SheetType.heavyArcher]: updateEnemyHeavyArcher,
  [SheetType.heavyInfantry]: updateEnemyHeavyInfantry,
  [SheetType.barbarianHeavyArcher]: updateBarbarianHeavyArcher,
  [InvaderType.enemyArcher]: updateEnemyArcher,
  [InvaderType.enemyInfantry]: updateEnemyInfantry,
  [InvaderType.enemyChariot]: updateEnemyChariot,
  [InvaderType.egyptianInfantry]: updateKingdomInfantry,
  [InvaderType.egyptianArcher]: updateKingdomArcher,
  [InvaderType.egyptianChariot]: updateKingdomChariot,
});

