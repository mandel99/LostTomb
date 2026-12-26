/**
 * Hunters walk out of a hunting lodge, chase and shoot the nearest herd animal, pack the carcass and carry it home.
 * Also the festival priests: they walk to the festival square, dance and leave. WALKER_UPDATES maps the walker type
 * id to its update (hunter and festival priest).
 *
 * Original owners: game/walker/HunterLive.c (WalkerHunterActionLive, HunterChase, HunterCloseIn, HunterImage,
 * HunterGroups), game/walker/HunterTargetLive.c (the hunt target rule, see huntTargetOf),
 * game/walker/FestivalPriestLive.c (WalkerFestivalPriestActionLive, PriestImageGroup).
 *
 * The prey search is the native HerdFindReachableTarget (findPrey below), or state.walkerHooks.findPrey when supplied.
 * The melee is state.walkerHooks.melee or meleeTick (combat.js); the arrow is createProjectile and the bow sound the
 * request of walkerSoundRequests.js (state.walkerHooks.playSound overrides it); the ferry queue test is
 * state.walkerHooks.queuedForFerry (hostConfig.js). The carcass adds its 100 food to the lodge's storedAmount as the
 * native does; the festival square location is the festivalSquareX and festivalSquareY of the city record (-1 when none); the priest's appearance is
 * kept in walker.resourceId.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { BuildingType, buildingGroupIndex } from "../buildMenu.js";
import { WalkerDirection, removeHeldRoute } from "../walkers.js";
import { TerrainUsage } from "../routeSearch.js";
import { createCrtRandom, crtRandomNext } from "../random.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, rawImageFacing, moveWalker, advanceAnimation } from "./common.js";
import { AnimalAction } from "./herdAnimals.js";
import { isHerdAnimal, corpseWaitTick, meleeTick } from "../military/combat.js";
import { createProjectile, unitTargetDirection } from "../military/projectiles.js";
import { huntPalette } from "../animalTerrain.js";
import { requestWalkerSound, MELEE_VARIANT } from "../walkerSoundRequests.js";
import { createLandRouting, routeFindLandFallbackIndex } from "../vegetationGrowth.js";
import { corpseFrame } from "../corpseFrames.js";
import { typeGroup, walkerIdsOf } from "../recordIndex.js";

/** Animals of the herds. */
const HERD_ANIMALS = typeGroup((type) => isHerdAnimal(type));

/** Walker type ids of the hunter and the festival priest (game/walker/WalkerTypeIds.h). */
export const HUNTER_TYPE = 73;
export const FESTIVAL_PRIEST_TYPE = 91;

/** Hunter action states (game/walker/WalkerActionIds.h HunterAction). */
export const HunterAction = Object.freeze({
  searching: 8,
  chasing: 9,
  packing: 10,
  toCarcass: 11,
  returning: 12,
  goingHome: 13,
  resting: 14,
  shooting: 15,
});

/** Festival priest action states (game/walker/WalkerActionIds.h FestivalPriestAction). */
export const FestivalPriestAction = Object.freeze({ created: 8, goingToSquare: 9, moving: 10, dancing: 11 });

/** Motion states shared by the walkers (WalkerMotionIds.h dying 4, fighting 5, on ferry 6, waiting for ferry 7). */
const DYING = 4;
const FIGHTING = 5;
const ON_FERRY = 6;
const WAITING_FOR_FERRY = 7;

/** Frames of the hunter walk (HunterLive.c HunterFrames) and of the shot (ShotFrames). */
const HUNTER_FRAMES = 12;
const SHOT_FRAMES = 12;
/** Search range of the prey from the walk (SearchRange) and the chase closing range (ChaseRange). */
const SEARCH_RANGE = 1000;
const CHASE_RANGE = 6;
/** Search range from the home (HomeSearchRange) and the shooting distance (ShootDistance). */
const HOME_SEARCH_RANGE = 100;
const SHOOT_DISTANCE = 2;
/** Ticks of the shooting state before the hunter goes back to searching (ShootTicks). */
const SHOOT_TICKS = 300;
/** Tick of the bow sound and of the arrow (SoundTick). */
const SOUND_TICK = 9;
/** Sound group of the bow by palette 0 to 2 (HunterLive: 16, 14 and 15; the other palettes are silent). */
const BOW_SOUNDS = Object.freeze([16, 14, 15]);
/** Ticks before a blocked hunter searches again (RetryTicks), ticks of packing (PackTicks), ferry wait (FerryWaitTicks). */
const RETRY_TICKS = 20;
const PACK_TICKS = 18;
const FERRY_WAIT_TICKS = 100;
/** Food stored by one carcass (CarcassAmount). */
const CARCASS_AMOUNT = 100;
/** Terrain usage of a hunter (HunterTerrainUsage). */
const HUNTER_TERRAIN_USAGE = 3;
/** Projectile type of the hunter's arrow (HunterLive.c ArrowProjectile). */
const ARROW_PROJECTILE = 74;

/**
 * Image groups of the hunter per palette: walk, death, shoot, carry, pack, fight and carry-fight (HunterGroups).
 * @type {readonly (readonly number[])[]}
 */
const HUNTER_GROUPS = Object.freeze([
  Object.freeze([223, 224, 225, 223, 223, 225, 225]),
  Object.freeze([613, 614, 615, 619, 618, 616, 617]),
  Object.freeze([84, 85, 86, 90, 89, 87, 88]),
]);
/** Indexes into the hunter image groups. */
const GROUP = Object.freeze({ walk: 0, death: 1, shoot: 2, carry: 3, pack: 4, fight: 5, carryFight: 6 });

/** Walker slots the prey search scans, and the most candidates it keeps (native HerdFindReachableTarget). */
const PREY_WALKER_SLOTS = 2000;
const PREY_CANDIDATE_LIMIT = 30;
/** Width of the city grid in tiles. */
const PREY_GRID_WIDTH = 228;
/** Motion state of a dying walker (WalkerMotionIds.h). */
const DYING_ACTION = 4;

/**
 * Finds the prey of a hunter (native HerdFindReachableTarget): up to thirty living herd animals that no other lodge
 * has reserved are the candidates, and the land fallback walk from the point picks the first one it reaches. The
 * search fails when the hunter's own route is longer than the range; on success the hunter's route is dropped.
 * @param {Object} state city state with walkers, grids and mapOrigin
 * @param {number} x column of the hunter
 * @param {number} y row of the hunter
 * @param {number} range longest own route length accepted
 * @param {Object} [hunter] the hunter's walker record (its lodge reserves the prey)
 * @returns {number} the walker id of the prey, or 0 when none is reachable
 */
export function findPrey(state, x, y, range, hunter) {
  if (state.walkerHooks?.findPrey) return state.walkerHooks.findPrey(state, x, y, range);
  const origin = state.mapOrigin ?? 0;
  const targets = [];
  const ids = [];
  const last = Math.min(state.walkers.length, PREY_WALKER_SLOTS);
  for (const id of walkerIdsOf(state, HERD_ANIMALS)) {
    if (id >= last || ids.length >= PREY_CANDIDATE_LIMIT) break;
    const walker = state.walkers[id];
    if (!walker || walker.state !== WalkerState.Alive || !isHerdAnimal(walker.type)) continue;
    if (walker.actionState === DYING_ACTION || walker.actionState === AnimalAction.killed) continue;
    const reservation = walker.hunterBuildingId ?? 0;
    if (reservation && reservation !== hunter?.buildingId) continue;
    ids.push(id);
    targets.push(origin + walker.x + walker.y * PREY_GRID_WIDTH);
  }
  if (ids.length === 0 || !state.grids?.citizenRouting) return 0;
  const selected = routeFindLandFallbackIndex(createLandRouting(state), x, y, Int32Array.from(targets), 0, ids.length, origin);
  if (selected === 0) return 0;
  if ((hunter?.routeLength ?? 0) > range) return 0;
  // WalkerDetachSlotLink: the hunter releases its route slot through the host hook (walkerRouteSlots.js detachRouteSlot).
  if (hunter) state.cargoHooks?.detachSlot?.(state, hunter);
  return ids[selected - 1];
}

/**
 * Turns a hunter toward the home road tile and sets it as the destination (native HunterGoHome).
 * @param {Object} state city state
 * @param {Object} walker hunter walker record
 * @param {number} action action state to enter
 * @returns {void}
 */
function goHome(state, walker, action) {
  const home = buildingOf(state, walker.buildingId);
  walker.actionState = action;
  if (home) {
    walker.destinationX = home.roadAccessX ?? home.x;
    walker.destinationY = home.roadAccessY ?? home.y;
  }
}

/**
 * Starts a chase of a prey walker (native HunterChase).
 * @param {Object} state city state
 * @param {Object} walker hunter walker record
 * @param {number} preyId prey walker id
 * @returns {void}
 */
function chase(state, walker, preyId) {
  const prey = state.walkers[preyId];
  walker.destinationX = prey.x;
  walker.destinationY = prey.y;
  walker.hunterPreyId = preyId;
  removeHeldRoute(walker);
  if (prey.actionState === HunterAction.returning) return;
  prey.hunterBuildingId = walker.buildingId;
  walker.actionState = HunterAction.chasing;
}

/**
 * Closes in on a prey: shoots it once within the shooting distance (native HunterCloseIn).
 * @param {Object} state city state
 * @param {Object} walker hunter walker record
 * @param {number} preyId prey walker id
 * @returns {void}
 */
function closeIn(state, walker, preyId) {
  const prey = state.walkers[preyId];
  removeHeldRoute(walker);
  walker.destinationX = prey.x;
  walker.destinationY = prey.y;
  if (prey.actionState === HunterAction.returning) return;
  prey.hunterBuildingId = walker.buildingId;
  const dx = Math.abs(walker.x - prey.x);
  const dy = Math.abs(walker.y - prey.y);
  if (Math.max(dx, dy) > SHOOT_DISTANCE) return;
  walker.direction = unitTargetDirection(walker.x, walker.y, prey.x, prey.y).direction;
  walker.actionState = HunterAction.shooting;
  walker.waitTicks = 0;
}

/**
 * Sets the hunter image of its action (native HunterImage).
 * @param {Object} state city state with palette and orientation
 * @param {Object} walker hunter walker record
 * @param {number} shotFrame frame of the shot
 * @returns {void}
 */
function hunterImage(state, walker, shotFrame) {
  const groups = HUNTER_GROUPS[Math.min(huntPalette(state), 2)];
  const direction = rawImageFacing(walker, state);
  const carrying = walker.actionStateBeforeWait === HunterAction.returning;
  switch (walker.actionState) {
    case DYING:
      setImage(walker, groups[GROUP.death], corpseFrame(walker.waitTicks));
      return;
    case FIGHTING:
      setImage(walker, groups[carrying ? GROUP.carryFight : GROUP.fight], walker.animationFrame * 8 + direction);
      return;
    case ON_FERRY:
      return;
    case WAITING_FOR_FERRY:
      setImage(walker, groups[carrying ? GROUP.carry : GROUP.walk], direction);
      return;
    case HunterAction.packing:
      setImage(walker, groups[GROUP.pack], walker.waitTicks * 8 + direction);
      return;
    case HunterAction.returning:
      setImage(walker, groups[GROUP.carry], walker.animationFrame * 8 + direction);
      return;
    case HunterAction.resting:
      setImage(walker, 0, 0);
      return;
    case HunterAction.shooting:
      setImage(walker, groups[GROUP.shoot], shotFrame * 8 + direction);
      return;
    default:
      setImage(walker, groups[GROUP.walk], walker.animationFrame * 8 + direction);
  }
}

/**
 * Updates one hunter for one tick (native WalkerHunterActionLive): the search, the chase, the shot, the carcass and
 * the walk home.
 * @param {Object} state city state with buildings, walkers, palette, rng and optional walkerHooks
 * @param {Object} walker hunter walker record
 * @returns {void}
 */
export function updateHunter(state, walker) {
  walker.terrainUsage = HUNTER_TERRAIN_USAGE;
  walker.useCrossCountry = 0;
  walker.isGhost = 0;
  walker.waitTicks ??= 0;
  const home = buildingOf(state, walker.buildingId);
  if (!home || home.state !== BuildingState.InUse) {
    setDead(walker);
    return;
  }
  const wrapped = advanceWrapped(walker, HUNTER_FRAMES);
  let shotFrame = 0;
  switch (walker.actionState) {
    case FIGHTING:
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case DYING:
      (state.walkerHooks?.corpseTick ?? corpseWaitTick)(state, walker);
      break;
    case HunterAction.resting:
      walker.isGhost = 1;
      walker.waitTicks -= 1;
      if (walker.waitTicks <= 0) {
        walker.actionState = HunterAction.searching;
        walker.animationFrame = 0;
      }
      break;
    case HunterAction.searching: {
      walker.waitTicks -= 1;
      walker.direction = walker.previousDirection;
      if (walker.waitTicks > 0) break;
      const prey = findPrey(state, walker.x, walker.y, SEARCH_RANGE, walker);
      if (prey) {
        chase(state, walker, prey);
        break;
      }
      goHome(state, walker, HunterAction.goingHome);
      if (walker.destinationX === walker.x && walker.destinationY === walker.y) {
        walker.isGhost = 1;
        setDead(walker);
        return;
      }
      removeHeldRoute(walker);
      break;
    }
    case HunterAction.chasing:
      moveWalker(state, walker);
      if (walker.direction === WalkerDirection.reroute) {
        removeHeldRoute(walker);
        walker.actionState = HunterAction.searching;
        walker.waitTicks = RETRY_TICKS;
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (wrapped || walker.direction === WalkerDirection.arrived) {
        const prey = findPrey(state, walker.x, walker.y, CHASE_RANGE, walker);
        if (prey) closeIn(state, walker, prey);
        else if (walker.direction === WalkerDirection.arrived) goHome(state, walker, HunterAction.goingHome);
      }
      break;
    case HunterAction.shooting:
      shotFrame = walker.waitTicks;
      if (walker.waitTicks === SOUND_TICK) {
        if (state.walkerHooks?.playSound) state.walkerHooks.playSound(state, walker, huntPalette(state));
        else if (BOW_SOUNDS[huntPalette(state)] !== undefined) requestWalkerSound(state, walker, BOW_SOUNDS[huntPalette(state)], MELEE_VARIANT);
        createProjectile(state, walker.id, walker.x, walker.y, walker.destinationX, walker.destinationY, ARROW_PROJECTILE);
      }
      if (shotFrame >= SHOT_FRAMES) shotFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > SHOOT_TICKS) walker.actionState = HunterAction.searching;
      break;
    case HunterAction.toCarcass:
      moveWalker(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        const prey = state.walkers[walker.hunterPreyId];
        if (walker.hunterPreyId !== 0 && prey && prey.gridOffset === walker.gridOffset
          && prey.state !== WalkerState.Unused && prey.actionState === HunterAction.returning) {
          setDead(prey);
          walker.actionState = HunterAction.packing;
          walker.waitTicks = 0;
        } else {
          walker.actionState = HunterAction.searching;
          walker.waitTicks = RETRY_TICKS;
        }
      } else if (walker.direction === WalkerDirection.reroute) {
        removeHeldRoute(walker);
        walker.actionState = HunterAction.searching;
        walker.waitTicks = 0;
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    case HunterAction.packing: {
      const limit = huntPalette(state) ? PACK_TICKS : 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > limit) {
        goHome(state, walker, HunterAction.returning);
        removeHeldRoute(walker);
      }
      break;
    }
    case HunterAction.returning:
      moveWalker(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        setDead(walker);
        home.storedAmount = (home.storedAmount ?? 0) + CARCASS_AMOUNT;
      } else {
        routeEnd(walker);
      }
      break;
    case HunterAction.goingHome:
      moveWalker(state, walker);
      if (wrapped) {
        const prey = findPrey(state, walker.x, walker.y, HOME_SEARCH_RANGE, walker);
        if (prey) chase(state, walker, prey);
      }
      if (walker.direction === WalkerDirection.arrived) {
        removeHeldRoute(walker);
        setDead(walker);
        walker.waitTicks = 0;
      } else {
        routeEnd(walker);
      }
      break;
    case WAITING_FOR_FERRY:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > FERRY_WAIT_TICKS) {
        walker.waitTicks = 0;
        const queued = state.walkerHooks?.queuedForFerry ? state.walkerHooks.queuedForFerry(state, walker) : false;
        if (!queued) walker.actionState = HunterAction.searching;
      }
      break;
    case ON_FERRY:
      walker.isGhost = 1;
      break;
    default:
      walker.actionState = HunterAction.searching;
      break;
  }
  hunterImage(state, walker, shotFrame);
}

/**
 * Advances a walker's animation frame and reports whether it wrapped (native HunterFrames wrap).
 * @param {Object} walker walker record
 * @param {number} frames frames before the wrap
 * @returns {boolean} true when the frame wrapped to 0 this tick
 */
function advanceWrapped(walker, frames) {
  walker.animationFrame += 1;
  if (walker.animationFrame >= frames) {
    walker.animationFrame = 0;
    return true;
  }
  return false;
}

/**
 * Clears the destination of a blocked walker, or removes a lost one (native HunterRouteEnd).
 * @param {Object} walker walker record
 * @returns {void}
 */
function routeEnd(walker) {
  if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
  else if (walker.direction === WalkerDirection.lost) setDead(walker);
}

/**
 * Palette-free priest image group by temple: the native PriestImageGroup switch over the home building type.
 * @type {Readonly<Record<number, {group: number, appearance: number}>>}
 */
const PRIEST_GROUPS = Object.freeze({
  [BuildingType.Bandstand]: { group: 230, appearance: 16 },
  [BuildingType.Conservatory]: { group: 230, appearance: 16 },
  [BuildingType.Booth]: { group: 169, appearance: 15 },
  [BuildingType.SenetHouse]: { group: 169, appearance: 15 },
  [BuildingType.JugglerSchool]: { group: 169, appearance: 15 },
  [BuildingType.Pavilion]: { group: 167, appearance: 17 },
  [BuildingType.DanceSchool]: { group: 167, appearance: 17 },
  [BuildingType.ScribalSchool]: { group: 96, appearance: 29 },
  [BuildingType.Library]: { group: 96, appearance: 29 },
  [BuildingType.Zoo]: { group: 679, appearance: 105 },
});

/** Festival priest image group per temple god index (native templeGod switch: Osiris 0, Ra 1, Seth 3, Bast 4). */
const TEMPLE_GROUPS = Object.freeze({ 0: 236, 1: 249, 3: 232, 4: 247 });
/** Festival priest image group of any other god (native default of the templeGod switch). */
const OTHER_TEMPLE_GROUP = 226;

/**
 * Image group and appearance of the priest from the home building (native PriestImageGroup).
 * @param {Object} state city state with buildings
 * @param {Object} home home building record
 * @returns {{group: number, appearance: number}} image group and appearance byte
 */
export function priestImageOf(state, home) {
  const fallback = { group: 238, appearance: 40 };
  if (!home) return fallback;
  const type = home.buildingType;
  if (PRIEST_GROUPS[type]) return PRIEST_GROUPS[type];
  if (type >= BuildingType.HouseCommonManor && type <= BuildingType.HousePalatialEstate) return fallback;
  if (isTempleType(type)) {
    return { group: TEMPLE_GROUPS[buildingGroupIndex(home)] ?? OTHER_TEMPLE_GROUP, appearance: 27 };
  }
  return fallback;
}

/**
 * Whether a building type is a temple (the native temple dispatch of PriestImageGroup).
 * @param {number} type building type id
 * @returns {boolean} true for the temple types
 */
function isTempleType(type) {
  return [BuildingType.TempleOsiris, BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth,
    BuildingType.TempleBast, BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa,
    BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast,
    BuildingType.TempleGod5, BuildingType.TempleComplexGod5].includes(type);
}

/** Frames of the priest's walk animation (FestivalPriestLive.c PriestFrames) and dance ticks (PriestDanceTicks). */
const PRIEST_FRAMES = 12;
const PRIEST_DANCE_TICKS = 10;

/**
 * Picks a random tile within 5 of the festival square for the priest (native CrtRandomNext * 5 / 32768).
 * @param {Object} state city state with crtRandom
 * @param {number} origin festival column or row
 * @returns {number} origin plus a random offset from 0 to 4
 */
function festivalOffset(state, origin) {
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  return origin + Math.trunc((crtRandomNext(state.crtRandom) * 5) / 32768);
}

/**
 * Updates one festival priest for one tick (native WalkerFestivalPriestActionLive).
 * @param {Object} state city state with buildings, rng, festival {x, y} and orientation
 * @param {Object} walker priest walker record
 * @returns {void}
 */
export function updateFestivalPriest(state, walker) {
  walker.useCrossCountry = 0;
  walker.maxRoamLength = 384;
  walker.festivalWaitTicks ??= 0;
  advanceAnimation(walker, PRIEST_FRAMES);
  const festival = { x: state.city?.festivalSquareX ?? -1, y: state.city?.festivalSquareY ?? -1 };
  switch (walker.actionState) {
    case FestivalPriestAction.created:
      walker.terrainUsage = TerrainUsage.roads;
      walker.festivalWaitTicks = PRIEST_DANCE_TICKS;
      walker.destinationX = festival.x + 2;
      walker.destinationY = festival.y + 2;
      walker.actionState = FestivalPriestAction.moving;
      break;
    case FestivalPriestAction.goingToSquare:
      walker.terrainUsage = TerrainUsage.any;
      if (festival.x === -1 || festival.y === -1) {
        setDead(walker);
        setImage(walker, 0, 0);
        return;
      }
      do {
        walker.destinationX = festivalOffset(state, festival.x);
        walker.destinationY = festivalOffset(state, festival.y);
      } while (walker.destinationX === walker.x && walker.destinationY === walker.y);
      walker.actionState = FestivalPriestAction.moving;
      break;
    case FestivalPriestAction.moving:
      moveWalker(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        walker.direction = walker.previousDirection;
        walker.actionState = FestivalPriestAction.dancing;
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute) {
        removeHeldRoute(walker);
        walker.direction = walker.previousDirection;
        walker.actionState = FestivalPriestAction.dancing;
        walker.festivalWaitTicks = 0;
      }
      break;
    case FestivalPriestAction.dancing:
      walker.festivalWaitTicks -= 1;
      if (walker.festivalWaitTicks <= 0) setDead(walker);
      else walker.actionState = FestivalPriestAction.goingToSquare;
      break;
    default:
      walker.actionState = FestivalPriestAction.goingToSquare;
      walker.terrainUsage = TerrainUsage.roads;
      break;
  }
  const home = buildingOf(state, walker.buildingId);
  const priest = priestImageOf(state, home);
  walker.resourceId = priest.appearance;
  setImage(walker, priest.group, walker.animationFrame * 8 + rawImageFacing(walker, state));
}

/**
 * Update function per hunter and festival priest type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [HUNTER_TYPE]: updateHunter,
  [FESTIVAL_PRIEST_TYPE]: updateFestivalPriest,
});

