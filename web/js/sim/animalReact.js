/**
 * The reaction of a herd animal to danger (native WalkerHerdActionLive, game/walker/TargetHerdLive.c): an animal copies the
 * flight of a fleeing neighbour, becomes alert when a hunter or a predator is near, flees from it when it comes closer, and
 * calms down after twenty alert ticks.
 *
 * Original owners: game/walker/TargetHerdLive.c, game/map/TerrainQueries.c (MapRingActorSearch, MapRingActorStateSearch),
 * game/map/AnimalNeighborLive.c (the meeting tile).
 *
 * Every reaction first seeds the C runtime random from the host clock (CrtRandomSeed with the sampled timeGetTime). The
 * host supplies the clock as state.hostClock.milliseconds(); a state without it (tests, headless runs) keeps its seed.
 */
import { gridOffsetOf } from "./migration.js";
import { createCrtRandom, crtRandomSeed } from "./random.js";
import { animalCanTravel } from "./routeSearch.js";
import { ensureTileChain } from "./tileChain.js";
import { animalTerrainAllowed } from "./animalTerrain.js";
import { unitTargetDirection } from "./military/projectiles.js";
import { removeHeldRoute } from "./walkers.js";
import { AnimalAction } from "./walkerTypes/herdAnimals.js";

/** Walker types an animal copies the flight of: antelope, birds, ostrich (native herdApproachKinds). */
const APPROACH_KINDS = Object.freeze([70, 68, 69]);
/** Walker types an animal fears: hunter, crocodile, hyena, hippo (native herdPredatorKinds). */
const PREDATOR_KINDS = Object.freeze([73, 82, 83, 84]);
/** Walker types of the herd animals (birds to antelope) and the states that end the reaction. */
const FIRST_HERD_TYPE = 68;
const LAST_HERD_TYPE = 70;
const DYING = 4;
/** Ticks an alert animal waits before it calms down. */
const ALERT_LIMIT = 20;
/** Cells per grid row. */
const ROW = 228;
/** Mask of the 15-bit and the 2-bit random values the reaction uses. */
const FLEE_SCATTER_MASK = 3;
const FLEE_SCATTER_BASE = 2;
/** Neighbour steps of the meeting tile (native AnimalNeighborLive tables; the x steps run opposite to the grid offsets). */
const MEET_DY = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
const MEET_DX = Object.freeze([0, -1, -1, -1, 0, 1, 1, 1]);
const MEET_OFFSET = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Terrain flag of the outside of the map. */
const OUTSIDE_MAP = 524288;

/**
 * Searches square rings around a tile for a walker of one of the kinds (native MapRingActorSearch and
 * MapRingActorStateSearch with no terrain flag): ring 0 is the tile, each further ring is two tiles wider, and the sides
 * are read top, right, bottom and left. On a tile the kinds are tried in order, each along the tile chain.
 * The native action state search steps another variable back after the right side, so its row runs one further down
 * per ring in the map edge test (the tile read stays right); kept.
 * @param {Object} state city state with walkers, grids and map size
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {readonly number[]} kinds walker types to find
 * @param {number} rings number of rings after the first
 * @param {number} excluded walker id never returned
 * @param {number} [action] when given, the walker must have this action state
 * @returns {number} the walker id found, or 0
 */
function ringSearch(state, x, y, kinds, rings, excluded, action) {
  const chain = ensureTileChain(state);
  if (!chain) return 0;
  const width = state.mapWidth ?? ROW;
  const height = state.mapHeight ?? ROW;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  let tx = x;
  let ty = y;
  let tile = gridOffsetOf(x, y, origin);
  let length = 1;
  let remaining = rings;
  const test = () => {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height) return 0;
    for (const kind of kinds) {
      let actor = chain.gridHeads[tile];
      while (actor !== 0) {
        const w = chain.walkers[actor];
        if (w.type === kind && actor !== excluded && (action === undefined || w.actionState === action)) return actor;
        actor = w.nextWalkerIdOnSameTile;
      }
    }
    return 0;
  };
  for (let ring = 0; ring < ROW; ring += 1) {
    let found;
    for (let i = 0; i < length; i += 1) { if ((found = test())) return found; tile += 1; tx += 1; }
    tile -= 1; tx -= 1;
    for (let i = 0; i < length; i += 1) { if ((found = test())) return found; tile += ROW; ty += 1; }
    tile -= ROW;
    if (action === undefined) ty -= 1;
    for (let i = 0; i < length; i += 1) { if ((found = test())) return found; tile -= 1; tx -= 1; }
    tile += 1; tx += 1;
    for (let i = 0; i < length; i += 1) { if ((found = test())) return found; tile -= ROW; ty -= 1; }
    tile += ROW; ty += 1;
    if (remaining === 0) return 0;
    length += 2;
    tile -= ROW + 1;
    tx -= 1;
    ty -= 1;
    remaining -= 1;
  }
  return 0;
}

/**
 * Finds the tile an animal steps to away from a predator (native MapAnimalNeighborLive): the first of the eight neighbours,
 * from the facing of the predator, that is free of blocking, inside the map, allowed for prey and reachable.
 * @param {Object} state city state with grids and desirabilityGrid
 * @param {number} x animal column
 * @param {number} y animal row
 * @param {number} fromX predator column
 * @param {number} fromY predator row
 * @returns {{x: number, y: number} | null} the tile, or null
 */
function meetingTile(state, x, y, fromX, fromY) {
  const grids = state.grids;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  const result = unitTargetDirection(fromX, fromY, x, y);
  if (result.status !== 0) return null;
  let dir = result.direction;
  const end = (dir + 7) & 7;
  const base = gridOffsetOf(x, y, origin);
  while (dir !== end) {
    const cell = base + MEET_OFFSET[dir];
    if (!(state.desirabilityGrid?.[cell] ?? 0)) {
      const terrain = grids.terrain[cell];
      if (!(terrain & OUTSIDE_MAP) && animalTerrainAllowed(state, terrain, 1)) {
        const out = { x: x + MEET_DX[dir], y: y + MEET_DY[dir] };
        if (animalCanTravel(grids, base, gridOffsetOf(out.x, out.y, origin), state)) return out;
      }
    }
    dir = (dir + 1) & 7;
  }
  return null;
}

/**
 * Runs the reaction of one herd animal (native WalkerHerdActionLive).
 * @param {Object} state city state with walkers, grids, rng and map size
 * @param {Object} w herd animal walker record, updated in place
 * @returns {boolean} true when the animal changed its state or is fleeing
 */
export function reactHerdAnimal(state, w) {
  if (w.type < FIRST_HERD_TYPE || w.type > LAST_HERD_TYPE || !w.state
    || w.actionState === AnimalAction.killed || w.actionState === DYING) return false;
  if (w.actionState === AnimalAction.fleeing || w.actionState === AnimalAction.fleeingAlt) return true;
  if (state.hostClock) crtRandomSeed(state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0), state.hostClock.milliseconds());
  const rng = state.rng;
  const other = ringSearch(state, w.x, w.y, APPROACH_KINDS, 1, w.id, AnimalAction.fleeing);
  if (other) {
    removeHeldRoute(w);
    if (w.actionState !== AnimalAction.alert && w.actionState !== AnimalAction.alertAlt) {
      w.actionState = AnimalAction.alertAlt;
      w.alertTicks = 0;
      return true;
    }
    w.actionState = AnimalAction.fleeing;
    const target = state.walkers[other];
    rng.advance();
    w.destinationX = target.destinationX + (rng.values.seed1 & FLEE_SCATTER_MASK) - FLEE_SCATTER_BASE;
    rng.advance();
    w.destinationY = target.destinationY + (rng.values.seed1 & FLEE_SCATTER_MASK) - FLEE_SCATTER_BASE;
    return true;
  }
  if (w.actionState !== AnimalAction.alert) {
    if (ringSearch(state, w.x, w.y, APPROACH_KINDS, 3, w.id, AnimalAction.alert)) {
      w.actionState = AnimalAction.alertAlt;
      w.alertTicks = 0;
      return true;
    }
    if (ringSearch(state, w.x, w.y, PREDATOR_KINDS, 6, w.id)) {
      w.actionState = AnimalAction.alert;
      w.alertTicks = 0;
      return true;
    }
    return false;
  }
  const danger = ringSearch(state, w.x, w.y, PREDATOR_KINDS, 2, w.id);
  if (danger) {
    rng.advance();
    const spot = (rng.values.seed1 & FLEE_SCATTER_MASK) === 0
      ? meetingTile(state, w.x, w.y, state.walkers[danger].x, state.walkers[danger].y) : null;
    if (spot) {
      w.destinationX = spot.x;
      w.destinationY = spot.y;
      w.actionState = AnimalAction.fleeing;
      return true;
    }
  }
  if (w.actionState === AnimalAction.alert || w.actionState === AnimalAction.alertAlt) {
    w.alertTicks = (w.alertTicks + 1) & 255;
    if (w.alertTicks > ALERT_LIMIT) {
      removeHeldRoute(w);
      w.actionState = AnimalAction.idle;
    }
  }
  return false;
}
