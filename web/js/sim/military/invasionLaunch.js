/**
 * Invasion launch: the troops and boats of an invasion that enter the map at the edge (InvasionLaunch.c), and the
 * launch branch of a scenario invasion event (InvasionEvent.c, InvasionEventProcess).
 * Original owners: game/military/InvasionLaunch.c (InvasionLaunch, LaunchBySea, Split, EntryDirection),
 * game/events/InvasionEvent.c (InvasionEventProcess, the launch at the due month), game/military/FormationIds.h.
 *
 * Inputs (state): grids.terrain, mapWidth, mapHeight, mapOrigin, invasionCounter (1..32000), invasionPoints (16
 * entries {x, y} or null: land 0..7, sea 8..15), seaPoints ({x, y} or null, three), entry and exit ({x, y}),
 * difficulty, difficultyPercent (by difficulty), walkerTypes (invasionPercentage), formations, walkers, month,
 * rng (advance() and values), scenarioEvents and enemyKind (the kind of item 1, default 0).
 * Hooks (state.invasionHooks, optional): freeWaterTile(state, x, y) -> {x, y}, collapseCell(state, x, y, tile),
 * initCombat(state, walker), initTransport(state, walker), nullEventFault(state).
 * Not ported: the warning posts, the favour cancellation (calledOff) and the follow-up schedule of the event.
 */
import { createWalkerRecord } from "../walkerSpawn.js";
import { WalkerDirection } from "../walkers.js";
import { adjustByPercentage } from "../percentage.js";
import { SOLDIER_TYPES } from "./soldiers.js";
import { FormationLayout } from "./formationIds.js";
import { BuildingState } from "../cityState.js";

/** Invasion kinds passed to the launch (InvasionNation in FormationIds.h); other values are enemy types. */
export const InvasionNation = Object.freeze({ egyptian: 12, bedouin: 13 });

/** Walker types of the invading troops and boats (WalkerTypeIds.h). */
export const InvaderType = Object.freeze({
  enemyArcher: 43, enemyInfantry: 44, enemyChariot: 45, enemyTransport: 92, enemyWarship: 93,
  bedouinInfantry: 99, egyptianWarship: 100, egyptianTransport: 101,
  egyptianInfantry: 54, egyptianArcher: 55, egyptianChariot: 56,
});

/** Walker action states of the invaders (WalkerActionIds.h, WalkerMotionIds.h). */
export const InvaderAction = Object.freeze({ regrouping: 9, transportWaiting: 8, warshipWaiting: 8 });

/** Map grid row width in tiles (the native grid stride, 228). */
const GRID_WIDTH = 228;
/** Largest invasion size after the difficulty adjustment (native cap, 150). */
const MAX_INVASION_SIZE = 150;
/** Largest number of soldiers that one boat carries (native capacity, 16). */
const BOAT_CAPACITY = 16;
/** Event id of the sea invasion that has no event record (native event number, 140). */
const SEA_EVENT_ID = 140;
/** Highest formation record that an invasion may use (native loop bound 49). */
const FORMATION_RECORD_COUNT = 49;
/** Soldiers in one formation before a group splits into more formations (native capacity, 16). */
const GROUP_SPLIT_LIMIT = 16;
/** Flag bit of a scenario event that has fired (ScenarioEventFlag fired, events.js EventFlag.fired). */
const FIRED_FLAG = 4;
/** Terrain flags used by the launch (TerrainFlags.h, written in decimal). */
export const LaunchTerrain = Object.freeze({
  tree: 1, rock: 2, water: 4, building: 8, road: 64, canal: 256, elevation: 512, wall: 16384, gatehouse: 32768,
  floodplain: 65536,
});
const BLOCKED_LAND = LaunchTerrain.tree | LaunchTerrain.rock | LaunchTerrain.elevation;
const COLLAPSE_MASK = LaunchTerrain.building | LaunchTerrain.canal | LaunchTerrain.wall | LaunchTerrain.gatehouse;
/** Frame of the sea entry point index: the sea points run from this index up to the table end (native 8..15). */
const SEA_FIRST_POINT = 8;
const POINT_COUNT = 16;

/**
 * Advances the invasion counter, which wraps from 32000 back to 1 (native NextCounter).
 * @param {Object} state city state with invasionCounter
 * @returns {void}
 */
function nextCounter(state) {
  state.invasionCounter = (state.invasionCounter ?? 0) + 1;
  if (state.invasionCounter > 32000) state.invasionCounter = 1;
}

/**
 * Direction of a walker that enters at an edge tile (native EntryDirection).
 * @param {{mapWidth: number, mapHeight: number}} state city state with the map size
 * @param {number} x entry tile x, map relative
 * @param {number} y entry tile y, map relative
 * @returns {number} the walker direction facing into the map
 */
export function entryDirection(state, x, y) {
  if (y === 0) return WalkerDirection.bottom;
  if (y >= state.mapHeight - 1) return WalkerDirection.top;
  if (x === 0) return WalkerDirection.right;
  return x < state.mapWidth - 1 ? WalkerDirection.bottom : WalkerDirection.left;
}

/**
 * Splits a group of invaders into up to three formations (native Split): up to 16 in one, up to 32 in two halves
 * (the first takes the odd soldier), otherwise three thirds (the first takes the remainder).
 * @param {number} total soldiers in the group
 * @returns {number[]} the size of each formation of the group, in order; empty when total is not positive
 */
export function splitInvasionGroup(total) {
  if (total <= 0) return [];
  if (total <= GROUP_SPLIT_LIMIT) return [total];
  if (total <= 2 * GROUP_SPLIT_LIMIT) return [total - Math.trunc(total / 2), Math.trunc(total / 2)];
  const third = Math.trunc(total / 3);
  return [total - 2 * third, third, third];
}

/**
 * Creates a walker of an invasion through the walker spawn; returns 0 when no walker slot is free.
 * @param {Object} state city state
 * @param {number} type walker type
 * @param {number} x tile x
 * @param {number} y tile y
 * @param {number} direction walker direction
 * @returns {number} walker id, or 0
 */
function createInvader(state, type, x, y, direction) {
  return createWalkerRecord(state, { owner: 0, type, x, y, direction, maxRoamLength: 0 });
}

/**
 * Allocates the first free formation record for an invading company (the native allocator is not in the C source;
 * only the fields that the launch reads are set).
 * @param {Object} state city state with formations
 * @param {number} type walker type of the company
 * @param {number} rank formation layout of the company
 * @param {number} direction facing of the company
 * @param {number} x entry tile x
 * @param {number} y entry tile y
 * @returns {number} formation id, or 0 when the table is full
 */
function allocateInvasionFormation(state, type, rank, direction, x, y) {
  for (let id = 1; id <= FORMATION_RECORD_COUNT; id += 1) {
    const f = state.formations[id];
    if (!f || f.state !== BuildingState.Unused) continue;
    Object.assign(f, {
      state: BuildingState.InUse, isLegion: 0, walkerType: type, layout: rank, orientation: direction,
      x, y, orderX: x, orderY: y, homeX: x, homeY: y, requestEventId: -1, moveOrderTicks: 0, moveOrderActive: 0,
    });
    return id;
  }
  return 0;
}

/**
 * Picks the sea point for a sea invasion: the first valid of the three sea points, chosen by the random table
 * (native LaunchBySea: the random advance and the modulo over the valid points).
 * @param {Object} state city state with seaPoints and rng
 * @returns {{x: number, y: number} | null} the chosen point, or null when none is set
 */
function pickSeaPoint(state) {
  const valid = (state.seaPoints ?? []).filter((p) => p && p.x !== -1 && p.y !== -1);
  if (valid.length === 0) return null;
  const value = state.rng.advance().random1_15Bit;
  return valid[value % valid.length];
}

/**
 * Resolves a point index to a tile, falling back to the entry tile for an unset point (native ResolvePoint).
 * @param {Object} state city state with invasionPoints and entry
 * @param {number} index point index 0..15
 * @returns {{x: number, y: number}} the tile
 */
function resolvePoint(state, index) {
  const point = state.invasionPoints?.[index];
  if (!point || point.x === -1 || point.y === -1) return { x: state.entry.x, y: state.entry.y };
  return { x: point.x, y: point.y };
}

/**
 * Launches an invasion by sea (native LaunchBySea): one boat per 16 soldiers unless the event sends its own boat
 * count, a warship per boat for the enemy invasion kinds, and a transport loaded with the soldiers.
 * @param {Object} state city state
 * @param {number} kind invasion kind
 * @param {number} size soldiers
 * @param {number} point sea point 9..16
 * @param {number} target attack target of the formations
 * @param {number} eventId scenario event id
 * @param {Object | null} event scenario event record, or null for the event-less sea launch
 * @returns {number} entry tile, or 0 when no boat can be made
 */
export function launchBySea(state, kind, size, point, target, eventId, event) {
  const hooks = state.invasionHooks ?? {};
  let soldiers = size >= MAX_INVASION_SIZE ? MAX_INVASION_SIZE : size;
  nextCounter(state);
  let index = point - 1;
  for (let tries = 8; tries < POINT_COUNT && (!state.invasionPoints?.[index] || state.invasionPoints[index].x === -1); tries += 1) {
    index += 1;
    if (index > POINT_COUNT - 1) index = SEA_FIRST_POINT;
  }
  const entry = resolvePoint(state, index);
  const direction = entryDirection(state, entry.x, entry.y);
  const tile = (state.mapOrigin ?? 0) + entry.y * GRID_WIDTH + entry.x;
  if (eventId !== SEA_EVENT_ID && event === null) {
    hooks.nullEventFault?.(state);
    return 0;
  }
  /* The event's boat count shares its byte with the phrase variant (native invasionShipCount union member). */
  const boats = eventId === SEA_EVENT_ID ? Math.trunc(soldiers / 4) : event.phraseVariant;
  for (let i = 0; i < boats; i += 1) {
    const kindOfBoat = kind === InvasionNation.egyptian ? InvaderType.egyptianWarship : InvaderType.enemyWarship;
    let x = entry.x;
    let y = entry.y;
    if (kind !== InvasionNation.egyptian) ({ x, y } = (hooks.freeWaterTile?.(state, x, y)) ?? { x, y });
    const id = createInvader(state, kindOfBoat, x, y, direction);
    const w = state.walkers[id];
    if (w && id !== 0) {
      Object.assign(w, {
        isFriendly: 0, actionState: InvaderAction.warshipWaiting, waitTicks: i * 25 + 10, isGhost: 1, isBoat: 1,
        cartImageId: 0, waitTicksNextTarget: state.month ?? 0,
      });
      hooks.initCombat?.(state, id);
    }
  }
  const sea = pickSeaPoint(state);
  if (soldiers === 0) return tile;
  for (let boat = 0; soldiers !== 0; boat += 1) {
    const load = soldiers >= BOAT_CAPACITY ? BOAT_CAPACITY : soldiers;
    soldiers -= load;
    let x = entry.x;
    let y = entry.y;
    ({ x, y } = (hooks.freeWaterTile?.(state, x, y)) ?? { x, y });
    const type = kind === InvasionNation.egyptian ? InvaderType.egyptianTransport : InvaderType.enemyTransport;
    const id = createInvader(state, type, x, y, direction);
    const w = state.walkers[id];
    if (w && id !== 0) {
      Object.assign(w, {
        shipLandingX: sea ? sea.x : 0, shipLandingY: sea ? sea.y : 0, isFriendly: 0,
        actionState: InvaderAction.transportWaiting, waitTicks: boat * 40 + 10, isGhost: 1, isBoat: 1,
        cartImageId: 0, hasLegionAboard: 1, invasionSoldiers: load, invasionSequence: state.invasionCounter,
        invasionNation: kind, invasionFormationParam: target, invasionEventId: eventId,
      });
      hooks.initTransport?.(state, id);
    }
  }
  return tile;
}

/**
 * Launches an invasion of a kind with a number of soldiers at a point (native InvasionLaunch): land troops come
 * from the map edge, split into up to three companies of infantry, archers and chariots; a point of 9 to 16 sends
 * the sea launch instead.
 * @param {Object} state city state (see the module header)
 * @param {number} kind InvasionNation value, the enemy type, or the archer soldier type (native kind 11)
 * @param {number} size soldiers before the difficulty adjustment
 * @param {number} point entry point 1..8 land (8 is random), 9..16 sea
 * @param {number} target attack target of the companies
 * @param {number} eventId scenario event id, or -1 for none
 * @returns {number} the entry tile, or -1 when the entry is impassable
 */
export function launchInvasion(state, kind, size, point, target, eventId) {
  const events = state.scenarioEvents ?? [];
  const event = eventId >= 0 && eventId < events.length ? events[eventId] : null;
  if (event) event.isActive = 1;
  if (point >= 9 && point <= 16 && kind !== InvasionNation.bedouin) {
    return launchBySea(state, kind, size, point, target, eventId, event);
  }
  const types = state.walkerTypes ?? {};
  const percent = (type) => types[type]?.invasionPercentage ?? 0;
  let total = adjustByPercentage(size, state.difficultyPercent[state.difficulty]);
  if (total >= MAX_INVASION_SIZE) total = MAX_INVASION_SIZE;
  nextCounter(state);
  let b;
  let a;
  if (kind === InvasionNation.egyptian) {
    b = adjustByPercentage(total, percent(InvaderType.egyptianArcher));
    a = adjustByPercentage(total, percent(InvaderType.egyptianChariot));
  } else if (kind === InvasionNation.bedouin) {
    b = adjustByPercentage(total, 0);
    a = adjustByPercentage(total, 0);
  } else {
    b = adjustByPercentage(total, percent(InvaderType.enemyArcher));
    a = adjustByPercentage(total, percent(InvaderType.enemyChariot));
  }
  const groups = [splitInvasionGroup(total - a - b), splitInvasionGroup(b), splitInvasionGroup(a)];
  let x;
  let y;
  if (kind === SOLDIER_TYPES.archer && state.exit && state.exit.x !== -1 && state.exit.y !== -1) {
    x = state.exit.x;
    y = state.exit.y;
  } else if (kind === SOLDIER_TYPES.archer) {
    x = state.entry.x;
    y = state.entry.y;
  } else {
    const valid = (state.invasionPoints ?? []).slice(0, SEA_FIRST_POINT).filter((p) => p && p.x !== -1).length;
    let index;
    if (point === 8) {
      const r = state.rng.values.random1_7Bit;
      index = valid <= 2 ? r & 1 : valid <= 4 ? r & 3 : r & 7;
    } else {
      index = point - 1;
    }
    for (let tries = 0; tries < SEA_FIRST_POINT && (!state.invasionPoints?.[index] || state.invasionPoints[index].x === -1); tries += 1) {
      index += 1;
      if (index >= SEA_FIRST_POINT) index = 0;
    }
    ({ x, y } = resolvePoint(state, index));
  }
  const direction = entryDirection(state, x, y);
  const tile = (state.mapOrigin ?? 0) + y * GRID_WIDTH + x;
  const terrain = state.grids.terrain[tile];
  if ((terrain & BLOCKED_LAND) !== 0) return -1;
  if ((terrain & LaunchTerrain.water) !== 0) {
    if ((terrain & LaunchTerrain.road) === 0) return -1;
  } else if ((terrain & COLLAPSE_MASK) !== 0) {
    state.invasionHooks?.collapseCell?.(state, x, y, tile);
  }
  let spawned = 0;
  for (let g = 0; g < 3; g += 1) {
    const sizes = groups[g];
    if (sizes.length === 0) continue;
    let type;
    let rank = FormationLayout.EnemyDoubleLine;
    if (kind === InvasionNation.egyptian) {
      type = g === 1 ? InvaderType.egyptianArcher : g === 2 ? InvaderType.egyptianChariot : InvaderType.egyptianInfantry;
    } else if (kind === InvasionNation.bedouin) {
      type = InvaderType.bedouinInfantry;
      rank = FormationLayout.Mob;
    } else {
      type = g === 1 ? InvaderType.enemyArcher : g === 2 ? InvaderType.enemyChariot : InvaderType.enemyInfantry;
    }
    for (let k = 0; k < sizes.length; k += 1) {
      const formation = allocateInvasionFormation(state, type, rank, direction, x, y);
      if (formation <= 0) continue;
      const f = state.formations[formation];
      Object.assign(f, {
        attackType: target, orientation: direction, enemyType: kind, invasionEventId: eventId,
        invasionSequence: state.invasionCounter,
      });
      for (let j = 0; j < sizes[k]; j += 1) {
        const id = createInvader(state, type, x, y, direction);
        const w = state.walkers[id];
        if (w && id !== 0) {
          Object.assign(w, {
            isFriendly: 0, actionState: InvaderAction.regrouping, waitTicks: (j + spawned * 20 + 1) * 10,
            formationIndex: formation, isGhost: 1,
          });
        }
      }
      spawned += 1;
    }
  }
  return tile;
}

/**
 * Runs the launch branch of a scenario invasion event at its due month (InvasionEventProcess): an event with an item
 * 1 to 4 launches once, when its months are used up, then carries the fired flag. Events without an item do nothing.
 * @param {Object} state city state with scenarioEvents, invasion points and rng
 * @param {Object} event invasion event record (itemRuntimeValue, amountRuntimeValue, routeRuntimeValue, attackTarget)
 * @returns {number} the entry tile of the launch, or 0 when nothing launched
 */
export function processInvasionEvent(state, event) {
  if ((event.flags & FIRED_FLAG) !== 0) return 0;
  if (event.monthsLeft !== 0) return 0;
  const item = event.itemRuntimeValue;
  if (item < 1 || item > 4) return 0;
  const kinds = [state.enemyKind ?? 0, InvasionNation.egyptian, InvasionNation.egyptian, InvasionNation.bedouin];
  const result = launchInvasion(state, kinds[item - 1], event.amountRuntimeValue, event.routeRuntimeValue,
    event.attackTarget, event.id);
  event.flags |= FIRED_FLAG;
  return result;
}
