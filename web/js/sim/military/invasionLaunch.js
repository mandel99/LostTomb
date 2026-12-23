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
 */
import { createWalkerRecord } from "../walkerSpawn.js";
import { WalkerDirection } from "../walkers.js";
import { adjustByPercentage } from "../percentage.js";
import { SOLDIER_TYPES } from "./soldiers.js";
import { FormationLayout } from "./formationIds.js";
import { BuildingState } from "../cityState.js";
import { publish } from "../cityMessages.js";
import { setWalkerName } from "../walkerNames.js";
import { scheduleFollowup } from "../eventFollowup.js";
import { EventOutcome, reasonPhrase } from "../eventReasonPhrases.js";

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
/** First formation record that an invading company may take and the morale it starts with (native 10 and 100). */
const FIRST_COMPANY_RECORD = 10;
const COMPANY_START_MORALE = 100;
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
export function createInvader(state, type, x, y, direction) {
  return createWalkerRecord(state, { owner: 0, type, x, y, direction, maxRoamLength: 0 });
}

/**
 * Names an invading walker again after its nation is known (InvasionName, WalkerNameSet): a company member takes a
 * name of its company's enemy type.
 * @param {Object} state city state with walkerNames and formations
 * @param {Object} walker invader record
 */
function nameInvader(state, walker) {
  if (state.walkerNames) setWalkerName(walker, state.walkerNames, state.formations);
}

/**
 * Allocates the first free formation record for an invading company (native FormationAllocateGroup): records 10 to 49
 * are searched; a free record that has a herd kind is only marked in use and skipped; the double line layout becomes the
 * tight line for a company facing up or down and the turned tight line otherwise.
 * @param {Object} state city state with formations
 * @param {number} type walker type of the company
 * @param {number} rank formation layout of the company
 * @param {number} direction facing of the company
 * @param {number} x entry tile x
 * @param {number} y entry tile y
 * @returns {number} formation id, or 0 when the table is full
 */
export function allocateInvasionFormation(state, type, rank, direction, x, y) {
  for (let id = FIRST_COMPANY_RECORD; id <= FORMATION_RECORD_COUNT; id += 1) {
    const f = state.formations[id];
    if (!f || f.state !== BuildingState.Unused) continue;
    if (f.herdKind !== 0) {
      f.state = BuildingState.InUse;
      continue;
    }
    let layout = rank;
    if (layout === FormationLayout.EnemyDoubleLine) {
      layout = direction === WalkerDirection.top || direction === WalkerDirection.bottom
        ? FormationLayout.TightLine : FormationLayout.TightLineTurned;
    }
    Object.assign(f, {
      homeX: x, homeY: y, state: BuildingState.InUse, isLegion: 0, owner: 0, walkerType: type, legionId: id - FIRST_COMPANY_RECORD,
      layout, morale: COMPANY_START_MORALE,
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
  const valid = (state.seaPoints ?? []).filter((p) => p && p.x !== -1);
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
        cartImageId: 0,
      });
      nameInvader(state, w);
      hooks.initCombat?.(state, id);
      w.waitTicksNextTarget = (state.month ?? 0) & 255;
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
        actionState: InvaderAction.transportWaiting, waitTicks: boat * 40 + 10, isGhost: 1, isBoat: 1, cartImageId: 0,
      });
      nameInvader(state, w);
      // The transport set-up clears the legion flag, so the flag and the troops aboard are set after it (native order).
      hooks.initTransport?.(state, id);
      Object.assign(w, {
        hasLegionAboard: 1, invasionSoldiers: load, invasionSequence: state.invasionCounter,
        invasionNation: kind, invasionFormationParam: target, invasionEventId: eventId,
      });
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
          nameInvader(state, w);
        }
      }
      spawned += 1;
    }
  }
  return tile;
}

/** Scenario event type of an invasion (events.js EventType.invasion). */
const INVASION_EVENT_TYPE = 2;
/** Event flag bits (events.js EventFlag): chain-only, by favour and fired. */
const CHAIN_ONLY_FLAG = 1;
const BY_FAVOUR_FLAG = 16;
/** Message ids of the invasion events (MessageIds.h). */
const MESSAGE_ATTACK_CALLED_OFF = 120;
const MESSAGE_INVASION_WARNING = 133;
/** Kingdom rating from which a favour invasion is called off (native 15). */
const CALLED_OFF_RATING = 15;
/** Month of the year (twelve) and the 16-bit message slots of the event payload (EventMessagePayload, 30 bytes). */
const MONTHS_PER_YEAR = 12;
const PAYLOAD_SLOTS = 15;
const Payload = Object.freeze({
  phrase: 0, callerPhrase: 1, optionalPhrase: 2, citySlot: 3, amount: 4, item: 5, initialMonths: 6, remainingMonths: 7,
  callerMessageKind: 8, linkedCitySlot: 9, linkedAmount: 12, linkedItem: 13, phraseVariants: 14,
});
/** Native city-slot count of the empire city table (EmpireCityCount). */
const EMPIRE_CITY_COUNT = 61;
/** Warning stages by months left (1, 6, 12, 24, other): payload phrase and message id per item 1 to 4. */
const WARNING_STAGES = Object.freeze([
  { months: 1, bit: 16, rows: [[187, 113], [177, 127], [167, 124], [260, 113]] },
  { months: 6, bit: 8, rows: [[186, 113], [176, 127], [166, 124], [259, 113]] },
  { months: 12, bit: 4, rows: [[185, 118], [175, 128], [165, 125], [258, 118]] },
  { months: 24, bit: 2, rows: [[184, 119], [174, 129], [164, 126], [257, 119]] },
  { months: 0, bit: 1, rows: [[183, 119], [173, 129], [163, 126], [256, 119]] },
]);
/** Launch kinds and arrival phrases of the items 2 to 4 (item 1 uses the scenario enemy kind). */
const ARRIVAL_PHRASES = Object.freeze([188, 178, 168, 261]);
/** Per-item payload caller phrase, and caller message kind (base plus one when the parent is by favour). */
const ITEM_PAYLOAD = Object.freeze([
  { caller: 182, kind: 190, byFavour: false }, { caller: 172, kind: 180, byFavour: true },
  { caller: 162, kind: 170, byFavour: true }, { caller: 255, kind: 263, byFavour: false },
]);

/**
 * Wraps a value to a signed 16-bit slot (the payload holds 16-bit values).
 * @param {number} value integer value
 * @returns {number} the value as int16
 */
function int16Slot(value) {
  return (value << 16) >> 16;
}

/**
 * Whether the parent of an event was granted by favour (EventParentByFavour).
 * @param {Object} state city state with scenarioEvents
 * @param {Object} event event record with parentId
 * @returns {boolean} true when the parent event exists and carries the by-favour flag
 */
function parentByFavour(state, event) {
  const events = state.scenarioEvents ?? [];
  const parent = event.parentId >= 0 && event.parentId < events.length ? events[event.parentId] : null;
  return parent !== null && (parent.flags & BY_FAVOUR_FLAG) !== 0;
}

/**
 * Index of the first used city record of a trade route, or 0 (EmpireCityForTradeRoute).
 * @param {Object} state city state with empire.cities ({inUse, routeId} records)
 * @param {number} routeId route id
 * @returns {number} the city slot
 */
function cityForTradeRoute(state, routeId) {
  const cities = state.empire?.cities ?? [];
  for (let i = 0; i < EMPIRE_CITY_COUNT && i < cities.length; i += 1) {
    if (cities[i].inUse !== 0 && cities[i].routeId === routeId) return i;
  }
  return 0;
}

/**
 * Months until the event is due, from the calendar (EventMonthsRemaining, 32-bit wrap).
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event event record
 * @returns {number} the months remaining
 */
function monthsRemaining(state, event) {
  const startYear = state.scenario?.startYear ?? 0;
  const years = (event.yearRuntimeValue + startYear - state.year) | 0;
  return (event.monthsInitial + Math.imul(years, MONTHS_PER_YEAR) + event.month - state.month) | 0;
}

/**
 * Whether an invasion is running (EventIsRunning): not chain-only or by favour, already started and within its
 * initial months.
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event event record
 * @returns {boolean} true when running
 */
export function eventIsRunning(state, event) {
  if ((event.flags & (CHAIN_ONLY_FLAG | BY_FAVOUR_FLAG)) !== 0) return false;
  const eventYear = (event.yearRuntimeValue + (state.scenario?.startYear ?? 0)) | 0;
  const future = state.year < eventYear ? true : state.year > eventYear ? false : state.month < event.month;
  if (future) return false;
  const elapsed = (Math.imul((state.year - eventYear) | 0, MONTHS_PER_YEAR) - event.month + state.month) | 0;
  return elapsed <= event.monthsInitial;
}

/**
 * Whether the event is due this month with the flags ignored (EditorEventDue with ignoreFlags set).
 * @param {Object} state city state with year, month and scenario.startYear
 * @param {Object} event event record
 * @returns {boolean} true when the year and month match
 */
function isDueIgnoringFlags(state, event) {
  return state.year === event.yearRuntimeValue + (state.scenario?.startYear ?? 0) && state.month === event.month;
}

/**
 * Fills the message payload of an event (EventBuildMessagePayload) over the slots the caller already set.
 * @param {Object} state city state with scenarioEvents, empire.cities, year, month and scenario.startYear
 * @param {Object} event event record
 * @param {number[]} payload fifteen 16-bit slots
 * @returns {void}
 */
export function buildPayload(state, event, payload) {
  const events = state.scenarioEvents ?? [];
  const slot = cityForTradeRoute(state, event.routeRuntimeValue);
  payload[Payload.citySlot] = slot;
  payload[Payload.linkedCitySlot] = slot;
  payload[Payload.linkedAmount] = int16Slot(event.amountRuntimeValue);
  payload[Payload.linkedItem] = int16Slot(event.itemRuntimeValue);
  let linkedVariant = event.phraseVariant;
  if (event.parentId >= 0 && event.parentId < events.length) {
    if (event.parentPhrase >= 0) payload[Payload.callerMessageKind] = event.parentPhrase;
    if (event.parentCity !== 0) payload[Payload.linkedCitySlot] = cityForTradeRoute(state, event.parentCity);
    payload[Payload.linkedAmount] = int16Slot(event.parentAmount);
    payload[Payload.linkedItem] = int16Slot(event.parentItem);
    linkedVariant = event.parentPhraseVariant;
  }
  payload[Payload.optionalPhrase] = -1;
  payload[Payload.amount] = int16Slot(event.amountRuntimeValue);
  payload[Payload.item] = int16Slot(event.itemRuntimeValue);
  payload[Payload.initialMonths] = int16Slot(event.monthsInitial);
  payload[Payload.remainingMonths] = int16Slot(monthsRemaining(state, event));
  payload[Payload.phraseVariants] = int16Slot(event.phraseVariant | (linkedVariant << 8));
}

/**
 * Calls off an invasion (native EventInvasionCalledOff): it stops and counts as fired.
 * @param {Object} event invasion event record
 * @returns {void}
 */
export function callOffInvasion(event) {
  event.isActive = 0;
  event.flags |= FIRED_FLAG;
}

/**
 * Posts a message with a payload when the message queue exists.
 * @param {Object} state city state with optional cityMessages
 * @param {number} type message id
 * @param {number} argument0 first message argument
 * @param {number} argument1 second message argument
 * @param {number[]|null} phrases payload slots or null
 * @returns {void}
 */
function postInvasionMessage(state, type, argument0, argument1, phrases) {
  if (state.cityMessages) publish(state, type, { argument0, argument1, phrases });
}

/** Landing phrases of the sea invasion warning per item 1, 2 and 4 (item 3 posts nothing). */
const LANDING_PHRASES = Object.freeze({ 1: 296, 2: 295, 4: 297 });

/**
 * Posts the warning that invaders landed from the sea (native InvasionWarningPost, game/events/InvasionWarning.c): only
 * for an invasion event of item 1 to 4; the payload takes the caller phrase and message kind of the item, the event
 * payload and the landing phrase; item 3 posts nothing. The event popup flag is set before the message.
 * @param {Object} state city state with scenarioEvents, invasionCounter, eventPopup and cityMessages
 * @param {number} eventId scenario event id of the invasion
 * @param {number} gridOffset grid index of the landing transport (the message argument)
 * @returns {void}
 */
export function postLandingWarning(state, eventId, gridOffset) {
  const events = state.scenarioEvents ?? [];
  if (eventId < 0 || eventId >= events.length) return;
  const event = events[eventId];
  if (event.type !== INVASION_EVENT_TYPE) return;
  const item = event.itemRuntimeValue;
  if (item < 1 || item > ITEM_PAYLOAD.length) return;
  const payload = new Array(PAYLOAD_SLOTS).fill(0);
  const row = ITEM_PAYLOAD[item - 1];
  payload[Payload.callerPhrase] = row.caller;
  payload[Payload.callerMessageKind] = row.kind + (row.byFavour && parentByFavour(state, event) ? 1 : 0);
  buildPayload(state, event, payload);
  if (LANDING_PHRASES[item] === undefined) return;
  payload[Payload.phrase] = LANDING_PHRASES[item];
  state.eventPopup = 1;
  postInvasionMessage(state, MESSAGE_INVASION_WARNING, state.invasionCounter ?? 0, gridOffset, payload);
}

/**
 * Processes a scenario invasion event (InvasionEventProcess, DayStepInvasions and the invasion follow-up): a fired
 * event does nothing; a running favour invasion is called off at kingdom rating 15; at the due month the invasion
 * launches (items 1 to 4), is marked fired and schedules its completion follow-up; 1, 6, 12 and 24 months before the
 * arrival, and on any other due month, one warning is posted per stage.
 * @param {Object} state city state with scenarioEvents, city.kingdomRating, calendar, invasion points, empire.cities
 *   and rng; optional cityMessages
 * @param {Object} event invasion event record
 * @returns {number} the entry tile of the launch, or 0 when nothing launched
 */
export function processInvasionEvent(state, event) {
  if ((event.flags & FIRED_FLAG) !== 0) return 0;
  const item = event.itemRuntimeValue;
  const payload = new Array(PAYLOAD_SLOTS).fill(0);
  if (item >= 1 && item <= 4) {
    const row = ITEM_PAYLOAD[item - 1];
    payload[Payload.callerPhrase] = row.caller;
    payload[Payload.callerMessageKind] = row.kind + (row.byFavour && parentByFavour(state, event) ? 1 : 0);
  }
  buildPayload(state, event, payload);
  if (!eventIsRunning(state, event)) return 0;
  if (parentByFavour(state, event) && (state.city?.kingdomRating ?? 0) >= CALLED_OFF_RATING) {
    state.eventPopup = 1;
    postInvasionMessage(state, MESSAGE_ATTACK_CALLED_OFF, 0, 0, null);
    callOffInvasion(event);
    return 0;
  }
  const months = monthsRemaining(state, event);
  if (months === 0) {
    let result = 0;
    if (item >= 1 && item <= 4) {
      const kinds = [state.enemyKind ?? 0, InvasionNation.egyptian, InvasionNation.egyptian, InvasionNation.bedouin];
      result = launchInvasion(state, kinds[item - 1], event.amountRuntimeValue, event.routeRuntimeValue,
        event.attackTarget, event.id);
      if (result !== 0) {
        state.eventPopup = 1;
        payload[Payload.phrase] = ARRIVAL_PHRASES[item - 1];
      }
    }
    event.flags |= FIRED_FLAG;
    if (result !== 0) {
      state.eventPopup = 1;
      postInvasionMessage(state, MESSAGE_INVASION_WARNING, state.invasionCounter ?? 0, result, payload);
    }
    scheduleFollowup(state, event, event.onCompleted, reasonPhrase(state, event, EventOutcome.completed));
    return result;
  }
  const stage = WARNING_STAGES.find((candidate) => candidate.months === months);
  let warning = stage;
  if (!warning) {
    if (!isDueIgnoringFlags(state, event) || months <= 1) return 0;
    warning = WARNING_STAGES[WARNING_STAGES.length - 1];
  }
  let message = 0;
  if (item >= 1 && item <= 4) {
    payload[Payload.phrase] = warning.rows[item - 1][0];
    message = warning.rows[item - 1][1];
  }
  if ((warning.bit & event.invasionWarningsShown) === 0) {
    event.invasionWarningsShown |= warning.bit;
    state.eventPopup = isDueIgnoringFlags(state, event) ? 1 : 0;
    postInvasionMessage(state, message, 0, 0, payload);
  }
  return 0;
}

/**
 * Daily-step invasion pass (DayStepInvasions, EventsProcessInvasions): outside the editor, every invasion event is
 * processed in table order with the search flag set and the current event index following the scan
 * (ScenarioInvasionNext); the index steps back once when the scan ends.
 * @param {Object} state city state with scenarioEvents; editorActive skips the pass
 * @returns {void}
 */
export function runInvasionEvents(state) {
  if (state.editorActive === 1 || state.editorActive === true) return;
  const events = state.scenarioEvents ?? [];
  state.invasionSearchFlag = 1;
  let index = 0;
  while (index < events.length) {
    const event = events[index];
    if (event.type === INVASION_EVENT_TYPE) {
      event.id = index;
      state.currentEventIndex = index;
      processInvasionEvent(state, event);
    }
    index += 1;
  }
  state.currentEventIndex = (state.currentEventIndex ?? 0) - 1;
}
