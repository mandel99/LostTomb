/**
 * Herd formations of the army tick: the herds of ostriches, antelope and birds spawn their animals near the herd point,
 * pick a new roaming spot now and then and send the animals there.
 *
 * Original owners: game/military/ArmyUpdate.c (FormationHerdUpdate, UpdateHerd, FindSpawnTile, SpawnAnimal, RoamTarget,
 * MoveHerd), game/map/AnimalRouting.c (MapFindReachableAnimalTile), game/military/LegionOrders.c
 * (FormationEnemyMoveTo), game/walker/RecordQueries.c (HerdAnimalsCountActionForBuilding),
 * game/platform/WindowsSimulationFormationData.c (armyHerdRules).
 *
 * The predator herds (herd kind 1, native UpdateVariantHerd) spawn the crocodile, hippo, hyena, asp, lion or scorpion of the
 * scenario row. The C random generator of the roaming radius is the city generator (as in gods.js crtRandom).
 */
import { createWalkerRecord } from "./walkerSpawn.js";
import { gridOffsetOf } from "./migration.js";
import { animalCanTravel, weightedDistancesFrom } from "./routeSearch.js";
import { ensureTileChain } from "./tileChain.js";
import { animalTerrainAllowed, scenarioClimate, predatorRule } from "./animalTerrain.js";
import { crtRandom } from "./gods.js";
import { CROCODILE_TYPE, HIPPO_TYPE } from "./walkerTypes/predators.js";
import { HYENA_TYPE, ASP_TYPE, LION_TYPE, SCORPION_TYPE } from "./walkerTypes/stalkers.js";
import { BuildingType } from "./buildMenu.js";
import { ANIMAL_SPOT_OFFSETS, AnimalAction } from "./walkerTypes/herdAnimals.js";
import { SOLDIER_FORMATION_SPOTS } from "./military/soldierTables.js";
import { generalDirection } from "./walkers.js";

/** Cells per grid row (native 228). */
const ROW = 228;
/** Formation records 1 to 49 are scanned (native LastFormation). */
const LAST_FORMATION = 49;
/** Formation state of a record in use. */
const FORMATION_IN_USE = 1;
/** Herd rules by scenario climate (native armyHerdRules, first three rows): walker type, members, delays and radius. */
const HERD_RULES = Object.freeze([
  Object.freeze({ walkerType: 68, maximumWalkers: 7, spawnDelay: 4, moveDelay: 8, moveRadius: 5 }),
  Object.freeze({ walkerType: 70, maximumWalkers: 7, spawnDelay: 4, moveDelay: 8, moveRadius: 10 }),
  Object.freeze({ walkerType: 69, maximumWalkers: 7, spawnDelay: 4, moveDelay: 8, moveRadius: 8 }),
]);
/** Walker action the herd gives its animals when it moves (native ActionHerdMove, the idle action). */
const HERD_MOVE_ACTION = AnimalAction.idle;
/** Action of a hunted herd (native HerdActionHunted, the second fleeing action). */
const HERD_HUNTED = AnimalAction.fleeingAlt;
/** Walker action of a freshly spawned animal (native ActionHerdSpawned, hidden). */
const HERD_SPAWNED = AnimalAction.hidden;
/** Ticks a spawned animal waits hidden. */
const SPAWN_WAIT_TICKS = 10;
/** Motion actions the move does not disturb (fighting, dying, killed, alert, fleeing). */
const UNDISTURBED = new Set([5, 4, AnimalAction.killed, AnimalAction.alert, AnimalAction.fleeing, AnimalAction.fleeingAlt]);
/** Rings searched around the target of a move (native EnemyMoveRings). */
const MOVE_RINGS = 10;
/** Step limit of the distance fill of a move (native RouteLandTileLimit). */
const MOVE_FILL_LIMIT = 600;
/** Terrain flags of a tile a herd cannot stand on (water, elevation, rubble). */
const MOVE_BLOCKED = 4 | 512 | 4096;
/** Terrain flag of the outside of the map. */
const OUTSIDE_MAP = 524288;
/** Walker types of the herd animals (native WalkerTypeIsHerdAnimal: birds to antelope). */
const FIRST_HERD_TYPE = 68;
const LAST_HERD_TYPE = 70;
/** Walker state of an unused record. */
const WALKER_UNUSED = 0;

/**
 * Counts the animals of a herd that have a given action (native HerdAnimalsCountActionForBuilding).
 * @param {Object[]} walkers walker records
 * @param {number} herdId formation id of the herd
 * @param {number} action action state to count
 * @returns {number} number of animals of the herd with the action
 */
function countAction(walkers, herdId, action) {
  let count = 0;
  for (let id = 1; id < walkers.length; id += 1) {
    const w = walkers[id];
    if (w && w.state !== WALKER_UNUSED && w.type >= FIRST_HERD_TYPE && w.type <= LAST_HERD_TYPE
      && w.formationIndex === herdId && w.actionState === action) count += 1;
  }
  return count;
}

/**
 * Finds a free spawn tile of a herd (native FindSpawnTile): sixteen tiles around the herd point from a random start.
 * @param {Object} state city state with grids and rng
 * @param {Object} f herd formation record
 * @param {number} mode terrain mode (1 for the herd animals)
 * @returns {{status: number, index: number}} status 1 with the offset index, 0 when only the last tile re-check passed, -1 to leave
 */
function findSpawnTile(state, f, mode) {
  const grids = state.grids;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  let i = state.rng.values.seed1 & 15;
  let n = 0;
  let tile = 0;
  for (; n < 16; n += 1) {
    tile = gridOffsetOf(f.homeX + ANIMAL_SPOT_OFFSETS[i][0], f.homeY + ANIMAL_SPOT_OFFSETS[i][1], origin);
    if (animalTerrainAllowed(state, grids.terrain[tile], mode) && (grids.buildingIds?.[tile] ?? 0) === 0) break;
    i += 1;
    if (i > 15) i = 0;
  }
  if (n === 16 && (grids.buildingIds?.[tile] ?? 0) !== 0) return { status: -1, index: i };
  if (!animalTerrainAllowed(state, grids.terrain[tile], mode)) return { status: -1, index: i };
  return { status: n === 16 ? 0 : 1, index: i };
}

/**
 * Creates an animal of a herd (native SpawnAnimal): it starts hidden and waits ten ticks.
 * @param {Object} state city state
 * @param {Object} f herd formation record
 * @param {number} id formation id
 * @param {number} x column
 * @param {number} y row
 * @param {number} direction facing
 * @returns {void}
 */
function spawnAnimal(state, f, id, x, y, direction) {
  const walkerId = createWalkerRecord(state, { type: f.walkerType, x, y, direction, owner: f.walkerType & 255, maxRoamLength: 0 });
  const w = state.walkers[walkerId];
  if (!w) return;
  w.actionState = HERD_SPAWNED;
  w.formationIndex = id;
  w.waitTicks = SPAWN_WAIT_TICKS;
}

/**
 * Finds a reachable tile near a point, searching square rings outward (native MapFindReachableAnimalTile).
 * @param {Object} state city state with grids and map size
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {number} radius first ring radius
 * @param {number} mode terrain mode (1 for the herd animals)
 * @returns {{x: number, y: number} | null} the tile, or null when none is found
 */
function findReachableTile(state, x, y, radius, mode) {
  const grids = state.grids;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  const width = state.mapWidth ?? ROW;
  const height = state.mapHeight ?? ROW;
  const from = gridOffsetOf(x, y, origin);
  const blocked = state.desirabilityGrid;
  let tx = x - radius;
  let ty = y - radius;
  let side = radius * 2 + 1;
  const candidate = () => {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height) return false;
    const tile = gridOffsetOf(tx, ty, origin);
    return (blocked?.[tile] ?? 0) === 0 && (grids.terrain[tile] & OUTSIDE_MAP) === 0
      && animalTerrainAllowed(state, grids.terrain[tile], mode) && animalCanTravel(grids, from, tile, state);
  };
  for (let ring = 0; ring < ROW; ring += 1) {
    for (let i = 0; i < side; i += 1) { if (candidate()) return { x: tx, y: ty }; tx += 1; }
    tx -= 1;
    for (let i = 0; i < side; i += 1) { if (candidate()) return { x: tx, y: ty }; ty += 1; }
    ty -= 1;
    for (let i = 0; i < side; i += 1) { if (candidate()) return { x: tx, y: ty }; tx -= 1; }
    tx += 1;
    for (let i = 0; i < side; i += 1) { if (candidate()) return { x: tx, y: ty }; ty -= 1; }
    ty += 1;
    if (radius === 0) return null;
    side -= 2;
    tx += 1;
    ty += 1;
    radius -= 1;
  }
  return null;
}

/**
 * Picks the roaming target of a herd (native RoamTarget): now and then the herd point, else a reachable tile around the
 * current destination.
 * @param {Object} state city state with rng
 * @param {Object} f herd formation record
 * @param {number} radius search radius
 * @param {number} mode terrain mode (1 for the herd animals, 0 for the predators)
 * @returns {{x: number, y: number} | null} the target, or null when none is found
 */
function roamTarget(state, f, radius, mode) {
  if (f.destinationX !== f.homeX || f.destinationY !== f.homeY) {
    state.rng.advance();
    if ((state.rng.values.seed1 & 7) === 0) return { x: f.homeX, y: f.homeY };
  }
  return findReachableTile(state, f.destinationX, f.destinationY, radius, mode);
}

/**
 * Moves the whole herd to the free spot nearest to a tile (native FormationEnemyMoveTo): a distance fill from the tile and
 * square rings outward until every member spot of the herd layout lies on dry, reached, unoccupied ground.
 * @param {Object} state city state with grids
 * @param {Object} f herd formation record
 * @param {number} id formation id
 * @param {number} x target column
 * @param {number} y target row
 * @returns {{x: number, y: number} | null} the spot found, or null
 */
export function enemyMoveTo(state, f, id, x, y) {
  const grids = state.grids;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  const base = f.layout * 16;
  const first = SOLDIER_FORMATION_SPOTS[base][0] + SOLDIER_FORMATION_SPOTS[base][1] * ROW;
  const offsets = [0];
  for (let i = 1; i < f.memberCount; i += 1) {
    offsets.push(SOLDIER_FORMATION_SPOTS[base + i][0] + SOLDIER_FORMATION_SPOTS[base + i][1] * ROW - first);
  }
  const distances = weightedDistancesFrom(grids, gridOffsetOf(x, y, origin), MOVE_FILL_LIMIT, state);
  if (!distances) return null;
  const heads = ensureTileChain(state)?.gridHeads;
  const width = state.mapWidth ?? ROW;
  const height = state.mapHeight ?? ROW;
  for (let ring = 0; ring <= MOVE_RINGS; ring += 1) {
    const xMin = Math.max(0, x - ring);
    const yMin = Math.max(0, y - ring);
    const xMax = Math.min(width - 1, x + ring);
    const yMax = Math.min(height - 1, y + ring);
    for (let yy = yMin; yy <= yMax; yy += 1) {
      for (let xx = xMin; xx <= xMax; xx += 1) {
        let k = 0;
        for (; k < f.memberCount; k += 1) {
          const grid = gridOffsetOf(xx, yy, origin) + offsets[k];
          if ((grids.terrain[grid] & MOVE_BLOCKED) !== 0 || distances[grid] <= 0) break;
          const walkerId = heads ? heads[grid] : 0;
          if (walkerId !== 0 && state.walkers[walkerId].formationIndex !== id) break;
        }
        if (k >= f.memberCount) return { x: xx, y: yy };
      }
    }
  }
  return null;
}

/**
 * Whether the Osiris temple complex with its second upgrade halves the spawn delay (native fastSpawn).
 * @param {Object} state city state
 * @returns {boolean} true when the herds spawn twice as fast
 */
function fastSpawn(state) {
  const city = state.city;
  if (!city?.templeComplexPlaced) return false;
  const building = state.buildings?.[city.templeComplexBuildingId];
  if (!building) return false;
  const osiris = building.buildingType === BuildingType.TempleOsiris || building.buildingType === BuildingType.TempleComplexOsiris;
  const upgrade = building.templeUpgrade ?? 0;
  return osiris && (upgrade === 3 || upgrade === 2);
}

/**
 * Runs the update of one wide herd (native UpdateHerd).
 * @param {Object} state city state
 * @param {Object} f herd formation record
 * @param {number} id formation id
 * @param {{walkerType: number, maximumWalkers: number, spawnDelay: number, moveDelay: number, moveRadius: number}} rule herd rule
 * @param {boolean} fast whether the spawn delay is halved
 * @returns {void}
 */
function updateHerd(state, f, id, rule, fast) {
  const walkers = state.walkers;
  f.walkerType = rule.walkerType;
  f.maximumWalkers = rule.maximumWalkers;
  f.herdAction = countAction(walkers, id, HERD_HUNTED) !== 0 ? HERD_HUNTED : 0;
  if (f.memberCount < f.maximumWalkers) {
    const delay = fast ? Math.trunc(rule.spawnDelay / 2) : rule.spawnDelay;
    f.herdSpawnTicks = (f.herdSpawnTicks + 1) & 255;
    if (delay < f.herdSpawnTicks) {
      f.herdSpawnTicks = 0;
      state.rng.advance();
      const found = findSpawnTile(state, f, 1);
      if (found.status < 0) return;
      if (found.status > 0) {
        spawnAnimal(state, f, id, ANIMAL_SPOT_OFFSETS[found.index][0] + f.homeX, ANIMAL_SPOT_OFFSETS[found.index][1] + f.homeY, 0);
      }
    }
  }
  f.herdMoveTicks += 1;
  if (f.herdMoveTicks <= rule.moveDelay || countAction(walkers, id, AnimalAction.alert) !== 0
    || countAction(walkers, id, AnimalAction.fleeing) !== 0 || f.herdAction === HERD_HUNTED) return;
  f.herdMoveTicks = 0;
  f.herdMoveDirection = 0;
  let radius = rule.moveRadius >> 1;
  if (radius !== 0) {
    state.rng.advance();
    radius += (state.rng.values.seed1 & 32767) % radius;
  }
  state.rng.advance();
  f.herdMoveDirection = state.rng.values.random1_15Bit & 7;
  const target = roamTarget(state, f, radius, 1);
  if (!target) return;
  const spot = enemyMoveTo(state, f, id, target.x, target.y);
  if (!spot) return;
  f.destinationX = spot.x;
  f.destinationY = spot.y;
  for (let n = 0; n < 16; n += 1) {
    const walkerId = f.memberIds[n];
    if (walkerId <= 0) continue;
    const w = walkers[walkerId];
    if (UNDISTURBED.has(w.actionState)) continue;
    w.actionState = HERD_MOVE_ACTION;
    w.waitTicks = 0;
  }
}

/** Predator types whose walker action is ported (all six of the scenario rows). */
const PORTED_PREDATORS = new Set([CROCODILE_TYPE, HIPPO_TYPE, HYENA_TYPE, ASP_TYPE, LION_TYPE, SCORPION_TYPE]);
/** The sixteen offsets around a short-range herd point (native herdShortOffsets, used to place a predator). */
const SHORT_OFFSETS = Object.freeze([
  [0, 0], [0, -1], [1, 0], [0, 1], [-1, 0], [1, -1], [1, 1], [-1, 1],
  [-1, -1], [1, -1], [1, 1], [-1, 1], [-1, -1], [1, 0], [-1, 0], [0, 0],
]);

/**
 * Runs the update of one predator herd (native UpdateVariantHerd): it fills the herd one animal at a time and roams by the
 * rule of the scenario variant.
 * @param {Object} state city state
 * @param {Object} f herd formation record
 * @param {number} id formation id
 * @param {Object} rule predator rule of the scenario (animalTerrain predatorRule)
 * @returns {void}
 */
function updateVariantHerd(state, f, id, rule) {
  f.walkerType = rule.walkerType;
  f.maximumWalkers = rule.maximumWalkers;
  if (f.memberCount < f.maximumWalkers && (rule.noRespawn === 0 || f.memberCount !== 0)) {
    f.herdSpawnTicks = (f.herdSpawnTicks + 1) & 255;
    if (rule.spawnDelay >= f.herdSpawnTicks) return;
    f.herdSpawnTicks = 0;
    state.rng.advance();
    const found = findSpawnTile(state, f, 0);
    if (found.status !== 1) return;
    state.rng.advance();
    const direction = state.rng.values.seed1 & 7;
    spawnAnimal(state, f, id, SHORT_OFFSETS[found.index][0] + f.homeX, SHORT_OFFSETS[found.index][1] + f.homeY, direction);
    return;
  }
  f.herdMoveTicks += 1;
  if (rule.moveDelay >= f.herdMoveTicks) return;
  f.herdMoveTicks = 0;
  f.herdMoveDirection = 0;
  let radius = rule.moveRadius >> 1;
  if (radius !== 0) radius += crtRandom(state) % radius;
  const target = roamTarget(state, f, radius, 0);
  if (!target) return;
  const spot = enemyMoveTo(state, f, id, target.x, target.y);
  if (!spot) return;
  f.destinationX = spot.x;
  f.destinationY = spot.y;
}

/**
 * Runs the herd part of the army tick (native FormationHerdUpdate) for the wide herds and the predator herds. The rule is picked by the scenario
 * climate (native difficulty byte).
 * @param {Object} state city state with formations, walkers, grids, rng and scenarioMetadata
 * @returns {void}
 */
export function updateHerds(state) {
  const formations = state.formations;
  if (!formations?.length || !state.walkers || !state.grids?.terrain || !state.rng) return;
  const rule = HERD_RULES[scenarioClimate(state)];
  const predator = predatorRule(state);
  if (!rule) return;
  const fast = fastSpawn(state);
  for (let id = 1; id <= LAST_FORMATION && id < formations.length; id += 1) {
    const f = formations[id];
    if (!f || f.state !== FORMATION_IN_USE || f.isLegion !== 0 || !f.herdKind) continue;
    if (f.herdKind === 1) {
      if (predator && PORTED_PREDATORS.has(predator.walkerType)) updateVariantHerd(state, f, id, predator);
    } else {
      updateHerd(state, f, id, rule, fast);
    }
  }
}

/** Tiles around a construction within which a herd is alerted (native ConstructionAlertFormations distance 6). */
const ALERT_DISTANCE = 6;
/** Alert ticks a construction gives a herd (native alertTicks 50, the waitTicks of the record). */
const ALERT_TICKS = 50;

/**
 * Alerts the herds near a construction (native ConstructionAlertFormations, run by the finish of ConstructionCommit): each
 * herd with members within six tiles by the larger axis distance gets fifty alert ticks and faces away from the tile.
 * @param {Object} state city state with formations
 * @param {number} x column of the construction (map tile)
 * @param {number} y row of the construction (map tile)
 * @returns {void}
 */
export function alertHerdsNear(state, x, y) {
  for (let id = 1; id <= LAST_FORMATION; id += 1) {
    const f = state.formations?.[id];
    if (!f || f.state !== FORMATION_IN_USE || f.isLegion !== 0 || !f.herdKind || !f.memberCount) continue;
    if (Math.max(Math.abs(x - f.x), Math.abs(y - f.y)) > ALERT_DISTANCE) continue;
    f.alertTicks = ALERT_TICKS;
    f.waitTicks = ALERT_TICKS;
    f.herdMoveDirection = generalDirection(x, y, f.x, f.y) & 255;
  }
}
