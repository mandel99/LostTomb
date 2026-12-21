/**
 * Problem flags of a building (native OverlayUpdateBuildingProblems and its service check, game/rendering/OverlayTiles.c).
 * The problems overlay refreshes the flags of every building it draws; the tooltip of that overlay lists them.
 * The flags are the bits of `problemOverlayFlags`; the first fourteen have a sentence each in text group 66.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { houseEvolveText } from "./houseEvolve.js";
import { BoatType, shipwrightBoatNeeded } from "./shipwrightBoats.js";
import { isFloodplainFarm } from "./farmTypes.js";

/** Bits of the problem flags. */
export const ProblemFlag = Object.freeze({
  Damage: 1, Fire: 2, Plague: 4, Empty: 8, PlagueNear: 16, Disease: 32, Crime: 64, Evolve: 128, NoStock: 256,
  NoWorkers: 512, FewWorkers: 1024, Blocked: 2048, NoLaborer: 4096, Infected: 8192,
});

/** Risk values above this raise the damage, fire, plague and crime flags. */
const RISK_LIMIT = 800;
/** House whose plague distance is below this raises the plague-near flag. */
const PLAGUE_NEAR_LIMIT = 3;
/** Disease states of a house record (houseDiseaseState). */
const DiseaseState = Object.freeze({ Sick: 1, Infected: 2 });
/** Evolve reasons that raise the evolve flag: the first block of reasons and two single ones. */
const EVOLVE_FIRST_BLOCK_LAST = 29;
const EVOLVE_EXTRA_REASONS = Object.freeze([72, 70]);
/** Walker type of a cart pusher and its waiting action state (WalkerTypeIds.h, WalkerActionIds.h). */
const CART_PUSHER_TYPE = 4;
const CART_PUSHER_WAITING = 8;
/** Boat order of a shipwright: the high nibble is the order kind, the low bits the boat type (native 16-bit word). */
const ORDER_KIND_MASK = 61440;
const ORDER_KIND_CITY = 4096;
const ORDER_TYPE_MASK = 4095;
/** Types the service check lists besides the type range from the brewery to the potter. */
const LISTED_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library, BuildingType.Shipwright,
  BuildingType.Jeweler, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch, BuildingType.PapyrusMaker,
  BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.Zoo, BuildingType.ArtisansGuild, BuildingType.LampMaker,
  BuildingType.PaintMaker,
]);
/** Types with a special service (BuildingHasSpecialServiceKind). */
const SPECIAL_SERVICE_TYPES = new Set([
  BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion, BuildingType.VillagePalace,
  BuildingType.TownPalace, BuildingType.TaxCollector, BuildingType.TaxCollectorUp, BuildingType.Courthouse,
  BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);
/** Farm types of the problem checks (BuildingTypeIsFarm: the eight crop farms and the henna farm). */
const FARM_TYPES = new Set([
  BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm,
  BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm, BuildingType.FigFarm, BuildingType.HennaFarm,
]);

/**
 * Whether the worker walker of a building is a cart pusher waiting for a destination (WalkerIsBusyWorker).
 * @param {Object} state city state with walkers
 * @param {Object} building building record
 * @returns {boolean} true while the cart pusher waits with a reason
 */
function walkerIsBusyWorker(state, building) {
  const id = building.walkerId ?? 0;
  if (id === 0) return false;
  const walker = state.walkers?.[id];
  return !!walker && walker.type === CART_PUSHER_TYPE && walker.actionState === CART_PUSHER_WAITING && (walker.waitReason ?? 0) !== 0;
}

/**
 * Service problem check (native ServiceProblem): whether the walker or stock checks mark the building. The flag word
 * gains the no-stock bit in the one case that sets it. The native check hands the building id slot to the shipwright
 * boat search, which overwrites it with the boat type it finds; the slot is kept in `slot.id`.
 * @param {Object} state city state
 * @param {{id: number}} slot building id slot
 * @param {Object} building building record
 * @param {{value: number}} flags problem flags
 * @returns {boolean} true when the building is marked
 */
function serviceProblem(state, slot, building, flags) {
  const type = building.buildingType;
  if (FARM_TYPES.has(type) || (type >= BuildingType.StoneQuarry && type <= BuildingType.ClayPit)) return walkerIsBusyWorker(state, building);
  if (!(type >= BuildingType.Brewery && type <= BuildingType.Potter) && !LISTED_TYPES.has(type)) return false;
  if (SPECIAL_SERVICE_TYPES.has(type)) return false;
  if (walkerIsBusyWorker(state, building)) return true;
  if (building.storedAmount >= 1) return false;
  if (type === BuildingType.Shipwright) {
    const order = (building.boatOrder ?? 0) & 65535;
    if ((order & ORDER_KIND_MASK) === 0) {
      const needed = shipwrightBoatNeeded(state);
      if (needed === null) return false;
      slot.id = needed;
    } else if ((order & ORDER_KIND_MASK) === ORDER_KIND_CITY && (order & ORDER_TYPE_MASK) === BoatType.Fishing) return false;
  }
  flags.value |= ProblemFlag.NoStock;
  return true;
}

/**
 * Context of the house evolve text (native OverlayEvolveText): the house models, the food ids and the luxury kinds.
 * @param {Object} state city state
 * @returns {Object} context for houseEvolveText
 */
function evolveContext(state) {
  return {
    state, models: state.houseModels ?? [], foods: state.foodConfig?.foodResources ?? [],
    luxuryKinds: state.city?.luxuryKindsAvailable ?? 0,
  };
}

/**
 * Refreshes the problem flags of a building (OverlayUpdateBuildingProblems). A part of a larger building and the
 * building zero keep their flags; a well clears them.
 * @param {Object} state city state with buildings, walkers, city and houseModels
 * @param {number} buildingId building record id
 * @returns {void}
 */
export function updateBuildingProblems(state, buildingId) {
  const b = state.buildings[buildingId];
  if (!b) return;
  if (b.buildingType === BuildingType.Well) {
    b.problemOverlayFlags = 0;
    return;
  }
  if (buildingId === 0 || b.prevPartBuildingId !== 0) return;
  const flags = { value: 0 };
  if (b.damageRisk > RISK_LIMIT) flags.value = ProblemFlag.Damage;
  if (b.fireRisk > RISK_LIMIT) flags.value |= ProblemFlag.Fire;
  b.problemOverlayFlags = flags.value;
  if (b.houseSize === 0) {
    const slot = { id: buildingId };
    if (serviceProblem(state, slot, b, flags)) {
      b.problemOverlayFlags = flags.value;
      b.problemFlag = 1;
    }
    const workers = state.buildingModels?.[b.buildingType]?.laborers ?? 0;
    if (workers === 0) return;
    const current = state.buildings[slot.id];
    const permitted = !!current && (state.city?.resourcePermissions?.[current.resourceId] ?? 0) !== 0;
    if (!permitted) {
      if (b.laborShare < 1 && !isFloodplainFarm(state, slot.id)) flags.value |= ProblemFlag.NoLaborer;
      else if (b.numWorkers === 0) flags.value |= ProblemFlag.NoWorkers;
      else if (workers > b.numWorkers) flags.value |= ProblemFlag.FewWorkers;
    } else flags.value |= ProblemFlag.Blocked;
    b.problemOverlayFlags = flags.value;
  } else if (b.state !== BuildingState.Unused) {
    const population = b.housePopulation;
    if (population === 0) flags.value |= ProblemFlag.Empty;
    else if (b.housePlagueDistance !== 0 && b.housePlagueDistance < PLAGUE_NEAR_LIMIT) flags.value |= ProblemFlag.PlagueNear;
    b.problemOverlayFlags = flags.value;
    if (b.houseDiseaseState === DiseaseState.Sick) flags.value |= ProblemFlag.Disease;
    else if (b.houseDiseaseState === DiseaseState.Infected) flags.value |= ProblemFlag.Infected;
    else if (b.housePlagueRisk > RISK_LIMIT) {
      if (population === 0) return finishHouse(b);
      flags.value |= ProblemFlag.Plague;
    }
    b.problemOverlayFlags = flags.value;
    if (population === 0) return finishHouse(b);
    if (b.houseCrimeRisk > RISK_LIMIT) flags.value |= ProblemFlag.Crime;
    b.problemOverlayFlags = flags.value;
    b.houseEvolveText = houseEvolveText(evolveContext(state), b, false, b.houseNoSpaceToExpand === 1);
    if (b.houseEvolveText <= EVOLVE_FIRST_BLOCK_LAST || EVOLVE_EXTRA_REASONS.includes(b.houseEvolveText)) flags.value |= ProblemFlag.Evolve;
    b.problemOverlayFlags = flags.value;
  }
  finishHouse(b);
}

/**
 * Last step of the update: a building with any flag and a clear problem marker gets the marker.
 * @param {Object} b building record
 * @returns {void}
 */
function finishHouse(b) {
  if ((b.problemOverlayFlags ?? 0) !== 0 && (b.problemFlag ?? 0) === 0) b.problemFlag = 1;
}

/**
 * Problems sentence of a building (native BuildingWarningLive): the heading of its kind, then one numbered line per
 * flag. Lines are separated by the rich text line break `@L`.
 * @param {Object} state city state with buildings
 * @param {Function} followLink first part of a multi-part building (id to id)
 * @param {(group: number, entry: number) => string} text text lookup
 * @param {number} buildingId building record id
 * @returns {string | null} the sentence, or null when the first part has no flag
 */
export function buildingProblemsText(state, followLink, text, buildingId) {
  const b = state.buildings[followLink(state.buildings, buildingId)];
  const mask = b?.problemOverlayFlags ?? 0;
  if (!mask) return null;
  let message = `${text(PROBLEM_TEXT_GROUP, b.houseSize ? HOUSE_HEADING : BUILDING_HEADING)}@L`;
  let count = 0;
  for (let bit = 0; bit < FLAG_COUNT; bit += 1) {
    if (!(mask & (1 << bit))) continue;
    count += 1;
    message += `@L${count}. ${text(PROBLEM_TEXT_GROUP, bit + FIRST_FLAG_ENTRY)}`;
  }
  return message;
}

/** Text group of the problems sentences and the entries of the two headings and the first flag line. */
const PROBLEM_TEXT_GROUP = 66;
const HOUSE_HEADING = 141;
const BUILDING_HEADING = 142;
const FIRST_FLAG_ENTRY = 143;
/** Number of flag bits with a sentence. */
const FLAG_COUNT = 14;
