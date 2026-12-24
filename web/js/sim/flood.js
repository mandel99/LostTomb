/**
 * Floods of the Nile: the flood calendar of the year (rising, crest, receding and the cycles around them), the
 * floodplain settings of each season (duration, season start, quality and the next quality), the floodplain lists
 * that are flooded and drained, the tile changes of a flooded or drained tile, and the walkers moved off the water
 * when a flood ends.
 * Original owners: game/simulation/FloodSeasonLive.c (FloodSeasonUpdateLive, the calendar), FloodSeasonUpdates.c
 * (the season start, the quality steps, the recede pass), FloodSimulation.c (the quality roll and the list
 * construction), FloodSettings.c, FloodListProcess.c, FloodTileLive.c (tile changes) and FloodEnd.c (end of flood).
 * Tick: updateFlood runs every city tick before the city phases (advanceTick, through updateFloods). It is skipped
 * while state.suppressFloodEvent is set.
 * Map routing, surface refresh, walker kills and the farm and luxury hooks come from `state.flood.hooks`; missing
 * hooks are skipped. The random generator is `state.rng` (advance() returns the values object).
 */
import { BuildingType } from "./buildMenu.js";
import { isFarmType } from "./farms.js";
import { BuildingState } from "./cityState.js";
import { refreshFloodDepthAround } from "./floodDepth.js";
import { MessageId, publish } from "./cityMessages.js";
import { ensureTileChain } from "./tileChain.js";

/** Flood states of the calendar (game/simulation/FloodStateIds.h). */
export const FloodState = Object.freeze({
  Imminent: 1, Rising: 2, Crest: 3, Receding: 4, Ended: 5, None: 6,
});

/** Calendar constants. The year scale is 9792 / 25 (FloodSimulationInitializeScale). */
const YEAR_TICKS = 9792;
const YEAR_SCALE = YEAR_TICKS / 25;
const CALENDAR_DIVISOR = 25;
const LIST_COUNT = 30;
const SEASON_MONTH_DAYS = 30;
const MONTH_TICKS = 16;
const DAY_TICKS = 51;
const TICK_CYCLE = 6;
const ENDING_CYCLES = 28;
const RECEDE_PASSES_MAX = 5;
const RECEDE_WINDOW = 60;
const PERCENT_SCALE = 100;
/** Quality steps: the settings move 5 per tick toward the next quality; a Osiris complex adds 10. */
const QUALITY_STEP = 5;
const OSIRIS_BONUS = 10;
const QUALITY_MAX = 100;
const QUALITY_MIN = 0;
/** Floodplain season defaults (FloodSettings.c). */
const DEFAULT_SEASON = 180;
const DEFAULT_DURATION = 70;
const DEFAULT_QUALITY = 100;
/** Walker types and actions of a flood's end (WalkerTypeIds.h, WalkerMotionIds.h). */
const WalkerType = Object.freeze({
  TradeShip: 20, FishingBoat: 25, Transport: 77, Warship: 78, EnemyTransport: 92, EnemyWarship: 93,
  EgyptianWarship: 100, EgyptianTransport: 101, StandardBearer: 14, Schoolchild: 28,
});
const TRADE_SHIP_ACTION_DOCKED = 10;
const FISHING_BOAT_ACTION_UNLOADING = 12;
/** Walker types moved off the flood (FloodEnd.c). */
const MOVED_AT_END = new Set([WalkerType.Transport, WalkerType.Warship, WalkerType.EnemyTransport,
  WalkerType.EnemyWarship, WalkerType.EgyptianWarship, WalkerType.EgyptianTransport]);
/** Walker types that stay when a flood drains a tile (FloodTileLive.c). */
const KEPT_ON_FLOOD = new Set([WalkerType.StandardBearer, WalkerType.Schoolchild]);
/** Building types that a flood never destroys (FloodTileLive.c ExemptBuilding). */
const EXEMPT_FROM_FLOOD = new Set([
  BuildingType.BurningRuin, BuildingType.NativeHut, BuildingType.NativeMeeting, BuildingType.NativeCrops,
  BuildingType.ArchitectPost, BuildingType.WaterLift, BuildingType.Roadblock,
]);
/** Warning at the farm-harvest-warning day of the flood (before === 49). */
const FARM_WARNING_DAY = 49;
const BEGIN_FLOOD_DAY = 1;
const END_FLOOD_DAY = 1;
/** Imminent flood window (cycles before the flood) and the ended window (cycles after). */
const IMMINENT_WINDOW = ENDING_CYCLES;
/** Osiris god index (religion/GodIds.h: Osiris = 0). */
const OSIRIS_GOD = 0;
/** Terrain flags (map/TerrainFlags.h). */
const TERRAIN = Object.freeze({
  WATER: 4,
  BUILDING: 8,
  ROAD: 64,
  RUBBLE: 4096,
  FLOODPLAIN: 65536,
  DEEP_WATER: 67108864,
  SUBMERGED_ROAD: 134217728,
  GROUNDWATER: 128,
  MEADOW: 2048,
  WELL_ACCESS: 8192,
  IRRIGATED: 16777216,
  MONUMENT_SITE: 268435456,
});
/** Flags kept when a tile is not cleared (TerrainMaskNotClear). */
const TERRAIN_MASK_NOT_CLEAR = (~(TERRAIN.GROUNDWATER | TERRAIN.MEADOW | TERRAIN.WELL_ACCESS |
  TERRAIN.FLOODPLAIN | TERRAIN.IRRIGATED | TERRAIN.MONUMENT_SITE)) >>> 0;
/** Map row stride of the grids. */
const GRID_STRIDE = 228;
/** Farm footprint size (3 by 3 tiles). */
const FARM_SIZE = 3;
/** Footprint markers of a farm in the flood (native 2) and the flood-tile footprint of a cleared farm. */
const FARM_FOOTPRINT = 2;
/** Number of walker records scanned by a flood's end (WalkerRecords). */
const WALKER_LIMIT = 2000;
/** Fertility factors of a flooded floodplain tile (FloodTileLive.c). */
const FERTILITY_PER_DEPTH = 0.03333333333333333;
const FERTILITY_SCALE = 99.0;

/**
 * Wraps a value to a signed 32-bit integer.
 * @param {number} value integer value
 * @returns {number} the int32 value
 */
function i32(value) { return value | 0; }

/**
 * Tests a divisor the way the native does: zero, or the INT32_MIN / -1 overflow, faults and stops the calendar.
 * @param {number} a dividend
 * @param {number} b divisor
 * @returns {boolean} true when the division is safe
 */
function validDivisor(a, b) {
  return !(b === 0 || (a === -2147483648 && b === -1));
}

/**
 * Creates an empty flood world: no floodplain, default settings and 30 empty lists.
 * @returns {Object} a flood state (see FloodState in cityState.js JSDoc)
 */
export function createFloodWorld() {
  return {
    hasFloodplain: false,
    state: FloodState.None,
    currentList: 0,
    seasonMonth: 0,
    progress: 0,
    settings: floodSettingsDefaults(),
    lists: Array.from({ length: LIST_COUNT }, () => ({ tiles: [], cursor: null, recedePasses: 0 })),
    recedeTick: 0,
    lastRecedeTick: 0,
    processed: 0,
    recalculate: 0,
    hooks: {},
  };
}

/**
 * Default floodplain settings (FloodplainSettingsSetDefaults).
 * @returns {Object} settings with the season, duration and quality defaults
 */
export function floodSettingsDefaults() {
  return {
    initialSeason: DEFAULT_SEASON,
    initialDuration: DEFAULT_DURATION,
    initialQuality: DEFAULT_QUALITY,
    season: DEFAULT_SEASON,
    duration: DEFAULT_DURATION,
    quality: DEFAULT_QUALITY,
    nextQuality: DEFAULT_QUALITY,
    lastQuality: 0,
  };
}

/**
 * Resets the season settings to their defaults (FloodplainSettingsResetSeason).
 * @param {Object} settings floodplain settings
 * @returns {void}
 */
export function resetFloodSeason(settings) {
  settings.season = settings.initialSeason;
  settings.duration = settings.initialDuration;
}

/**
 * Computes the flood quality of the season (FloodManagerGetFloodQuality): the settings quality, plus the Osiris bonus
 * when the Osiris temple complex stands, capped at 100.
 * @param {Object} settings floodplain settings
 * @param {boolean} osirisComplex true when the Osiris complex is placed
 * @returns {number} quality 0..100
 */
export function floodQuality(settings, osirisComplex) {
  const quality = settings.quality + (osirisComplex ? OSIRIS_BONUS : 0);
  return quality > QUALITY_MAX ? QUALITY_MAX : quality;
}

/**
 * Rolls the quality of the next flood (FloodManagerComputeNextFloodQuality). The roll uses the 11 weighted steps
 * from -100 to +100 and clamps the result to 0..100.
 * @param {Object} settings floodplain settings; nextQuality is updated
 * @param {{advance: function(): {random1_15Bit: number}}} rng random generator
 * @returns {void}
 */
export function computeNextFloodQuality(settings, rng) {
  const weights = [2, 3, 5, 10, 15, 30, 15, 10, 5, 3, 2];
  const changes = [100, 80, 60, 40, 20, 0, -20, -40, -60, -80, -100];
  const values = rng.advance();
  const roll = (values.random1_15Bit % 99) + 1;
  let cumulative = 0;
  let change = 9999;
  for (let index = 0; index < weights.length; index += 1) {
    cumulative += weights[index];
    if (roll < cumulative) {
      change = changes[index];
      break;
    }
  }
  let value = i32(settings.nextQuality + change);
  if (value >= QUALITY_MAX) value = QUALITY_MAX;
  settings.nextQuality = value;
  if (value <= QUALITY_MIN) value = QUALITY_MIN;
  settings.nextQuality = value;
}

/**
 * Adds a delta to the next quality, clamped to 0..100 (Int32AddClamped0_100).
 * @param {Object} settings floodplain settings
 * @param {number} delta change in quality points
 * @returns {void}
 */
function addNextQuality(settings, delta) {
  const value = settings.nextQuality + delta;
  settings.nextQuality = value < QUALITY_MIN ? QUALITY_MIN : value > QUALITY_MAX ? QUALITY_MAX : value;
}

/**
 * Lowers the next flood quality by 30..100 points, chosen by the CRT random (FloodManagerDecreaseNextFloodQuality).
 * @param {Object} settings floodplain settings
 * @param {function(): number} crtNext CRT random generator
 * @returns {void}
 */
export function decreaseNextFloodQuality(settings, crtNext) {
  const remainder = crtNext() % 8;
  addNextQuality(settings, (-3 - remainder) * 10);
}

/**
 * Raises the next flood quality by 30..100 points, chosen by the CRT random (FloodManagerIncreaseNextFloodQuality).
 * @param {Object} settings floodplain settings
 * @param {function(): number} crtNext CRT random generator
 * @returns {void}
 */
export function increaseNextFloodQuality(settings, crtNext) {
  const remainder = crtNext() % 8;
  addNextQuality(settings, (remainder + 3) * 10);
}

/**
 * Whether the placed temple complex of the city belongs to Osiris (the complex test of FloodManagerGetFloodQuality).
 * @param {Object} state city state with city and flood.hooks.buildingGroupIndex(state, id)
 * @returns {boolean} true when the Osiris complex is placed
 */
export function hasOsirisComplex(state) {
  const city = state.city;
  const hooks = state.flood?.hooks || {};
  return city.templeComplexPlaced !== 0 && !!hooks.buildingGroupIndex &&
    hooks.buildingGroupIndex(state, city.templeComplexBuildingId) === OSIRIS_GOD;
}

/** Nilometer prediction message per quality class (quality plus 19, divided by 20): none, poor, mediocre, good, excellent, perfect. */
const PREDICTION_CLASS_COUNT = 6;
const PREDICTION_ROUNDING = 19;
const PREDICTION_CLASS_WIDTH = 20;

/**
 * Announces the predicted flood quality when the flood has ended and the map has a floodplain
 * (FloodManagerFloodPredictionNotification, day 8): raises the event popup and posts the nilometer message; the poor
 * and mediocre classes use the Osiris texts when the Osiris god is enabled.
 * @param {Object} state city state with flood, city, godConfig.godStatus, cityMessages and eventPopup
 * @returns {void}
 */
export function floodPredictionNotification(state) {
  const w = state.flood;
  if (!w || w.state !== FloodState.Ended || !w.hasFloodplain) return;
  state.eventPopup = 1;
  const quality = floodQuality(w.settings, hasOsirisComplex(state));
  const osirisEnabled = Boolean(state.godConfig?.godStatus?.[OSIRIS_GOD]);
  let message;
  switch (Math.trunc((quality + PREDICTION_ROUNDING) / PREDICTION_CLASS_WIDTH)) {
    case 0: message = MessageId.NilometerPredictionNoInundation; break;
    case 1: message = osirisEnabled ? MessageId.NilometerPredictionPoorOsiris : MessageId.NilometerPredictionPoor; break;
    case 2: message = osirisEnabled ? MessageId.NilometerPredictionMediocreOsiris : MessageId.NilometerPredictionMediocre; break;
    case 3: message = MessageId.NilometerPredictionGood; break;
    case 4: message = MessageId.NilometerPredictionExcellent; break;
    case PREDICTION_CLASS_COUNT - 1: message = MessageId.NilometerPredictionPerfect; break;
    default: return;
  }
  if (state.cityMessages) publish(state, message);
}

/**
 * Starts a flood season (FloodplainSettingsBeginSeason): resets the season to the defaults, takes the last quality
 * and rolls the next one.
 * @param {Object} state city state with flood, city and rng; flood.hooks.buildingGroupIndex(state, id) gives the god
 * @returns {void}
 */
export function beginFloodSeason(state) {
  const w = state.flood;
  const s = w.settings;
  s.duration = s.initialDuration;
  s.season = s.initialSeason;
  s.nextQuality = s.initialQuality;
  s.lastQuality = floodQuality(s, hasOsirisComplex(state));
  computeNextFloodQuality(s, state.rng);
}

/**
 * Advances the recede pass of a flood list (FloodListAdvanceRecedePass): up to five passes, each draining the list
 * as a full pass in the recede mode.
 * @param {Object} state city state with flood
 * @param {{tiles: Array, cursor: number|null, recedePasses: number}} list flood list
 * @returns {void}
 */
export function advanceRecedePass(state, list) {
  if (list.recedePasses < RECEDE_PASSES_MAX) {
    list.recedePasses += 1;
    processFloodList(state, list, 0, 1, 1);
  }
}

/**
 * Advances the cursor of a list to the next tile, or null past the end.
 * @param {{tiles: Array}} list flood list
 * @param {number} index current index
 * @returns {number|null} next index or null
 */
function nextIndex(list, index) {
  return index + 1 < list.tiles.length ? index + 1 : null;
}

/**
 * Processes one flood list (FloodListProcess). The cursor starts at the head, skipped by the percent of the list,
 * and walks the tiles; floodplain tiles are updated in the given mode. Unless `all` is set, only about a 25th of the
 * list is visited per call.
 * @param {Object} state city state
 * @param {{tiles: Array, cursor: number|null}} list flood list
 * @param {number} mode 1 floods the tiles, 0 drains them
 * @param {number} percent start offset in percent of the list
 * @param {number} all nonzero processes the whole list
 * @returns {void}
 */
export function processFloodList(state, list, mode, percent, all) {
  let count = list.tiles.length;
  if (count === 0) return;
  if (list.cursor === null) {
    list.cursor = list.tiles.length ? 0 : null;
    if (list.cursor !== null && percent) {
      const p = percent < 0 ? 0 : percent;
      let skip = Math.trunc((p * count) / PERCENT_SCALE) | 0;
      while (skip !== 0 && list.cursor !== null) {
        list.cursor = nextIndex(list, list.cursor);
        skip = i32(skip - 1);
      }
    }
  }
  if (list.cursor === null) return;
  if (!all) {
    count = Math.trunc(count / CALENDAR_DIVISOR) + 1;
    if (count < 1) count = 1;
  }
  while (list.cursor !== null && count !== 0) {
    const tile = list.tiles[list.cursor];
    if (tile.isFloodplain) updateFloodTile(state, tile, mode !== 0);
    list.cursor = nextIndex(list, list.cursor);
    count = i32(count - 1);
  }
}

/**
 * Sets a floodplain tile flooded or drained (FloodTileUpdateLive). A flooded tile loses rubble and roads sink, its
 * fertility follows the depth, and buildings on it are destroyed (farms keep their footprint unless Osiris
 * protects them); walkers on it are killed. A drained tile loses its water and the stranded ships move off.
 * Map and routing refreshes go through `state.flood.hooks.refreshTile(state, tile, change)`.
 * @param {Object} state city state with grids (terrain, buildingIds, footprints, meadow), buildings, city, walkers
 * @param {{gridOffset: number, x: number, y: number, depth: number, isFloodplain: boolean}} tile floodplain tile
 * @param {boolean} flooded true to flood, false to drain
 * @returns {void}
 */
export function updateFloodTile(state, tile, flooded) {
  const grids = state.grids;
  const hooks = state.flood.hooks || {};
  const terrain = grids.terrain;
  const o = tile.gridOffset;
  if (flooded) {
    if (grids.tileDirection) grids.tileDirection[o] = 0;
    let t = (terrain[o] & ~TERRAIN.RUBBLE) | TERRAIN.WATER;
    terrain[o] = t;
    if (grids.meadow) {
      grids.meadow[o] = tile.isFloodplain ? Math.trunc(tile.depth * FERTILITY_PER_DEPTH * FERTILITY_SCALE) & 255 : 0;
    }
    const id = grids.buildingIds[o];
    const masked = (t & TERRAIN_MASK_NOT_CLEAR) >>> 0;
    if (masked & TERRAIN.ROAD) {
      t = (t & ~TERRAIN.ROAD) | TERRAIN.SUBMERGED_ROAD;
      terrain[o] = t;
    }
    refreshFloodDepthAround(state, tile.x, tile.y);
    if (hooks.refreshTile) hooks.refreshTile(state, tile, "flooded");
    if ((masked & TERRAIN.BUILDING) !== 0 && id !== 0) floodBuilding(state, id, tile);
    killWalkersOnTile(state, o, hooks);
    return;
  }
  const id = grids.buildingIds[o];
  let t = terrain[o];
  if (t & TERRAIN.WATER) {
    t &= ~(TERRAIN.WATER | TERRAIN.DEEP_WATER);
    if (t & TERRAIN.SUBMERGED_ROAD) t = (t & ~TERRAIN.SUBMERGED_ROAD) | TERRAIN.ROAD;
    terrain[o] = t;
    refreshFloodDepthAround(state, tile.x, tile.y);
    if (hooks.refreshTile) hooks.refreshTile(state, tile, "receded");
    if (hooks.moveStrandedWalkers) hooks.moveStrandedWalkers(state, o);
  } else if (hooks.refreshTile) {
    hooks.refreshTile(state, tile, "dry");
  }
  if (id > 0 && isFarmType(state.buildings[id].buildingType) && hooks.regionHasWater &&
      !hooks.regionHasWater(state, id)) {
    const b = state.buildings[id];
    const start = (state.mapOrigin ?? 0) + b.x + GRID_STRIDE * b.y;
    for (let y = 0; y < FARM_SIZE; y += 1) {
      const row = start + y * GRID_STRIDE;
      for (let x = 0; x < FARM_SIZE; x += 1) {
        grids.footprints[row + x] = FARM_FOOTPRINT;
        terrain[row + x] |= TERRAIN.BUILDING;
      }
    }
    if (hooks.placeFarm) hooks.placeFarm(state, id);
  }
}

/**
 * Destroys a building on a flooded tile, or clears the footprint of a farm (the part of FloodTileUpdateLive).
 * Exempt types are left alone, farms keep their workers and progress reset, and Osiris can protect farms.
 * @param {Object} state city state
 * @param {number} id building id on the tile
 * @param {{gridOffset: number}} tile flooded tile
 * @returns {void}
 */
function floodBuilding(state, id, tile) {
  const b = state.buildings[id];
  const grids = state.grids;
  if (EXEMPT_FROM_FLOOD.has(b.buildingType) || b.state === BuildingState.DeletedByPlayer) return;
  if (!isFarmType(b.buildingType)) {
    b.state = BuildingState.DeletedByPlayer;
    b.demolitionMarked = 1;
    return;
  }
  if (state.city.osirisFloodDestroysFarms !== 0) {
    state.city.osirisFloodDestroysFarms = 2;
    b.state = BuildingState.DeletedByPlayer;
    return;
  }
  const start = (state.mapOrigin ?? 0) + b.x + GRID_STRIDE * b.y;
  let full = true;
  for (let y = 0; y < FARM_SIZE && full; y += 1) {
    for (let x = 0; x < FARM_SIZE; x += 1) {
      const i = start + GRID_STRIDE * y + x;
      const a = grids.terrain[i];
      if (a & TERRAIN.BUILDING) {
        grids.footprints[i] = 0;
        grids.terrain[i] = a & ~TERRAIN.BUILDING;
      } else {
        full = false;
      }
    }
  }
  b.farmProgress = 0;
  b.numWorkers = 0;
  b.assignedWalkerCount = 0;
  b.farmLaborDays = 0;
  if (state.flood.hooks && state.flood.hooks.refreshTile) state.flood.hooks.refreshTile(state, tile, "farm");
}

/**
 * Kills the walkers on the tile chain of a flooded tile, except the bearers and schoolchildren (native
 * WalkerSetStateDead). The walk stops at a self-linked walker, as the native loop does.
 * @param {Object} state city state with walkers and the tile chain
 * @param {number} offset grid offset of the tile
 * @param {Object} hooks flood hooks; killWalker(state, id) performs the kill
 * @returns {void}
 */
function killWalkersOnTile(state, offset, hooks) {
  if (!hooks.killWalker || !state.walkers) return;
  const chain = ensureTileChain(state);
  if (!chain) return;
  let id = chain.gridHeads[offset];
  while (id !== 0 && chain.walkers[id].nextWalkerIdOnSameTile !== id) {
    const walker = chain.walkers[id];
    if (!KEPT_ON_FLOOD.has(walker.type)) hooks.killWalker(state, id);
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
}

/**
 * Ends a flood (FloodsEnd): resets the season and moves the ships and military walkers that stand on the water to
 * dry land. A docked trade ship and an unloading fishing boat stay where they are.
 * @param {Object} state city state with flood and walkers; flood.hooks.moveWalkerToDryTile(state, id) moves one
 * @returns {void}
 */
export function endFlood(state) {
  const w = state.flood;
  resetFloodSeason(w.settings);
  const hooks = w.hooks || {};
  const walkers = state.walkers || [];
  for (let id = 1; id < WALKER_LIMIT && id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (!walker) continue;
    let move = false;
    if (walker.type === WalkerType.TradeShip) {
      if (walker.actionState === TRADE_SHIP_ACTION_DOCKED) continue;
      move = walker.actionState !== FISHING_BOAT_ACTION_UNLOADING;
    } else if (walker.type === WalkerType.FishingBoat) {
      move = walker.actionState !== FISHING_BOAT_ACTION_UNLOADING;
    } else {
      move = MOVED_AT_END.has(walker.type);
    }
    if (move && hooks.moveWalkerToDryTile) hooks.moveWalkerToDryTile(state, id);
  }
}

/**
 * Runs the flood calendar for one tick (FloodSeasonUpdateLive). Sets the state of the flood, the current list,
 * begins the season at day 49 or 1, ends it on the day after the flood, flags routing refreshes, and drains the
 * lists while the water recedes. Floodplain lists are processed every tick of a rising or receding flood.
 * @param {Object} state city state with flood, tick, day, month, year, scenario.startYear, rng
 * @returns {void}
 */
export function updateFlood(state) {
  const w = state.flood;
  if (!w) return;
  const s = w.settings;
  const hooks = w.hooks || {};
  if (!w.hasFloodplain) {
    w.state = FloodState.None;
    s.quality = 0;
    return;
  }
  if (state.tick === 1 && w.state !== FloodState.Rising) {
    const target = s.nextQuality;
    const quality = s.quality;
    if (quality > target) {
      const step = i32(quality - QUALITY_STEP);
      s.quality = step > target ? step : target;
    } else if (quality < target) {
      const step = i32(quality + QUALITY_STEP);
      s.quality = step < target ? step : target;
    }
  }

  const startYear = state.scenario?.startYear ?? 0;
  const year = i32(state.year - startYear);
  const season = s.season;
  const length = w.progress;
  const base = Math.trunc(year * YEAR_SCALE) | 0;
  const span = s.lastQuality * length * 0.01;
  let begin = i32(i32(Math.trunc(i32(season * 105) / 100) + base) + 15);
  let end = i32(i32(s.duration + i32(length * 2)) + begin);
  const transition = Math.trunc(span) | 0;
  const day = i32(i32(state.month * MONTH_TICKS) + state.day);
  const ticks = i32(i32(day * DAY_TICKS) + state.tick);
  const time = i32(Math.trunc(year * YEAR_TICKS) + ticks);
  const previous = Math.trunc((time - 1) / CALENDAR_DIVISOR) | 0;
  const current = Math.trunc(time / CALENDAR_DIVISOR) | 0;
  const diff = i32(begin - current);
  if (YEAR_SCALE * 0.5 < diff) {
    const period = Math.trunc(YEAR_SCALE) | 0;
    begin = i32(begin - period);
    end = i32(end - period);
  }
  w.seasonMonth = Math.trunc(season / SEASON_MONTH_DAYS) | 0;
  const before = i32(begin - current);
  const after = i32(current - end);
  let r;
  if (current < begin || current >= end) {
    w.currentList = LIST_COUNT;
    if (before >= 0 && before < IMMINENT_WINDOW) w.state = FloodState.Imminent;
    else if (after >= 0 && after < IMMINENT_WINDOW) w.state = FloodState.Ended;
    else w.state = FloodState.None;
  } else {
    if (current < i32(begin + transition)) {
      w.state = FloodState.Rising;
      r = i32(before + LIST_COUNT);
    } else if (current < i32(end - transition)) {
      w.state = FloodState.Crest;
      r = i32(LIST_COUNT - transition);
    } else {
      w.state = FloodState.Receding;
      r = i32(after + LIST_COUNT + 1);
    }
    r = i32(r - 1);
    w.currentList = r < 0 ? 0 : r > LIST_COUNT ? LIST_COUNT : r;
  }

  if (current !== previous) {
    if (current < begin || current >= end) {
      if (before === FARM_WARNING_DAY) {
        if (hooks.farmWarning) hooks.farmWarning(state);
      } else if (before === BEGIN_FLOOD_DAY) {
        beginFloodSeason(state);
      } else if (after === END_FLOOD_DAY) {
        endFlood(state);
      }
    } else if (current < i32(begin + transition) || current >= i32(end - transition)) {
      w.recalculate = 1;
      // Native recalculate is the flag of the health step (healthRecomputeDistances).
      state.healthRecalculate = 1;
    } else if (current === i32(begin + length)) {
      for (const list of w.lists) list.recedePasses = 0;
    }
  }

  if (current >= i32(end - length)) {
    let elapsed = i32(length + after);
    if (elapsed < 0) elapsed = i32(elapsed + (Math.trunc(YEAR_SCALE) | 0));
    const sample = Math.trunc(time / (CALENDAR_DIVISOR * (1 / TICK_CYCLE))) | 0;
    const index = i32(i32(sample % TICK_CYCLE) + i32(elapsed * TICK_CYCLE));
    const limit = i32(length * RECEDE_WINDOW);
    const selected = index <= limit ? index : limit;
    if (index < limit && selected !== w.lastRecedeTick) {
      w.lastRecedeTick = selected;
      if (!validDivisor(selected, length)) return;
      let remainder = selected % length;
      if (remainder >= i32(length - 1)) remainder = i32(length - 1);
      const listIndex = i32(w.currentList - remainder);
      if (listIndex >= 0 && listIndex < w.currentList) advanceRecedePass(state, w.lists[listIndex]);
    }
    w.recedeTick = index;
  }

  const period = Math.trunc(CALENDAR_DIVISOR) | 0;
  if (!validDivisor(time, period)) return;
  const a = i32(i32(time % period) * PERCENT_SCALE);
  if (!validDivisor(a, period)) return;
  const percent = Math.trunc(a / period) | 0;
  if (w.state === FloodState.Rising || w.state === FloodState.Receding) {
    processFloodList(state, w.lists[w.currentList], w.state === FloodState.Rising ? 1 : 0, percent, 0);
    w.processed = 0;
  }
}
