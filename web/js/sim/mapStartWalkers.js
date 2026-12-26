/**
 * The walkers a new game from a scenario map starts with (the first final steps of ScenarioInitCustom): the seagulls of
 * the fishing points with the boats and flotsam of the river, a fish at each fishing point, then a herd at each animal
 * point. Each wide point of the map gets a herd of the climate's prey (birds,
 * antelope or ostriches) and each short point a herd of the scenario's predators, with their animals hidden around the point.
 *
 * Original owners: game/walker/RandomDestinationLive.c (FloodSpawnEffectsLive),
 * game/walker/WalkerMoreActions.c (FloodSpawnWalkers), game/military/HerdInitializeLive.c (HerdsInitializeLive), the tables in game/platform/WindowsSimulation.c (herdWideRules, herdShortRules, herdShortOffsets,
 * animalSpots) and game/walker/RecordQueries.c (FormationAllocateGroup).
 */
import { createWalkerRecord, spawnedRecord } from "./walkerSpawn.js";
import { deleteWalker } from "./walkerDelete.js";
import { advanceRandom, createCrtRandom, crtRandomNext } from "./random.js";
import { animalTerrainAllowed, scenarioClimate, predatorVariant } from "./animalTerrain.js";
import { allocateInvasionFormation } from "./military/invasionLaunch.js";
import { ANIMAL_SPOT_OFFSETS, AnimalAction } from "./walkerTypes/herdAnimals.js";
import { WalkerDirection, currentWalkerRecord } from "./walkers.js";
import { setCrossCountry } from "./military/projectiles.js";

/** Cells per grid row (native 228). */
const ROW = 228;
/** Walker type of the fish (native FishWalker). */
const FISH_TYPE = 95;
/** Owner of the fish (native WalkerCreate owner 1). */
const FISH_OWNER = 1;
/** Mask of the first animation frame of a fish (native CrtRandomNext & 31). */
const FISH_FRAME_MASK = 31;
/** Formation layout of every herd rule (native allocationMode 9). */
const HERD_LAYOUT = 9;
/** Owner of the herd animals (native WalkerCreate owner 1). */
const HERD_OWNER = 1;
/** Ticks a new herd waits before its first move (native waitTicks 24). */
const HERD_WAIT_TICKS = 24;
/** Tries to find an allowed tile around the point (native sixteen offsets). */
const SPOT_COUNT = 16;
/** Spread of the first wait of the members (native random1_15Bit % 25). */
const WAIT_SPREAD = 25;
/** Wait multiplier of a predator member (native times four for the short points). */
const PREDATOR_WAIT_FACTOR = 4;

/** Prey herds by climate (native herdWideRules): walker type and members. */
const WIDE_RULES = Object.freeze([
  Object.freeze({ walkerType: 68, memberCount: 7 }),
  Object.freeze({ walkerType: 70, memberCount: 7 }),
  Object.freeze({ walkerType: 69, memberCount: 7 }),
]);
/** Predator herds by variant + 2 * climate (native herdShortRules): walker type and members. */
const SHORT_RULES = Object.freeze([
  Object.freeze({ walkerType: 84, memberCount: 3 }),
  Object.freeze({ walkerType: 102, memberCount: 6 }),
  Object.freeze({ walkerType: 82, memberCount: 1 }),
  Object.freeze({ walkerType: 103, memberCount: 4 }),
  Object.freeze({ walkerType: 83, memberCount: 7 }),
  Object.freeze({ walkerType: 104, memberCount: 2 }),
]);
/** The sixteen member offsets around a predator point (native herdShortOffsets). */
export const SHORT_OFFSETS = Object.freeze([
  [0, 0], [0, -1], [1, 0], [0, 1], [-1, 0], [1, -1], [1, 1], [-1, 1],
  [-1, -1], [1, -1], [1, 1], [-1, 1], [-1, -1], [1, 0], [-1, 0], [0, 0],
]);

/**
 * Creates the members of one herd around its point (native InitializeGroup).
 * @param {Object} state city state with walkers, formations, rng, grids and mapOrigin
 * @param {number} mode 1 for a prey herd (wide point), 0 for predators (short point)
 * @param {{x: number, y: number}} point herd point
 * @param {{walkerType: number, memberCount: number}} rule herd rule
 * @param {number} id formation id of the herd
 * @returns {void}
 */
function initializeGroup(state, mode, point, rule, id) {
  const f = state.formations[id];
  f.destinationX = point.x;
  f.destinationY = point.y;
  f.herdAction = 0;
  f.herdKind = mode + 1;
  f.waitTicks = HERD_WAIT_TICKS;
  f.maximumWalkers = rule.memberCount;
  const offsets = mode ? ANIMAL_SPOT_OFFSETS : SHORT_OFFSETS;
  const origin = state.mapOrigin ?? 0;
  const values = state.rng.values;
  for (let ordinal = 0; ordinal < rule.memberCount; ordinal += 1) {
    advanceRandom(state.rng);
    let n = ordinal;
    for (let attempt = 0; attempt < SPOT_COUNT; attempt += 1) {
      const tile = origin + point.x + offsets[n][0] + ROW * (point.y + offsets[n][1]);
      if (animalTerrainAllowed(state, state.grids.terrain[tile], mode)) break;
      n += 1;
      if (n >= SPOT_COUNT) n = 0;
    }
    // The native creates the member even after all sixteen terrain tests fail.
    advanceRandom(state.rng);
    const walkerId = createWalkerRecord(state, {
      owner: HERD_OWNER, type: rule.walkerType, x: point.x + offsets[n][0], y: point.y + offsets[n][1],
      direction: values.seed1 & 7, maxRoamLength: 0,
    });
    // The native loop does not test the new id: with a full walker table it writes the unused record zero.
    const w = spawnedRecord(state, walkerId);
    advanceRandom(state.rng);
    w.actionState = AnimalAction.hidden;
    w.formationIndex = id;
    w.waitTicks = (values.random1_15Bit % WAIT_SPREAD) * (mode ? 1 : PREDATOR_WAIT_FACTOR);
    w.indexInFormation = ordinal;
  }
}

/** Walker types of the birds over a fishing point and of the boats and flotsam of the river (native Seagulls, Flotsam). */
const SEAGULLS_TYPE = 65;
const FLOTSAM_TYPE = 37;
/** Cargo and first wait of each of the twenty river walkers (native variants and ticks of FloodSpawnEffectsLive). */
const FLOTSAM_CARGO = Object.freeze([3, 1, 3, 2, 1, 3, 2, 3, 2, 1, 3, 3, 2, 3, 3, 3, 1, 2, 0, 1]);
const FLOTSAM_WAIT_TICKS = Object.freeze([
  10, 50, 100, 130, 200, 250, 400, 430, 500, 600, 70, 750, 820, 830, 900, 980, 1010, 1030, 1200, 1300,
]);
/** First action of a river walker (native value 8, the waiting action of WalkerRiverBoatActionLive). */
const FLOTSAM_WAITING = 8;
/** Pixels per tile of the cross-country target. */
const PIXELS_PER_TILE = 15;
/** Mask of the first tile progress of the seagulls. */
const SEAGULLS_PROGRESS_MASK = 7;

/**
 * Replaces the boats and pieces of flotsam of the river with the twenty new ones that wait at the river entry (the river
 * half of the native FloodSpawnEffectsLive).
 * @param {Object} state city state with walkers
 * @param {number} x column of the river entry
 * @param {number} y row of the river entry
 * @returns {void}
 */
export function releaseRiverBoats(state, x, y) {
  for (let id = 1; id < state.walkers.length; id += 1) {
    if (state.walkers[id]?.state && state.walkers[id].type === FLOTSAM_TYPE) deleteWalker(state, id);
  }
  FLOTSAM_CARGO.forEach((resourceId, index) => {
    const walkerId = createWalkerRecord(state, { owner: FISH_OWNER, type: FLOTSAM_TYPE, x, y, direction: WalkerDirection.top, maxRoamLength: 0 });
    Object.assign(spawnedRecord(state, walkerId), { actionState: FLOTSAM_WAITING, resourceId, waitTicks: FLOTSAM_WAIT_TICKS[index] });
  });
}

/**
 * Creates the seagulls of the fishing points and, on a map whose river carries traffic, the twenty boats and pieces of
 * flotsam at the river entry (native FloodSpawnEffectsLive, called by ScenarioInitCustom after the map is loaded, so after
 * the fish and the herds of the map loader; mapStart.js keeps that order). The river walkers
 * need all four river coordinates. The cross-country setup goes to the current walker, not to the new seagulls, as in the
 * native code: no walker runs at a map start, so that is the unused record 0, or the record one past the table (the start
 * of the route table, walkers.js currentWalkerRecord) once a walker cycle ran in this session.
 * @param {Object} state city state with fishingPoints, walkers, rng, crtRandom and city (riverEntryX/Y, riverExitX/Y)
 * @param {boolean} riverTraffic the river flag of the scenario (native scenarioFlag)
 * @returns {void}
 */
export function spawnRiverEffects(state, riverTraffic) {
  if (!state.rng) return;
  for (const point of state.fishingPoints ?? []) {
    if (!(point.x > 0)) continue;
    advanceRandom(state.rng);
    const walkerId = createWalkerRecord(state, {
      owner: FISH_OWNER, type: SEAGULLS_TYPE, x: point.x, y: point.y, direction: WalkerDirection.top, maxRoamLength: 0,
    });
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    const frame = crtRandomNext(state.crtRandom) & FISH_FRAME_MASK;
    const progress = crtRandomNext(state.crtRandom) & SEAGULLS_PROGRESS_MASK;
    Object.assign(spawnedRecord(state, walkerId), { animationFrame: frame, progressOnTile: progress });
    const current = currentWalkerRecord(state);
    if (current) {
      setCrossCountry(current, current.crossCountryX, current.crossCountryY,
        current.destinationX * PIXELS_PER_TILE, current.destinationY * PIXELS_PER_TILE, false);
    }
  }
  const { riverEntryX = -1, riverEntryY = -1, riverExitX = -1, riverExitY = -1 } = state.city ?? {};
  if (!riverTraffic || [riverEntryX, riverEntryY, riverExitX, riverExitY].includes(-1)) return;
  releaseRiverBoats(state, riverEntryX, riverEntryY);
}

/**
 * Creates the fish of the fishing points (native FloodSpawnWalkers): each point whose column is above zero advances the
 * game random generator and gets a fish facing up, whose first animation frame comes from the C runtime generator.
 * @param {Object} state city state with fishingPoints, walkers, rng and crtRandom
 * @returns {void}
 */
export function spawnFishingPointFish(state) {
  if (!state.rng) return;
  for (const point of state.fishingPoints ?? []) {
    if (!(point.x > 0)) continue;
    advanceRandom(state.rng);
    const walkerId = createWalkerRecord(state, {
      owner: FISH_OWNER, type: FISH_TYPE, x: point.x, y: point.y, direction: WalkerDirection.top, maxRoamLength: 0,
    });
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    const frame = crtRandomNext(state.crtRandom) & FISH_FRAME_MASK;
    spawnedRecord(state, walkerId).animationFrame = frame;
  }
}

/**
 * Starts the herds of a new game from a scenario map (native HerdsInitializeLive): the predators at the four short entry
 * points, then the prey at the four wide ones; a point whose column is not above zero has no herd.
 * @param {Object} state city state with scenarioMetadata, scenarioEntries, walkers, formations, rng and grids
 * @returns {void}
 */
export function initializeHerds(state) {
  const entries = state.scenarioEntries;
  if (!entries || !state.rng || !state.grids?.terrain) return;
  const climate = scenarioClimate(state);
  const rules = [SHORT_RULES[predatorVariant(state) + climate * 2], WIDE_RULES[climate]];
  for (let mode = 0; mode < 2; mode += 1) {
    const rule = rules[mode];
    if (!rule) continue;
    const xs = mode ? entries.secondaryX : entries.primaryX;
    const ys = mode ? entries.secondaryY : entries.primaryY;
    for (let i = 0; i < 4; i += 1) {
      const point = { x: xs[i], y: ys[i] };
      if (!(point.x > 0)) continue;
      const id = allocateInvasionFormation(state, rule.walkerType, HERD_LAYOUT, WalkerDirection.top, point.x, point.y);
      if (id > 0) initializeGroup(state, mode, point, rule, id);
    }
  }
}
