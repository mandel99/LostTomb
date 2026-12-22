/**
 * Locusts: the swarm that starts in an eligible flood month, eats the farms while its countdown lasts, then flies off.
 * The swarm walker (type 107) is registered with registerWalkerUpdate; its images are in walkerImages.js.
 *
 * Original owners: game/walker/RandomDestinationLive.c (LocustEventStartLive, the swarm spawn), game/walker/LocustLive.c
 * (WalkerLocustActionLive, Travel, Eat), game/platform/WindowsSimulation.c (LocustEventStep, the day step DayStepLocusts),
 * game/platform/WindowsSimulationAmbient.c, game/simulation/TickPhases.c (CountDown of the locust countdown, one step
 * per tick), game/simulation/FloodSimulation.c (FloodPreviousMonth).
 *
 * Countdown: state.locustCountdown, -1 when armed (the event may start), 0 when idle, the swarm count while running.
 * The swarm sound is a request in `state.locustSound` (track, stream and loop, null when silent) with the ambient flag
 * `state.ambientPlaying`; the host opens the track. The countdown that reaches zero closes it (CityTickPhase).
 * The locusts move with the walker speed schedule (GathererMove) and the corpse counts its wait (GathererWait).
 * The god curse and the scenario event arm the countdown with cityLocustsStart (godCurses.js). A locust walks a route
 * slot at its type speed (GathererMove, WalkerRouteStart and WalkerDetachSlot of walkerRouteSlots.js).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { WalkerDirection, registerWalkerUpdate, speedScheduleStep } from "./walkers.js";
import { detachRouteSlot, routeToDestination, slotMoveTick } from "./walkerRouteSlots.js";
import { corpseWaitTick } from "./military/combat.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { isFarmType } from "./farms.js";
import { LOCUST_IMAGE_GROUPS } from "./walkerImages.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Walker type id of the locust swarm (native Locust, WalkerTypeIds.h). */
export const LOCUST_TYPE = 107;
/** Walker type id of the farm laborer (native Laborer, WalkerTypeIds.h). */
const LABORER_TYPE = 85;
/** Walker action states of the locust (native LocustAction, WalkerActionIds.h). */
export const LocustAction = Object.freeze({ approach: 8, travel: 9, eat: 10, leave: 11 });
/** Walker action state of a dying walker (native WalkerActionDying). */
const ACTION_DYING = 4;
/** Swarm sound (DayStepLocusts): the locust track on sound stream 2, looped; the countdown closes it. */
export const LOCUST_SOUND = Object.freeze({ track: "AUDIO/ambient/locusts.mp3", stream: 2, loop: true });
/** Terrain usage of a walker that may cross anything (native TerrainUsageUnrestricted). */
const TERRAIN_USAGE_UNRESTRICTED = 11;
/** Walker locusts spawned per farm (native loop of nine per farm). */
export const LOCUSTS_PER_FARM = 9;
/** Countdown value that marks an armed event (native LocustEventStartLive checks -1). */
export const COUNTDOWN_ARMED = -1;
/** Countdown value when the swarm starts (native 2632 ticks). */
export const COUNTDOWN_START = 2632;
/** Countdown above which the swarm keeps eating (native 1000 ticks). */
export const COUNTDOWN_EAT_LIMIT = 1000;
/** Ticks of the approach wait are drawn below this value (native random below 300). */
const APPROACH_WAIT_RANGE = 300;
/** Months after the current month that start the event (native current + 2 or current - 10). */
const START_MONTHS_AHEAD = 2;
const START_MONTHS_BEHIND = -10;
/** Route results of the locust, by name: native 8, 9 and 10 (RouteReached, RouteFinished, RouteLost). */
const ROUTE_REACHED = WalkerDirection.arrived;
const ROUTE_FINISHED = WalkerDirection.reroute;
const ROUTE_LOST = WalkerDirection.lost;
/** Facings of a walker; a larger direction is a route result. */
const DIRECTION_COUNT = 8;

/**
 * Previous flood month (native FloodPreviousMonth): the month before, wrapping from 0 to 11.
 * @param {number} currentMonth season month 0 to 11
 * @returns {number} the previous season month
 */
export function floodPreviousMonth(currentMonth) {
  const previous = currentMonth - 1;
  return previous < 0 ? currentMonth + 11 : previous;
}

/**
 * Grid index of a map tile.
 * @param {Object} state city state with mapOrigin
 * @param {number} x map x
 * @param {number} y map y
 * @returns {number} grid index
 */
function tileOffset(state, x, y) {
  return (state.mapOrigin ?? 0) + y * MAP_SIDE + x;
}

/**
 * Starts the swarm when the event is armed and the flood month matches (native LocustEventStartLive): the countdown
 * is set, each farm gets nine locusts that fly from the far side of the map, and the farm laborer leaves.
 * @param {Object} state city state with rng, walkers, buildings, month, mapWidth, flood.seasonMonth
 * @returns {boolean} true when the swarm started
 */
export function startLocusts(state) {
  if ((state.locustCountdown ?? 0) !== COUNTDOWN_ARMED) return false;
  const previous = floodPreviousMonth(state.flood?.seasonMonth ?? 0);
  const current = state.month ?? 0;
  if (previous !== current + START_MONTHS_AHEAD && previous !== current + START_MONTHS_BEHIND) return false;
  state.locustCountdown = COUNTDOWN_START;
  state.ambientPlaying = 1;
  state.locustSound = { ...LOCUST_SOUND };
  const width = state.mapWidth ?? MAP_SIDE;
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id += 1) {
    const farm = state.buildings[id];
    if (!farm || !isFarmType(farm.buildingType)) continue;
    spawnFarmSwarm(state, id, farm, width);
    if (farm.numWorkers > 0) {
      farm.farmLaborDays = 0;
      farm.numWorkers = 0;
      const laborer = state.walkers[farm.farmLaborerId];
      if (farm.farmLaborerId && laborer && laborer.state !== WalkerState.Dead && laborer.type === LABORER_TYPE) {
        laborer.state = WalkerState.Dead;
      }
      farm.farmLaborerId = 0;
    }
  }
  return true;
}

/**
 * Spawns the nine locusts of one farm (the loop of LocustEventStartLive). Each locust starts on the far side of the map
 * and is routed to the farm tiles; the farm's immigrantWalkerId keeps the last one.
 * @param {Object} state city state with rng and walkers
 * @param {number} farmId building id of the farm
 * @param {Object} farm farm building record
 * @param {number} width map width
 * @returns {void}
 */
function spawnFarmSwarm(state, farmId, farm, width) {
  const offsetRange = Math.max(1, Math.trunc(width / 4));
  for (let j = 0; j < LOCUSTS_PER_FARM; j += 1) {
    const offset = state.rng.advance().random1_15Bit % offsetRange;
    const x = Math.trunc((width * 7) / 8) - offset;
    const y = Math.trunc((width * 3) / 8) - offset;
    const id = createWalkerRecord(state, {
      type: LOCUST_TYPE, x, y, direction: WalkerDirection.top, owner: state.currentPlayer ?? 0, maxRoamLength: 0,
    });
    if (id === 0) continue;
    farm.immigrantWalkerId = id;
    const walker = state.walkers[id];
    walker.actionState = LocustAction.approach;
    walker.targetBuildingId = farmId;
    walker.waitTicks = state.rng.advance().random1_15Bit % APPROACH_WAIT_RANGE;
    walker.displacedPeople = 0;
    walker.terrainUsage = TERRAIN_USAGE_UNRESTRICTED;
    walker.destinationX = farm.x + Math.trunc(j / 3);
    walker.destinationY = farm.y + (j % 3);
    walker.destinationGridOffset = tileOffset(state, walker.destinationX, walker.destinationY);
  }
}

/**
 * Locust eating step (native Eat): the farm progress follows the countdown; when the countdown falls to the eat limit
 * the locust leaves for the far side of the map.
 * @param {Object} state city state with rng and mapWidth
 * @param {Object} walker locust walker record
 * @param {Object} farm the farm being eaten
 * @returns {void}
 */
function eat(state, walker, farm) {
  const countdown = state.locustCountdown ?? 0;
  if (farm.farmProgress > countdown - COUNTDOWN_EAT_LIMIT) farm.farmProgress = countdown - COUNTDOWN_EAT_LIMIT;
  if (farm.farmProgress < 0) farm.farmProgress = 0;
  if (countdown > COUNTDOWN_EAT_LIMIT) return;
  walker.actionState = LocustAction.leave;
  const width = state.mapWidth ?? MAP_SIDE;
  const r = state.rng.advance().random1_15Bit % Math.max(1, Math.trunc(width / 4));
  walker.destinationX = Math.trunc((width * 3) / 8) - r + 2;
  walker.destinationY = Math.trunc((width * 7) / 8) - r - 2;
  walker.destinationGridOffset = tileOffset(state, walker.destinationX, walker.destinationY);
  walker.roamLength = 0;
}

/**
 * Moves a locust at its type speed (native GathererMove through WalkerSpeedScheduleLive): the figure speed gives the
 * speed mode, and each scheduled tick walks the route slot (WalkerRouteTicksLive) until the route ends.
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker locust walker record
 * @returns {void}
 */
function moveLocust(state, walker) {
  if (!state.grids?.terrain) return;
  const mode = (state.figureSpeeds && state.figureSpeeds[walker.type]) || 0;
  walker.speedPhase = walker.speedPhase ?? 0;
  speedScheduleStep(walker, mode, (w, ticks) => {
    for (let tick = 0; tick < ticks; tick += 1) {
      if (slotMoveTick(state, w) >= DIRECTION_COUNT) break;
    }
    return w.direction;
  });
}

/**
 * Flies a locust toward its farm; on arrival it starts eating, when lost the farm is released (native Travel).
 * @param {Object} state city state with grids
 * @param {Object} walker locust walker record
 * @param {Object} farm the target farm
 * @returns {void}
 */
function travel(state, walker, farm) {
  walker.isGhost = 0;
  moveLocust(state, walker);
  if (walker.direction === ROUTE_FINISHED) {
    walker.actionState = LocustAction.approach;
    walker.waitTicks = 1;
    detachRouteSlot(state, walker);
  } else if (walker.direction === ROUTE_LOST) {
    farm.immigrantWalkerId = 0;
    farm.distanceFromEntry = 0;
    walker.state = WalkerState.Dead;
  } else if (walker.direction === ROUTE_REACHED) {
    walker.actionState = LocustAction.eat;
    walker.destinationX = farm.x;
    walker.destinationY = farm.y;
    walker.destinationGridOffset = tileOffset(state, farm.x, farm.y);
  }
}

/**
 * Update of one locust per tick (native WalkerLocustActionLive): the approach wait, the flight, the eating and the
 * departure. A locust whose farm is gone dies; its image follows the swarm or eat group.
 * @param {Object} state city state with buildings, grids, rng and locustCountdown
 * @param {Object} walker locust walker record
 * @returns {void}
 */
export function updateLocust(state, walker) {
  walker.terrainUsage = TERRAIN_USAGE_UNRESTRICTED;
  walker.cartImageId = 0;
  const farm = state.buildings[walker.targetBuildingId];
  if (!farm || farm.state !== BuildingState.InUse) {
    walker.state = WalkerState.Dead;
    return;
  }
  walker.animationFrame = (walker.animationFrame + 1) % LOCUST_IMAGE_GROUPS.frames;
  switch (walker.actionState) {
    case ACTION_DYING:
      corpseWaitTick(state, walker);
      break;
    case LocustAction.approach:
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      // Native WalkerRouteStart: a locust that gets no route slot dies.
      if (state.grids?.terrain) routeToDestination(state, walker);
      if ((walker.slotLinkId ?? 0) <= 0) walker.state = WalkerState.Dead;
      else walker.actionState = LocustAction.travel;
      break;
    case LocustAction.travel:
      travel(state, walker, farm);
      break;
    case LocustAction.eat:
      eat(state, walker, farm);
      break;
    case LocustAction.leave:
      walker.isGhost = 0;
      moveLocust(state, walker);
      if (walker.direction === ROUTE_FINISHED || walker.direction === ROUTE_LOST || walker.direction === ROUTE_REACHED) {
        walker.state = WalkerState.Dead;
      }
      break;
    default:
      walker.actionState = LocustAction.approach;
      break;
  }
  const group = walker.actionState === LocustAction.eat ? LOCUST_IMAGE_GROUPS.eat : LOCUST_IMAGE_GROUPS.swarm;
  // Native: the runtime first image of the group plus the frame.
  const base = state.imageGroupBases?.[group];
  if (base !== undefined) walker.imageId = base + walker.animationFrame;
}

/**
 * Daily locust step (DayStepLocusts): starts the swarm when the event is armed and the month matches.
 * @param {Object} state city state
 * @returns {void}
 */
export function stepLocusts(state) {
  startLocusts(state);
}

/** City window id (native currentWindowId 1): the hailstorm sound countdown runs only while it is the current window. */
const CITY_WINDOW_ID = 1;
/** State keys of the three sound countdowns in native order: locusts, frogs and hailstorm (CityTickPhase soundCountdowns). */
const SOUND_COUNTDOWN_KEYS = Object.freeze(["locustCountdown", "frogsCountdown", "hailstormCountdown"]);
/** Index of the hailstorm countdown, which is skipped unless the city window is current. */
const HAILSTORM_SLOT = 2;

/**
 * Ticks the three sound countdowns (native CountDown in CityTickPhase): a countdown above zero goes down by one and, when it
 * reaches zero, the sound channel closes (the ambient request ends and the ambient flag clears). The hailstorm countdown only
 * runs while the city window is current (state.currentWindowId, default the city window).
 * @param {Object} state city state with locustCountdown, frogsCountdown and hailstormCountdown
 * @returns {void}
 */
export function tickSoundCountdowns(state) {
  for (let slot = 0; slot < SOUND_COUNTDOWN_KEYS.length; slot++) {
    if (slot === HAILSTORM_SLOT && (state.currentWindowId ?? CITY_WINDOW_ID) !== CITY_WINDOW_ID) break;
    const key = SOUND_COUNTDOWN_KEYS[slot];
    const countdown = state[key] ?? 0;
    if (countdown <= 0) continue;
    state[key] = countdown - 1;
    if (countdown - 1 === 0) {
      state.locustSound = null;
      state.ambientPlaying = 0;
    }
  }
}

registerWalkerUpdate(LOCUST_TYPE, updateLocust);
