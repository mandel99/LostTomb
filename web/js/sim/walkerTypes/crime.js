/**
 * Criminals and the walkers that catch them: the thief (criminal) lurks, goes to a building and steals; the tomb
 * robber does the same at the royal tombs and monuments; the constable and the magistrate patrol from their post and
 * return to it. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/CriminalLive.c (WalkerThiefActionLive, ThiefRob, WalkerTombRobberActionLive,
 * TombRobberRob, TombRobberEntry), game/walker/LawWalkersLive.c (WalkerConstableActionLive,
 * WalkerMagistrateActionLive, LocalLawWalkerAction), game/platform/WindowsSimulation.c (image groups).
 *
 * Not ported yet: the money effects of a theft and of a robbery (state.walkerHooks.robBuilding(state, walker,
 * buildingId, percent) and robTomb(state, walker, buildingId) run them; without the hooks nothing is stolen but the
 * walker still reaches and leaves), the warnings, the criminal search of the constable (state.walkerHooks.
 * lookForCriminals), the target choice of a criminal (state.walkerHooks.findCrimeTarget, else no target and the
 * criminal leaves), the chase and the combat hooks, the tomb entry points (the walk goes to the tomb's road tile), and
 * the speed schedule (two route steps per tick for the running criminals, one for the patrols).
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { WalkerDirection, routeTick } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, imageFacing, routeStep, advanceAnimation, findRoadWithin } from "./common.js";

/** Walker type ids of the thieves and the law walkers (game/walker/WalkerTypeIds.h). */
export const CrimeType = Object.freeze({ criminal: 23, tombRobber: 24, constable: 88, magistrate: 89 });

/** Criminal action states (game/walker/WalkerActionIds.h CriminalAction; tomb robber uses the same states). */
export const CriminalAction = Object.freeze({ lurking: 8, goingToTarget: 9, unseenTheft: 10 });
/** Law walker action states (game/walker/WalkerActionIds.h LawWalkerAction). */
export const LawWalkerAction = Object.freeze({
  created: 8,
  enterExit: 9,
  roaming: 10,
  returning: 11,
  chasing: 14,
});

/** Motion states (WalkerMotionIds.h dying 4, fighting 5). */
const DYING = 4;
const FIGHTING = 5;

/** Frames of the thief walk (ThiefFrames) and the lurk and theft ticks (LurkTicks, UnseenTheftTicks). */
const THIEF_FRAMES = 12;
const LURK_TICKS = 40;
const UNSEEN_THEFT_TICKS = 10;
/** Share in percent of a building's money a thief steals per difficulty level (ThiefStealPercent). */
const THIEF_STEAL_PERCENT = Object.freeze([3, 6, 9, 12, 15]);
/** Royal-tomb penalty per difficulty level (TombRobberKingdomPenalty), kept for the tomb robber hook. */
const TOMB_PENALTY = Object.freeze([-2, -4, -6, -8, -10]);
/** Ticks of the random lurk before a target (RandomGenerator % 10 in the default case). */
const LURK_SPAN = 10;
/** Maximum roam length of a law walker in tiles (LawWalkersLive.c MaxRoam). */
const LAW_MAX_ROAM = 640;
/** Frames of the law walker walk (LawFrames) and the road radius of the home (HomeRoadRadius). */
const LAW_FRAMES = 12;
const HOME_ROAD_RADIUS = 2;
/** Building types of the royal tombs and monuments (BuildingTypeIds.h, the tomb robber's targets). */
const TOMB_TYPES = Object.freeze([BuildingType.Pyramid, BuildingType.Mausoleum, BuildingType.SmallRoyalTomb,
  BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb]);

/** Image groups of the criminals and the law walkers (WindowsSimulation.c and ImageGroups.h). */
export const CRIME_IMAGES = Object.freeze({
  thief: { walk: 71, corpse: 72 },
  tombRobber: { walk: 687, corpse: 688 },
  constable: { walk: 59, corpse: 60, attack: 61 },
  magistrate: { walk: 251, corpse: 252 },
});

/**
 * Lets the walker lurk for a while and then picks its target (native lurk branch of ThiefActionLive).
 * @param {Object} state city state with rng and optional walkerHooks
 * @param {Object} walker criminal walker record
 * @returns {void}
 */
function lurk(state, walker) {
  walker.waitTicks += 1;
  if (walker.waitTicks <= LURK_TICKS) return;
  const target = state.walkerHooks?.findCrimeTarget ? state.walkerHooks.findCrimeTarget(state, walker) : 0;
  if (!target) {
    setDead(walker);
    return;
  }
  const building = buildingOf(state, target);
  walker.actionState = CriminalAction.goingToTarget;
  walker.destinationX = building?.roadAccessX ?? building?.x ?? walker.x;
  walker.destinationY = building?.roadAccessY ?? building?.y ?? walker.y;
  walker.criminalTargetId = target;
  walker.waitTicks = 0;
}

/**
 * Steals from a building the criminal reached (native ThiefRob): the share of the building's money for the difficulty,
 * through the robBuilding hook.
 * @param {Object} state city state with difficulty and optional walkerHooks
 * @param {Object} walker criminal walker record
 * @param {number} buildingId target building id
 * @returns {void}
 */
function thiefRob(state, walker, buildingId) {
  const building = buildingOf(state, buildingId);
  if (!building || building.state !== BuildingState.InUse) return;
  const percent = THIEF_STEAL_PERCENT[state.difficulty ?? 0] ?? THIEF_STEAL_PERCENT[0];
  state.walkerHooks?.robBuilding?.(state, walker, buildingId, percent);
}

/**
 * Updates one thief for one tick (native WalkerThiefActionLive).
 * @param {Object} state city state with buildings, rng, orientation and optional walkerHooks
 * @param {Object} walker criminal walker record
 * @returns {void}
 */
export function updateCriminal(state, walker) {
  walker.terrainUsage = 0;
  walker.cartImageId = 0;
  advanceAnimation(walker, THIEF_FRAMES);
  switch (walker.actionState) {
    case DYING:
      state.walkerHooks?.corpseTick?.(state, walker);
      break;
    case FIGHTING:
      state.walkerHooks?.melee?.(state, walker);
      break;
    case CriminalAction.lurking:
      lurk(state, walker);
      break;
    case CriminalAction.goingToTarget:
      routeStep(state, walker);
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        thiefRob(state, walker, walker.criminalTargetId);
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    case CriminalAction.unseenTheft:
      walker.waitTicks += 1;
      if (walker.waitTicks <= UNSEEN_THEFT_TICKS) break;
      state.walkerHooks?.unseenTheft?.(state, walker);
      setDead(walker);
      break;
    default:
      walker.actionState = CriminalAction.lurking;
      walker.waitTicks = state.rng.advance().random1_15Bit % LURK_SPAN;
      break;
  }
  setCrimeImage(state, walker, CRIME_IMAGES.thief);
}

/**
 * Sets the image of a criminal or tomb robber: the corpse while it dies, else the walk frame.
 * @param {Object} state city state with orientation
 * @param {Object} walker walker record
 * @param {{walk: number, corpse: number}} images image groups of the type
 * @returns {void}
 */
function setCrimeImage(state, walker, images) {
  if (walker.actionState === DYING) {
    setImage(walker, images.corpse, Math.min(Math.floor(walker.waitTicks / 2), 63));
    return;
  }
  setImage(walker, images.walk, walker.animationFrame * 8 + imageFacing(walker, state));
}

/**
 * Whether a building is one of the tomb robber's targets and what it is worth (native TombRobberRob): the monument
 * and royal-tomb branches reach the kingdom penalty through the robTomb hook.
 * @param {Object} state city state with optional walkerHooks
 * @param {Object} walker tomb robber walker record
 * @param {number} buildingId target building id
 * @returns {void}
 */
function tombRob(state, walker, buildingId) {
  const building = buildingOf(state, buildingId);
  if (!building || building.state !== BuildingState.InUse) return;
  const penalty = TOMB_PENALTY[state.difficulty ?? 0] ?? TOMB_PENALTY[0];
  state.walkerHooks?.robTomb?.(state, walker, buildingId, penalty);
}

/**
 * Updates one tomb robber for one tick (native WalkerTombRobberActionLive). The tomb walk ends at the tomb's road tile.
 * @param {Object} state city state with buildings, grids, rng, orientation and optional walkerHooks
 * @param {Object} walker tomb robber walker record
 * @returns {void}
 */
export function updateTombRobber(state, walker) {
  walker.terrainUsage = 3;
  walker.cartImageId = 0;
  advanceAnimation(walker, THIEF_FRAMES);
  switch (walker.actionState) {
    case DYING:
      state.walkerHooks?.corpseTick?.(state, walker);
      break;
    case FIGHTING:
      state.walkerHooks?.melee?.(state, walker);
      break;
    case CriminalAction.lurking:
      lurk(state, walker);
      break;
    case CriminalAction.goingToTarget:
      routeStep(state, walker);
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        tombRob(state, walker, walker.criminalTargetId);
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    default:
      walker.actionState = CriminalAction.lurking;
      walker.waitTicks = state.rng.advance().random1_15Bit % LURK_SPAN;
      break;
  }
  setCrimeImage(state, walker, CRIME_IMAGES.tombRobber);
}

/**
 * Whether a building type is a royal tomb or monument for the tomb robber.
 * @param {number} type building type id
 * @returns {boolean} true for the tomb types
 */
export function isTombTarget(type) {
  return TOMB_TYPES.includes(type);
}

/**
 * Updates one constable or magistrate for one tick (native LocalLawWalkerAction): created at the post, enters and
 * leaves the city, roams, returns home and chases a criminal.
 * @param {Object} state city state with buildings, grids, rng, orientation and optional walkerHooks
 * @param {Object} walker law walker record
 * @param {boolean} constable whether the walker is a constable (it also looks for criminals)
 * @returns {void}
 */
function lawWalkerAction(state, walker, constable) {
  const images = constable ? CRIME_IMAGES.constable : CRIME_IMAGES.magistrate;
  walker.terrainUsage = 0;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = LAW_MAX_ROAM;
  const home = buildingOf(state, walker.buildingId);
  if (!home || home.state !== BuildingState.InUse || home.walkerId !== walker.id) setDead(walker);
  advanceAnimation(walker, LAW_FRAMES);
  if (walker.animationFrame === 0 && constable) state.walkerHooks?.lookForCriminals?.(state, walker);
  switch (walker.actionState) {
    case FIGHTING:
      state.walkerHooks?.melee?.(state, walker);
      break;
    case DYING:
      state.walkerHooks?.corpseTick?.(state, walker);
      break;
    case LawWalkerAction.created:
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      if (!home) {
        setDead(walker);
        break;
      }
      {
        const road = findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS);
        if (!road) {
          setDead(walker);
          break;
        }
        walker.actionState = LawWalkerAction.enterExit;
        walker.destinationX = road.x;
        walker.destinationY = road.y;
        walker.roamLength = 0;
      }
      break;
    case LawWalkerAction.enterExit:
      walker.useCrossCountry = 1;
      walker.isGhost = 1;
      if (state.walkerHooks?.moveCrossCountry ? state.walkerHooks.moveCrossCountry(state, walker, 1) !== 1 : false) break;
      walker.actionState = LawWalkerAction.roaming;
      walker.roamLength = 0;
      break;
    case LawWalkerAction.roaming:
      walker.isGhost = 0;
      walker.roamLength += 1;
      if (walker.roamLength >= walker.maxRoamLength) {
        const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS) : null;
        if (!road) {
          setDead(walker);
        } else {
          walker.actionState = LawWalkerAction.returning;
          walker.destinationX = road.x;
          walker.destinationY = road.y;
          walker.destinationGridOffset = 0;
        }
      }
      if (walker.state === WalkerState.Alive && state.grids?.terrain) routeTick(walker, state.grids);
      break;
    case LawWalkerAction.returning:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (walker.direction === WalkerDirection.arrived && home) {
        walker.actionState = LawWalkerAction.enterExit;
        walker.destinationX = home.x;
        walker.destinationY = home.y;
      }
      break;
    case LawWalkerAction.chasing:
      walker.terrainUsage = 0;
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        const target = state.walkers[walker.targetWalkerId];
        if (target) {
          walker.destinationX = target.x;
          walker.destinationY = target.y;
        }
        walker.destinationGridOffset = 0;
      }
      break;
    default:
      walker.actionState = LawWalkerAction.created;
      break;
  }
  setLawImage(state, walker, images);
}

/**
 * Sets the image of a law walker: attack while it fights, the corpse while it dies, else the walk frame.
 * @param {Object} state city state with orientation
 * @param {Object} walker law walker record
 * @param {{walk: number, corpse: number, attack?: number}} images image groups of the type
 * @returns {void}
 */
function setLawImage(state, walker, images) {
  const facing = imageFacing(walker, state);
  if (walker.actionState === FIGHTING) {
    const attack = images.attack ?? images.walk;
    const frame = walker.combatDelay ?? 0;
    setImage(walker, attack, frame < 12 ? facing : Math.floor((frame - 12) / 2) * 8 + facing);
  } else if (walker.actionState === DYING) {
    setImage(walker, images.corpse, Math.min(Math.floor(walker.waitTicks / 2), 63));
  } else {
    setImage(walker, images.walk, walker.animationFrame * 8 + facing);
  }
}

/**
 * Updates one constable for one tick (native WalkerConstableActionLive).
 * @param {Object} state city state
 * @param {Object} walker constable walker record
 * @returns {void}
 */
export function updateConstable(state, walker) {
  lawWalkerAction(state, walker, true);
}

/**
 * Updates one magistrate for one tick (native WalkerMagistrateActionLive).
 * @param {Object} state city state
 * @param {Object} walker magistrate walker record
 * @returns {void}
 */
export function updateMagistrate(state, walker) {
  lawWalkerAction(state, walker, false);
}

/**
 * Update function per criminal and law walker type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [CrimeType.criminal]: updateCriminal,
  [CrimeType.tombRobber]: updateTombRobber,
  [CrimeType.constable]: updateConstable,
  [CrimeType.magistrate]: updateMagistrate,
});
