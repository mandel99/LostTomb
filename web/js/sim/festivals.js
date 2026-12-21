/**
 * Festival planning and celebrants: the festival square requirement, the god, size and hold choices of the
 * festival window, and the celebrant priests that dance in the city after a festival.
 * Original owners: game/ui/WindowStateActions.c (FestivalSelectGod, FestivalSelectSize, FestivalHoldAction),
 * game/platform/WindowsAdvisors.c (ReligionFestivalAction guard), game/religion/GodDispatch.c
 * (UniqueBuildingSpawnCelebrants, UniqueBuildingSpawnCelebrant) and the celebrant tables of
 * game/platform/WindowsSimulation.c.
 *
 * Inputs: state.city (treasury, festival* fields, specialExpensesCurrentYear, resourcesStored), state.buildings,
 * state.grids and state.mapOrigin for road access, state.godConfig.godStatus, state.rng (unused here).
 * Output: state.festival {x, y} (the festival square, -1 when none) read by the festival priest walkers.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { setTreasury } from "./finance.js";
import { followLink } from "./fire.js";
import { createWalkerRecord, findRoadAccess } from "./walkerSpawn.js";
import { FESTIVAL_PRIEST_TYPE, FestivalPriestAction } from "./walkerTypes/hunters.js";
import { Festival, GOD_COUNT } from "./gods.js";

/** Treasury at or below this value blocks festivals (native treasury check of the festival window). */
export const FESTIVAL_DEBT_LIMIT = -5000;
/** Festival months by size: small 2, large 3, grand 4 (native FestivalHoldAction). */
const FESTIVAL_MONTHS = Object.freeze({ [Festival.common]: 2, [Festival.lavish]: 3, [Festival.grand]: 4 });
/** Wait months set when the first or second festival wait starts (native FestivalHoldAction). */
const FESTIVAL_WAIT = 12;
/** Beer resource withdrawn by the grand festival (CultureMetrics.c CultureBeerResource). */
const BEER_RESOURCE = 15;
/** Percent of the celebrants per building group (native festivalPercent table). */
const CELEBRANT_PERCENT = Object.freeze([15, 20, 30, 35]);
/** Building types per celebrant group (native festivalTypes table). */
const CELEBRANT_TYPES = Object.freeze([
  Object.freeze([51, 53]),
  Object.freeze([24, 25, 26, 27, 28, 29]),
  Object.freeze([60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71]),
  Object.freeze([31, 30, 33, 32, 36, 34, 33]),
]);
const CELEBRANT_GROUPS = CELEBRANT_PERCENT.length;
/** Walker roam length of a celebrant (the festival priest walker uses the same long roam). */
const CELEBRANT_ROAM = 384;
const NO_SQUARE = Object.freeze({ x: -1, y: -1 });

/**
 * Finds the festival square: the first festival square building in use, as {x, y}.
 * @param {{buildings: Array<Object>}} state city state with building records by id
 * @returns {{x: number, y: number} | null} the square's tile, or null when none is built
 */
export function festivalSquareOf(state) {
  for (const b of state.buildings ?? []) {
    if (b && b.state === BuildingState.InUse && b.buildingType === BuildingType.FestivalSquare) return { x: b.x, y: b.y };
  }
  return null;
}

/**
 * Keeps state.festival in step with the built festival square (-1 when there is none).
 * @param {Object} state city state with buildings
 * @returns {{x: number, y: number}} the festival square tile or {-1, -1}
 */
export function syncFestivalSquare(state) {
  state.festival = festivalSquareOf(state) ?? { ...NO_SQUARE };
  return state.festival;
}

/**
 * Whether a festival may be planned now (native ReligionFestivalAction guard): no festival is running, the
 * treasury is above the debt limit and a festival square stands.
 * @param {Object} state city state
 * @returns {{ok: boolean, reason: string}} the answer; reason is "busy", "debt", "square" or "" when ok
 */
export function canPlanFestival(state) {
  const city = state.city;
  if ((city.festivalSize ?? 0) !== Festival.none) return { ok: false, reason: "busy" };
  if (city.treasury <= FESTIVAL_DEBT_LIMIT) return { ok: false, reason: "debt" };
  if (!festivalSquareOf(state)) return { ok: false, reason: "square" };
  return { ok: true, reason: "" };
}

/**
 * Chooses the festival god (native FestivalSelectGod). A disabled god is ignored.
 * @param {Object} state city state with godConfig.godStatus
 * @param {number} god god id (0..4)
 * @returns {boolean} true when the choice was stored
 */
export function selectFestivalGod(state, god) {
  if (!Number.isInteger(god) || god < 0 || god >= GOD_COUNT) return false;
  if (!state.godConfig?.godStatus?.[god]) return false;
  state.city.festivalGodChoice = god;
  return true;
}

/**
 * Chooses the festival size (native FestivalSelectSize). Needs the treasury above the debt limit, a built
 * festival square, and the grand festival only while its beer is stored.
 * @param {Object} state city state
 * @param {number} size festival size (Festival.common, lavish or grand)
 * @returns {boolean} true when the choice was stored
 */
export function selectFestivalSize(state, size) {
  const city = state.city;
  if (city.treasury <= FESTIVAL_DEBT_LIMIT) return false;
  if (size === Festival.grand && city.festivalGrandUnavailable) return false;
  if (!festivalSquareOf(state)) return false;
  if (!(size in FESTIVAL_MONTHS)) return false;
  city.festivalSizeChoice = size;
  return true;
}

/**
 * Plans and pays for the chosen festival (native FestivalHoldAction). The cost is the small, large or grand
 * price; the grand festival also takes its beer. The first free wait is set to twelve months, or the months left
 * grow by the first wait when both waits are running.
 * @param {Object} state city state
 * @returns {boolean} true when the festival was held
 */
export function holdFestival(state) {
  const city = state.city;
  if (city.treasury <= FESTIVAL_DEBT_LIMIT) return false;
  const size = city.festivalSizeChoice;
  if (!(size in FESTIVAL_MONTHS)) return false;
  city.festivalGod = city.festivalGodChoice;
  city.festivalSize = size;
  city.festivalMonthsLeft = FESTIVAL_MONTHS[size];
  if (city.festivalWaitA === 0) city.festivalWaitA = FESTIVAL_WAIT;
  else if (city.festivalWaitB === 0) city.festivalWaitB = FESTIVAL_WAIT;
  else city.festivalMonthsLeft += city.festivalWaitA;
  const cost = city.festivalCosts[size - 1];
  setTreasury(state, city.treasury - cost);
  city.specialExpensesCurrentYear = (city.specialExpensesCurrentYear ?? 0) + cost;
  if (size === Festival.grand) {
    city.resourcesStored[BEER_RESOURCE] = Math.max(0, city.resourcesStored[BEER_RESOURCE] - city.festivalGrandBeer);
  }
  syncFestivalSquare(state);
  return true;
}

/**
 * Counts the buildings in use of each celebrant group (native FestivalActiveCounts, per type).
 * @param {Array<Object>} buildings building records by id
 * @param {number} type building type
 * @returns {number} the number of buildings of the type in use
 */
function countInUse(buildings, type) {
  let count = 0;
  for (const b of buildings) if (b && b.state === BuildingState.InUse && b.buildingType === type) count += 1;
  return count;
}

/**
 * Creates one celebrant on a building with road access (native UniqueBuildingSpawnCelebrant). The celebrant
 * walks to the festival square from its home building.
 * @param {Object} state city state with grids, walkers and mapOrigin
 * @param {Object} building building record that gets the celebrant
 * @returns {number} the walker id, or 0 when no road or no free walker slot
 */
export function spawnCelebrant(state, building) {
  const road = findRoadAccess(state.grids, building, state.mapOrigin ?? 0);
  if (!road) return 0;
  const walkerId = createWalkerRecord(state, {
    type: FESTIVAL_PRIEST_TYPE, x: road.x, y: road.y, direction: 0, owner: building.player ?? 0,
    maxRoamLength: CELEBRANT_ROAM,
  });
  if (walkerId === 0) return 0;
  const walker = state.walkers[walkerId];
  walker.actionState = FestivalPriestAction.created;
  walker.buildingId = building.id;
  walker.waitTicks = 0;
  building.walkerId = walkerId;
  return walkerId;
}

/**
 * Whether a building in use counts as staffed for the celebrants: it has workers, or a house with population.
 * @param {Array<Object>} buildings building records by id
 * @param {Object} building building record in use
 * @returns {boolean} true when the building (or the first part it links to) is staffed
 */
function isStaffed(buildings, building) {
  const main = buildings[followLink(buildings, building.id)] ?? building;
  if (main.numWorkers === 0 && main.houseSize === 0) return false;
  if (main.houseSize !== 0 && main.housePopulation === 0) return false;
  return true;
}

/**
 * Distributes `total` celebrants over the four building groups and spawns them (native
 * UniqueBuildingSpawnCelebrants). Each group takes its percent of the total; a group short of buildings passes
 * its unused quota on to the next group.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {number} total celebrant count (festival size times ten)
 * @returns {number} the number of celebrants created
 */
export function spawnCelebrants(state, total) {
  const buildings = state.buildings ?? [];
  const quota = [0, 0, 0, 0];
  const pending = [0, 0, 0, 0];
  for (let g = 0; g < CELEBRANT_GROUPS; g += 1) {
    const share = Math.trunc((CELEBRANT_PERCENT[g] * total) / 100);
    quota[g] = g === 0 ? share : quota[g] + share;
    pending[g] = CELEBRANT_TYPES[g].reduce((sum, type) => sum + countInUse(buildings, type), 0);
    if (g !== CELEBRANT_GROUPS - 1) quota[g + 1] = 0;
    if (quota[g] < pending[g]) pending[g] = quota[g];
    else if (pending[g] < quota[g] && g !== CELEBRANT_GROUPS - 1) quota[g + 1] = quota[g] - pending[g];
  }
  let created = 0;
  syncFestivalSquare(state);
  for (let id = 1; id < buildings.length; id += 1) {
    const b = buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if (!isStaffed(buildings, b)) continue;
    let anyPending = false;
    for (let g = 0; g < CELEBRANT_GROUPS; g += 1) {
      if (pending[g] === 0) continue;
      anyPending = true;
      for (const type of CELEBRANT_TYPES[g]) {
        if (b.buildingType !== type) continue;
        pending[g] -= 1;
        if (spawnCelebrant(state, b)) created += 1;
        if (pending[g] === 0) break;
      }
    }
    if (!anyPending) break;
  }
  return created;
}
