/**
 * Fire and collapse: the fire and damage risk of each building, the fires that start from a full fire risk, the
 * collapses from a full damage risk, the burning ruins that age and spread the fire, and the rubble left behind.
 * Original owners: game/building/Fire.c (BuildingUpdateRisks, FireManagerProcessBurningBuildings at
 * 4626224, BuildingDestroyByFire, BuildingDestroyLinkedParts, BuildingBurnComplex), game/building/LinkedParts.c
 * (BuildingFollowLink).
 * Ticks: updateFire (the risk pass) runs in TickStepFireDamage (phase 44); updateBurningRuins runs in
 * TickStepBurningRuins (phase 43).
 * Map tiles, messages, tutorial flags, complex buildings and the population removal come from `state.fireHooks`.
 * The random generator is `state.rng`. Message ids 111 (fire) and 112 (collapse) are the native literals 111 and
 * 112.
 */
import { undoRecordOf } from "./undoArming.js";
import { buildFloodDepth } from "./floodDepth.js";
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { buildingTypesChanged } from "./recordIndex.js";

/** Message ids of a fire and a collapse (native literals 111 and 112). */
export const FireMessage = Object.freeze({ Fire: 111, Collapse: 112 });
/** Minimum ticks between two disaster messages of one kind (native 15001). */
const MESSAGE_GAP = 15001;
/** Cooldown of a disaster popup, in ticks (PostDisaster). */
const POPUP_COOLDOWN = 12;
/** Fire risk at or above which a building burns (fireRisk > 999). */
const FIRE_LIMIT = 999;
/** Damage risk at which a building collapses. */
const DAMAGE_LIMIT = 1000;
/** Fire risk set on a complex that burns outright. */
const COMPLEX_FIRE_RISK = 1000;
/** Ticks a burning ruin lasts before it is cleared (timer at 33). */
const RUIN_TIMER_END = 33;
/** Maximum burning ruins listed (the native burning list holds 499). */
const BURNING_LIST_MAX = 499;
/** Chain limit when walking the parts of a multi-part building (525). */
const PART_CHAIN_LIMIT = 525;
/** Building records scanned (BuildingRecordCount). */
const BUILDING_LIMIT = 4000;
/** Climate of a scenario (the scenario's climate byte) that adds fire risk and lets a ruin spread its fire more often. */
const FIRE_CLIMATE = 2;
const HARD_FIRE_BONUS = 3;
/** Tutorial flag indices (fire, collapse). */
const TUTORIAL_FIRE = 0;
const TUTORIAL_COLLAPSE = 3;
/** Terrain flags used here (map/TerrainFlags.h: Water, Floodplain). */
const TERRAIN_WATER = 4;
const TERRAIN_FLOODPLAIN = 65536;
/** Neighbour order of the eight directions, as (dx, dy) pairs in tiles (north first, clockwise). */
const DIRECTION_DX = [0, 1, 1, 1, 0, -1, -1, -1];
const DIRECTION_DY = [-1, -1, 0, 1, 1, 1, 0, -1];
/** Map row stride of the grids. */
const GRID_STRIDE = 228;
/** Houses that are not damaged by a collapse of their subtype (subtype below 2). */
const SMALL_SUBTYPE_LIMIT = 2;
/** Frozen-houses state (population/HouseFreezeIds.h: HousesFrozen = 1). */
const HOUSES_FROZEN = 1;
/** Venue types that burn as a complex. */
const VENUE_TYPES = new Set([BuildingType.Booth, BuildingType.Bandstand, BuildingType.Pavilion, BuildingType.FestivalSquare]);
/** Temple complex range: Osiris to Bast. */
const TEMPLE_COMPLEX_FIRST = BuildingType.TempleComplexOsiris;
const TEMPLE_COMPLEX_LAST = BuildingType.TempleComplexBast;

/**
 * Wraps a value to a signed 16-bit integer (native int16 store).
 * @param {number} value integer value
 * @returns {number} the int16 value
 */
function int16(value) { return ((value + 32768) & 65535) - 32768; }

/**
 * Follows the previous part links of a multi-part building to its first part (BuildingFollowLink).
 * @param {Array<Object>} buildings building records by id
 * @param {number} id building id
 * @returns {number} the id of the first part, or 0 when the chain is too long
 */
export function followLink(buildings, id) {
  let current = id;
  for (let count = 0; count < PART_CHAIN_LIMIT; count += 1) {
    const next = buildings[current].prevPartBuildingId;
    if (next < 1) return current;
    current = next;
  }
  return 0;
}

/**
 * Whether a building can burn or collapse now (the CanDamage filter of BuildingUpdateRisks): in use, not a ruin or
 * storage room, not a non-first part of a temple complex or senet house, and the first part of its chain.
 * @param {Array<Object>} buildings building records by id
 * @param {number} id building id
 * @returns {boolean} true when the building takes damage this pass
 */
function canDamage(buildings, id) {
  const b = buildings[id];
  const t = b.buildingType;
  if (b.state !== BuildingState.InUse || t === BuildingType.BurningRuin || b.ruinTimer !== 0 ||
      t === BuildingType.StorageRoom) {
    return false;
  }
  const complex = t === BuildingType.SenetHouse || t === BuildingType.Zoo || t === BuildingType.Sphinx ||
    (t >= TEMPLE_COMPLEX_FIRST && t <= TEMPLE_COMPLEX_LAST);
  if (complex && b.prevPartBuildingId !== 0) return false;
  return followLink(buildings, id) === id;
}

/**
 * Posts a disaster: opens the popup when its cooldown has run out, sends the message and counts the event.
 * @param {Object} state city state with disaster counters
 * @param {string} cooldownKey 'fireCooldown' or 'collapseCooldown'
 * @param {string} counterKey 'fireCount' or 'collapseCount'
 * @param {number} message message id
 * @param {Object} b building record
 * @returns {void}
 */
function postDisaster(state, cooldownKey, counterKey, message, b) {
  const disaster = state.disaster;
  if (disaster[cooldownKey] < 1) {
    disaster.messagePopup = true;
    disaster[cooldownKey] = POPUP_COOLDOWN;
  }
  const hooks = state.fireHooks || {};
  if (hooks.postDisaster) hooks.postDisaster(state, message, b.buildingType, b.gridOffset);
  disaster[counterKey] += 1;
}

/**
 * Sets the message flag of a disaster kind: the message is shown only after the gap since the last one.
 * @param {Object} disaster disaster state
 * @param {string} lastKey 'lastFire' or 'lastCollapse'
 * @param {number} tick the game tick
 * @returns {number} the last message tick after the update
 */
function spaceMessage(disaster, lastKey, tick) {
  if (tick - disaster[lastKey] < MESSAGE_GAP) {
    disaster.messageFlag = false;
    return disaster[lastKey];
  }
  disaster[lastKey] = tick;
  return tick;
}

/**
 * Whether a tutorial flag is still unset (the native checks flags[index] == 0).
 * @param {Object} state city state with tutorialFlags
 * @param {number} index flag index
 * @returns {boolean} true when the flag is set to zero
 */
function tutorialUnset(state, index) {
  return Array.isArray(state.tutorialFlags) && state.tutorialFlags[index] === 0;
}

/**
 * Sets a tutorial flag through the host hook.
 * @param {Object} state city state
 * @param {number} index flag index
 * @returns {void}
 */
function setTutorialFlag(state, index) {
  const hooks = state.fireHooks || {};
  if (hooks.setTutorialFlag) hooks.setTutorialFlag(state, index);
}

/**
 * Marks a ruin: its timer starts from the spawn random, it loses its walker and becomes fireproof (MarkRubble).
 * @param {Object} b building record
 * @returns {void}
 */
function markRubble(b) {
  b.ruinTimer = (b.spawnWaitRandom & 7) + 1;
  b.walkerId4 = 0;
  b.isFireProof = 1;
}

/**
 * Destroys the parts of a multi-part building along the previous and then the next links (BuildingDestroyLinkedParts).
 * @param {Object} state city state
 * @param {number} id building id
 * @param {number} burn 1 burns the parts, 0 clears them
 * @returns {void}
 */
export function destroyLinkedParts(state, id, burn) {
  let current = id;
  for (let n = 0; n < PART_CHAIN_LIMIT; n += 1) {
    current = state.buildings[current].prevPartBuildingId;
    if (current < 1) break;
    destroyChainPart(state, current, burn);
  }
  current = id;
  for (let n = 0; n < PART_CHAIN_LIMIT; n += 1) {
    current = state.buildings[current].nextPartBuildingId;
    if (current < 1) return;
    destroyChainPart(state, current, burn);
  }
}

/**
 * Destroys one part of a chain: cleared to rubble, or burned.
 * @param {Object} state city state
 * @param {number} id part id
 * @param {number} burn 1 burns the part, 0 clears it
 * @returns {void}
 */
function destroyChainPart(state, id, burn) {
  const b = state.buildings[id];
  if (burn === 0) {
    clearBuildingRect(state, id, b.x, b.y, b.size, b.size);
    b.state = BuildingState.Rubble;
  } else {
    destroyByFire(state, id, 0);
  }
}

/**
 * Clears a rectangle of tiles still owned by a building through the host hook (MapClearBuildingRect).
 * @param {Object} state city state
 * @param {number} id building id
 * @param {number} x rectangle x
 * @param {number} y rectangle y
 * @param {number} width rectangle width
 * @param {number} height rectangle height
 * @returns {void}
 */
function clearBuildingRect(state, id, x, y, width, height) {
  const hooks = state.fireHooks || {};
  if (hooks.clearBuildingRect) hooks.clearBuildingRect(state, id, x, y, width, height);
}

/**
 * Whether a destroyed building leaves a burning ruin on a tile: not on water and not on the floodplain. The original
 * tested the water only: farms never catch fire by themselves, but a fire beside them, an earthquake or a curse left ruins
 * burning on the floodplain.
 * @param {Object} state city state with grids
 * @param {number} tile grid offset of the tile
 * @returns {boolean} true when a ruin may stand there
 */
function rubbleAllowed(state, tile) {
  return (state.grids.terrain[tile] & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) === 0;
}

/**
 * Destroys a building by fire (BuildingDestroyByFire): the population leaves, the links and the venue entries are
 * released, and the building becomes a burning ruin, or is deleted on water. Its extra tiles get rubble through the
 * `squareOffset` hook of fireHooks. The native smallHouse test follows the cleared houseSize, so it is always off.
 * @param {Object} state city state
 * @param {number} id building id
 * @param {number} origin 1 when the plague started here, 0 otherwise
 * @returns {void}
 */
export function destroyByFire(state, id, origin) {
  const b = state.buildings[id];
  const hooks = state.fireHooks || {};
  if (b.buildingType === BuildingType.GatehouseUp) {
    if (hooks.complexToRubble) hooks.complexToRubble(state, id);
    return;
  }
  b.fireRisk = 0;
  b.damageRisk = 0;
  undoRecordOf(state).mode = 0;
  if (b.houseSize !== 0 && b.housePopulation !== 0 && hooks.removePeople) {
    hooks.removePeople(state, b.housePopulation);
  }
  b.housePopulation = 0;
  b.houseSize = 0;
  b.resourceId = 0;
  b.distanceFromEntry = 0;
  if (hooks.releaseLinks) hooks.releaseLinks(state, id);
  if (VENUE_TYPES.has(b.buildingType) && hooks.removeVenue) hooks.removeVenue(state, id);
  const waterNetwork = WATER_NETWORK_TYPES.has(b.buildingType);
  const smallHouse = b.houseSize !== 0 && b.subtype <= 1;
  const area = squareArea(b.size);
  if (hooks.clearBuildingTiles) hooks.clearBuildingTiles(state, id, b.x, b.y);
  if (rubbleAllowed(state, b.gridOffset)) {
    b.buildingType = BuildingType.BurningRuin;
    buildingTypesChanged();
    markRubble(b);
    b.size = 1;
    b.ruinHasPlague = origin;
    if (hooks.placeRubble) hooks.placeRubble(state, id, b.x, b.y, smallHouse);
  } else {
    b.state = BuildingState.DeletedByGame;
  }
  for (let i = 1; i < area; i += 1) {
    if (!hooks.squareOffset) break;
    const [dx, dy] = hooks.squareOffset(state, i, b.size);
    const px = b.x + dx;
    const py = b.y + dy;
    const tile = (state.mapOrigin ?? 0) + py * GRID_STRIDE + px;
    if (rubbleAllowed(state, tile) && hooks.placeRubble) {
      const rubbleId = hooks.placeRubble(state, 0, px, py, smallHouse);
      if (rubbleId) {
        const rubble = state.buildings[rubbleId];
        markRubble(rubble);
        rubble.ruinHasPlague = origin;
      }
    }
  }
  // Native MapRoutingInitializeWater after a dock, a wharf or a shipwright.
  if (waterNetwork && state.grids.floodDepth) buildFloodDepth(state);
}

/** Buildings whose destruction rebuilds the water routing (Dock, FishingWharf, Shipwright, TransportWharf, WarshipWharf, DockUp). */
const WATER_NETWORK_TYPES = new Set([
  BuildingType.Dock, BuildingType.FishingWharf, BuildingType.Shipwright, BuildingType.TransportWharf,
  BuildingType.WarshipWharf, BuildingType.DockUp,
]);

/**
 * Number of tiles of a square building of the given size (area of BuildingDestroyByFire).
 * @param {number} size building size 2..6; other sizes have no area
 * @returns {number} the square area
 */
function squareArea(size) {
  return size >= 2 && size <= 6 ? size * size : 0;
}

/**
 * Burns a temple complex or venue: every part burns outright (BuildingBurnComplex).
 * @param {Object} state city state
 * @param {number} id any part of the complex
 * @returns {void}
 */
function burnComplex(state, id) {
  let current = followLink(state.buildings, id);
  for (;;) {
    const b = state.buildings[current];
    b.ruinTimer = 1;
    b.fireRisk = COMPLEX_FIRE_RISK;
    destroyByFire(state, current, 0);
    if (state.buildings[current].nextPartBuildingId < 1) break;
    current = state.buildings[current].nextPartBuildingId;
  }
}

/**
 * Whether a building type burns as a complex: venues and the temple complexes.
 * @param {number} type building type
 * @returns {boolean} true for complex types
 */
function burnsAsComplex(type) {
  return VENUE_TYPES.has(type) || (type >= TEMPLE_COMPLEX_FIRST && type <= TEMPLE_COMPLEX_LAST);
}

/**
 * Highest building id of the city, read on every pass of a loop as the native loops do: a ruin tile that a fire of the
 * same pass adds above the old highest id is visited by that pass too.
 * @param {Object} state city state with buildings and highestBuildingId
 * @returns {number} the highest building id, inside the building table
 */
function highestBuildingIdOf(state) {
  return Math.min(state.highestBuildingId ?? state.buildings.length - 1, BUILDING_LIMIT - 1);
}

/**
 * Updates the fire and damage risks of every building for one pass and starts the fires and collapses (phase 44,
 * BuildingUpdateRisks). A building burns when its fire risk passes the limit and collapses when its damage risk
 * reaches the limit. Frozen houses are skipped.
 * @param {Object} state city state with city, buildings, buildingModels, grids.random, rng, climate, disaster
 * @returns {void}
 */
export function updateFire(state) {
  if (state.city) {
    state.city.unusedRiskTotal = 0;
    state.city.walkerContactCounter = 0;
  }
  if (state.housesFrozen === HOUSES_FROZEN || state.housesFrozen === true) return;
  const hooks = state.fireHooks || {};
  const models = state.buildingModels || [];
  const buildings = state.buildings;
  const phase = state.rng.advance().seed1 & 7;
  let routing = false;
  for (let id = 1; id <= highestBuildingIdOf(state); id += 1) {
    const b = buildings[id];
    if (!b || !canDamage(buildings, id)) continue;
    const model = models[b.buildingType] || {};
    const seed = state.grids.random[b.gridOffset];
    b.damageRisk = int16((model.damageRiskIncrement ?? 0) + b.damageRisk);
    if (b.houseSize !== 0 && b.subtype < SMALL_SUBTYPE_LIMIT) b.damageRisk = 0;
    if ((state.grids.terrain[b.gridOffset] & TERRAIN_FLOODPLAIN) !== 0) b.damageRisk = 0;
    if (b.damageRisk < DAMAGE_LIMIT) {
      const factor = (state.rng.advance().random1_15Bit % 5) + 1;
      if (((seed + id) & 7) !== phase) continue;
      updateFireRisk(state, b, model, factor);
      if (b.fireRisk > FIRE_LIMIT) {
        igniteBuilding(state, id, b);
      }
    } else {
      collapseBuilding(state, id, b);
      routing = true;
    }
  }
  if (routing && hooks.refreshRouting) hooks.refreshRouting(state);
}

/**
 * Adds the fire risk of one pass to a building (the fire part of BuildingUpdateRisks).
 * @param {Object} state city state with climate
 * @param {Object} b building record
 * @param {Object} model building model with fireRiskIncrement
 * @param {number} factor random factor 1..5
 * @returns {void}
 */
function updateFireRisk(state, b, model, factor) {
  const increment = model.fireRiskIncrement ?? 0;
  if (b.houseSize === 0) {
    if (state.climate === FIRE_CLIMATE && increment !== 0) b.fireRisk = int16(b.fireRisk + HARD_FIRE_BONUS);
    b.fireRisk = int16(b.fireRisk + int16(increment) * factor);
    if (increment === 0) b.fireRisk = 0;
  } else if (b.housePopulation < 1) {
    b.fireRisk = 0;
  } else {
    b.fireRisk = int16(b.fireRisk + int16(increment) * factor);
  }
}

/**
 * Host time of the message spacing (native gameTick of the fire context: the input clock mouse.currentTime in
 * milliseconds); without a host clock the state's gameTick stands in (tests and headless runs).
 * @param {Object} state city state with the optional hostClock
 * @returns {number} the time in milliseconds as a signed 32-bit value
 */
function gameTime(state) {
  return state.hostClock ? state.hostClock.milliseconds() | 0 : state.gameTick ?? 0;
}

/**
 * Starts a fire: the building becomes a ruin, the message and tutorial are handled, and the building burns.
 * A venue or temple complex burns as a whole; other buildings also lose their linked parts.
 * @param {Object} state city state
 * @param {number} id building id
 * @param {Object} b building record
 * @returns {void}
 */
function igniteBuilding(state, id, b) {
  const tick = gameTime(state);
  b.ruinTimer = 1;
  const disaster = state.disaster;
  let last = spaceMessage(disaster, "lastFire", tick);
  if (tutorialUnset(state, TUTORIAL_FIRE)) {
    setTutorialFlag(state, TUTORIAL_FIRE);
  } else {
    if (tick - last < MESSAGE_GAP) {
      disaster.messageFlag = false;
    } else {
      disaster.lastFire = tick;
      last = tick;
    }
    postDisaster(state, "fireCooldown", "fireCount", FireMessage.Fire, b);
  }
  if (burnsAsComplex(b.buildingType)) {
    burnComplex(state, id);
  } else {
    b.ruinTimer = 1;
    destroyByFire(state, id, 0);
    destroyLinkedParts(state, id, 1);
  }
}

/**
 * Collapses a building: it becomes rubble, its tiles are cleared, dust rises, and its parts are cleared.
 * @param {Object} state city state
 * @param {number} id building id
 * @param {Object} b building record
 * @returns {void}
 */
function collapseBuilding(state, id, b) {
  const tick = gameTime(state);
  const hooks = state.fireHooks || {};
  spaceMessage(state.disaster, "lastCollapse", tick);
  if (tutorialUnset(state, TUTORIAL_COLLAPSE)) {
    setTutorialFlag(state, TUTORIAL_COLLAPSE);
  } else {
    postDisaster(state, "collapseCooldown", "collapseCount", FireMessage.Collapse, b);
  }
  b.state = BuildingState.Rubble;
  undoRecordOf(state).mode = 0;
  if (b.buildingType === BuildingType.GatehouseUp) {
    if (hooks.clearComplexParts) hooks.clearComplexParts(state, id);
  } else {
    clearBuildingRect(state, id, b.x, b.y, b.size, b.size);
  }
  if (hooks.dust) hooks.dust(state, b.x, b.y, b.size, true);
  destroyLinkedParts(state, id, 0);
}

/**
 * Ages the burning ruins and lets their fire spread to a neighbour (phase 43, FireManagerProcessBurningBuildings).
 * A ruin is cleared when its timer reaches 33. Plague ruins do not spread. The fire spreads to the neighbour in the
 * spread direction, or else to the next neighbour clockwise and counter-clockwise, on the spread schedule.
 * @param {Object} state city state with buildings, grids, climate, rng, highestBuildingId and burning
 * @returns {void}
 */
export function updateBurningRuins(state) {
  const hooks = state.fireHooks || {};
  const burning = state.burning || (state.burning = { list: [], count: 0, total: 0, scratch: 0 });
  burning.scratch = 0;
  burning.count = 0;
  burning.total = 0;
  let routing = false;
  for (let id = 1; id <= highestBuildingIdOf(state); id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.buildingType !== BuildingType.BurningRuin) continue;
    if (b.ruinTimer < 0) b.ruinTimer = 0;
    const timer = (b.ruinTimer + 1) & 65535;
    b.ruinTimer = int16(timer);
    if (int16(timer) >= RUIN_TIMER_END) {
      b.state = BuildingState.Rubble;
      undoRecordOf(state).mode = 0;
      clearBuildingRect(state, id, b.x, b.y, b.size, b.size);
      routing = true;
      continue;
    }
    if (b.ruinHasPlague !== 0) continue;
    const slot = burning.count;
    burning.list[slot] = id;
    burning.total += 1;
    burning.count = slot + 1 > BURNING_LIST_MAX ? BURNING_LIST_MAX : slot + 1;
    const period = state.climate === FIRE_CLIMATE ? timer & 3 : timer & 7;
    if (period !== 0) continue;
    const values = state.rng.advance();
    if ((b.spawnWaitRandom & 3) !== (values.seed1 & 3)) continue;
    const direction = state.spreadDirection ?? 0;
    const left = direction - 1 < 0 ? 7 : direction - 1;
    const right = direction + 1 > 7 ? 0 : direction + 1;
    let target = flammableNeighbour(state, b.gridOffset, direction, hooks);
    if (!target) target = flammableNeighbour(state, b.gridOffset, left, hooks);
    if (!target) target = flammableNeighbour(state, b.gridOffset, right, hooks);
    if (target) {
      destroyByFire(state, target, 0);
      destroyLinkedParts(state, target, 1);
      if (hooks.sound) hooks.sound(state, 18);
      routing = true;
    }
  }
  if (routing && hooks.refreshRouting) hooks.refreshRouting(state);
}

/** The monument types that a fire does not spread to (native BuildingIsNotMonument; the large obelisk is not listed). */
const MONUMENT_TYPES = new Set([BuildingType.Pyramid, BuildingType.SmallObelisk, BuildingType.Sphinx,
  BuildingType.SunTemple, BuildingType.PyramidEntryTile, BuildingType.MortuaryTemple, BuildingType.Causeway,
  BuildingType.ValleyTemple, BuildingType.Mausoleum, BuildingType.AlexandriaLibrary, BuildingType.Caesareum,
  BuildingType.Lighthouse, BuildingType.SmallRoyalTomb, BuildingType.AbuSimbel, BuildingType.MediumRoyalTomb,
  BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb]);

/**
 * Whether a building is no monument (native BuildingIsNotMonument).
 * @param {{buildingType: number}} b building record
 * @returns {boolean} true for any building but a monument part
 */
export function buildingIsNotMonument(b) {
  return !MONUMENT_TYPES.has(b.buildingType);
}

/**
 * The building on the neighbouring tile in a direction, when it can burn: it is not fireproof and not a monument.
 * @param {Object} state city state with grids.buildingIds
 * @param {number} grid grid offset of the ruin
 * @param {number} direction neighbour direction 0..7
 * @param {Object} hooks fire hooks; isNotMonument(state, id) replaces buildingIsNotMonument
 * @returns {number} the building id, or 0
 */
function flammableNeighbour(state, grid, direction, hooks) {
  const offset = DIRECTION_DY[direction] * GRID_STRIDE + DIRECTION_DX[direction];
  const id = state.grids.buildingIds[grid + offset];
  if (id === 0) return 0;
  const b = state.buildings[id];
  if (b.isFireProof !== 0) return 0;
  const notMonument = hooks.isNotMonument ? hooks.isNotMonument(state, id) : buildingIsNotMonument(b);
  return notMonument ? id : 0;
}
