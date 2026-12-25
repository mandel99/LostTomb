/**
 * Host effects of the scenario events: the destruction of the first gold mine or clay pit, the river of blood, the
 * crime wave and the city status change. Original owners: game/city/CellCollapse.c (CityDestroyFirstOfType),
 * game/walker/TargetExtensions.c (CityHealthSweep), game/population/Criminals.c (CriminalsSpawnWorst) and
 * game/events/EventActions.c (NewCityType, SetCityType, EventProcessCityStatusChange).
 * The mummies event spawns its walker through spawnMummyEffect (walkerTypes/mummy.js). The city image of a changed city
 * comes from state.eventHooks.cityImage (EmpireObjectCityImage, empireCityImage.js through hostConfig.js).
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { clearBuildingRect } from "./destruction.js";
import { adjustHouseSentiment } from "./godCurses.js";
import { isInhabitedHouse, robbersHaveTarget, spawnCriminal } from "./cityPhases.js";
import { FISHING_BOAT_TYPE, FishingBoatAction } from "./walkerTypes/fishingBoats.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT, refreshCityTradeFlags, routeCity, setCityOpen } from "./empire.js";
import { clearUnavailableTradeStatus } from "./empireTrade.js";
import { detachFromTile, ensureTileChain } from "./tileChain.js";
import { updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";

/** Sound id of a collapse (native CityDestroyFirstOfType plays 17). */
const COLLAPSE_SOUND = 17;
/** Walker slots and building slots scanned by the sweep (native 2000 walker records, house scan up to the highest id). */
const WALKER_SLOTS = 2000;
/** Bounds of the sweep rate (native clamps to 3..9) and the ticks per rate step (native 816). */
const SWEEP_RATE_MIN = 3;
const SWEEP_RATE_MAX = 9;
const SWEEP_TICKS_PER_RATE = 816;
/** Sentiment change of the river of blood (native BuildingAdjustHouseSentiment(-15)). */
const SWEEP_SENTIMENT = -15;
/** Walker types of a thief and a robber (WalkerTypeIds.h). */
const WALKER_THIEF = 23;
const WALKER_ROBBER = 24;
/** Walker type of the fish shoals, which the river of blood takes off their tiles (WalkerTypeIds.h FishWalker). */
const WALKER_FISH = 95;
/** Event status subtypes of a city status change (EventActions.c). */
export const CityStatus = Object.freeze({ fell: 0, conquered: 1, newRoute: 2, lostRoute: 3, underSiege: 4 });
/** Messages of the status change: the fall of an Egyptian city, a conquered foreign city, else the text template. */
const MESSAGE_EGYPTIAN_CITY_FALLS = 338;
const MESSAGE_FOREIGN_CITY_CONQUERED = 339;
const MESSAGE_TEXT_TEMPLATE = 131;
/** Phrase of a status change: the none phrase is 127 plus 4 per subtype, the first phrase one less. */
/** First resource id of the trade status refresh (native Grain). */
const FIRST_RESOURCE = 1;
const PHRASE_NONE_BASE = 127;
const PHRASE_STEP = 4;

/** Building types the destroy event names (EventActions.c GoldMine and ClayPit). */
const DESTROY_KINDS = Object.freeze({ goldMine: BuildingType.GoldMine, clayPit: BuildingType.ClayPit });

/**
 * Destroys the first building in use of a kind (CityDestroyFirstOfType): the undo is disabled, the building turns to
 * rubble, its tiles are cleared, the collapse sounds, and the citizen routes (with the ferry links) and the noncitizen
 * routes are refreshed one building size around it.
 * @param {Object} state city state with buildings, grids and fireHooks (sound)
 * @param {string} kind kind name ("goldMine" or "clayPit")
 * @returns {number} the grid offset of the destroyed building, or 0 when none was found
 */
export function destroyFirstBuilding(state, kind) {
  const type = DESTROY_KINDS[kind];
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.buildingType !== type) continue;
    if (state.undoTimer) state.undoTimer.mode = 0;
    const grid = b.gridOffset;
    b.state = BuildingState.Rubble;
    clearBuildingRect(state, id, b.x, b.y, b.size, b.size);
    state.fireHooks?.sound?.(state, COLLAPSE_SOUND);
    const size = b.size;
    if (state.grids?.citizenRouting) updateCitizenRect(state, b.x - size, b.y - size, b.x + size, b.y + size, 1);
    if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, b.x - size, b.y - size, b.x + size, b.y + size);
    return grid;
  }
  return 0;
}

/**
 * The river of blood (CityHealthSweep): every house gains malaria and plague risk by the water distance, its water
 * service is capped, the fish shoals leave their tile lists (the sweep end puts them back), fishing boats at sea sail
 * home and release their route slot, the sweep countdown is set and the house sentiment drops.
 * @param {Object} state city state with buildings and walkers
 * @param {number} rate event amount, clamped to 3..9
 * @returns {void}
 */
export function bloodRiver(state, rate) {
  const clamped = Math.min(SWEEP_RATE_MAX, Math.max(SWEEP_RATE_MIN, rate));
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b?.houseSize) continue;
    const share = Math.trunc(5000 / ((b.waterDistance >>> 0) + 1));
    b.houseMalariaRisk = (b.houseMalariaRisk + share) | 0;
    b.housePlagueRisk = (b.housePlagueRisk + share) | 0;
    const cap = ((b.waterDistance >>> 0) * 3) >>> 0;
    if (cap < (b.houseWaterService ?? 0)) b.houseWaterService = cap & 255;
  }
  const chain = ensureTileChain(state);
  for (let id = 1; id < WALKER_SLOTS && id < state.walkers.length; id += 1) {
    const w = state.walkers[id];
    if (!w || w.state === WalkerState.Unused) continue;
    if (w.type === WALKER_FISH) {
      if (chain) detachFromTile(chain, w);
    } else if (w.type === FISHING_BOAT_TYPE
      && (w.actionState === FishingBoatAction.sailing || w.actionState === FishingBoatAction.fishing)) {
      w.waitTicks = 0;
      w.actionState = FishingBoatAction.returning;
      w.destinationX = w.sourceX;
      w.destinationY = w.sourceY;
      // The slot release of the walker route (walkerRouteSlots.js detachRouteSlot, set by hostConfig.js).
      state.cargoHooks?.detachSlot?.(state, w);
    }
  }
  state.sweepCountdown = clamped * SWEEP_TICKS_PER_RATE;
  state.sweepTotal = clamped * SWEEP_TICKS_PER_RATE;
  adjustHouseSentiment(state, SWEEP_SENTIMENT);
}

/**
 * The crime wave (CriminalsSpawnWorst): `count` times, the inhabited house with the highest crime risk (without a live
 * thief or robber of its own) gets a criminal. The native resets the crime risk of the house at the index after the
 * scan, not of the chosen house; that is kept. Needs state.criminalConfig; without it nothing happens.
 * @param {Object} state city state with state.criminalConfig and state.houseModels
 * @param {number} count number of criminals
 * @returns {void}
 */
export function crimeWave(state, count) {
  const cfg = state.criminalConfig;
  if (!cfg || !state.houseModels) return;
  let highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let left = count; left > 0; left -= 1) {
    let id = 1;
    let best = 0;
    let bestCrime = 0;
    for (; id <= highest; id += 1) {
      const b = state.buildings[id];
      if (!isInhabitedHouse(b)) continue;
      if (b.walkerId > 0) {
        const w = state.walkers[b.walkerId];
        if (w.state !== WalkerState.Unused && (w.type === WALKER_THIEF || w.type === WALKER_ROBBER)
          && w.buildingId === id) continue;
        b.walkerId = 0;
      }
      if (b.houseCrimeRisk > bestCrime) {
        bestCrime = b.houseCrimeRisk;
        best = id;
      }
    }
    if (best > 0) {
      spawnCriminal(state, cfg, best, robbersHaveTarget(state, cfg));
      highest = state.highestBuildingId ?? state.buildings.length - 1;
      const after = state.buildings[id];
      if (after) after.houseCrimeRisk = state.houseModels[after.subtype].crimeBase;
    }
  }
}

/**
 * The city type a status change leads to (EventActions.c NewCityType).
 * @param {number} subtype status subtype (CityStatus)
 * @param {number} type current city type (EmpireCityType)
 * @returns {number} the new type, or -1 when the status does not apply to the type
 */
export function newCityType(subtype, type) {
  const T = EmpireCityType;
  switch (subtype) {
    case CityStatus.fell:
      if (type === T.EgyptianTrade) return T.ForeignTrade;
      return type === T.Egyptian ? T.Foreign : -1;
    case CityStatus.conquered:
      if (type === T.ForeignTrade) return T.EgyptianTrade;
      return type === T.Foreign ? T.Egyptian : -1;
    case CityStatus.newRoute:
      if (type === T.Foreign) return T.ForeignTrade;
      if (type === T.Egyptian) return T.EgyptianTrade;
      return type === T.Pharaoh ? T.PharaohTrade : -1;
    case CityStatus.lostRoute:
    case CityStatus.underSiege:
      if (type === T.ForeignTrade) return T.Foreign;
      if (type === T.EgyptianTrade) return T.Egyptian;
      return type === T.PharaohTrade ? T.Pharaoh : -1;
    default: return -1;
  }
}

/**
 * Message of a status change (EventActions.c CityStatusMessage).
 * @param {number} subtype status subtype
 * @returns {number} message id
 */
function statusMessage(subtype) {
  if (subtype === CityStatus.fell) return MESSAGE_EGYPTIAN_CITY_FALLS;
  if (subtype === CityStatus.conquered) return MESSAGE_FOREIGN_CITY_CONQUERED;
  return MESSAGE_TEXT_TEMPLATE;
}

/**
 * Finds the city a status change event applies to: the city of the route whose type the status can change
 * (EventProcessCityStatusChange: no change when there is no city or NewCityType gives no type).
 * @param {Object} state city state with state.empire
 * @param {Object} event event record with subtype and routeRuntimeValue
 * @returns {Object|null} the empire city object, or null
 */
export function statusChangeCity(state, event) {
  const city = routeCity(state.empire?.objects ?? [], event.routeRuntimeValue);
  if (!city || city.kind !== EmpireObjectKind.City) return null;
  return newCityType(event.subtype, city.cityType) >= 0 ? city : null;
}

/**
 * Applies a status change to its city (SetCityType): the type changes, its image is refreshed through the optional
 * state.eventHooks.cityImage, the route closes when it was lost or besieged, and the trade status of every resource is
 * checked again. The sold and bought lists stay on the city object; the trade code reads the flags of the city record,
 * which are set again here (refreshCityTradeFlags).
 * @param {Object} state city state with state.empire
 * @param {Object} event event record with subtype
 * @param {Object} city the city from statusChangeCity
 * @returns {void}
 */
export function applyCityStatus(state, event, city) {
  city.cityType = newCityType(event.subtype, city.cityType);
  const image = state.eventHooks?.cityImage?.(state, city);
  if (image !== undefined) city.imageId = image;
  if (event.subtype === CityStatus.lostRoute || event.subtype === CityStatus.underSiege) setCityOpen(state.empire, city, false);
  refreshCityTradeFlags(state.empire, city);
  for (let resource = FIRST_RESOURCE; resource < RESOURCE_COUNT; resource += 1) clearUnavailableTradeStatus(state, resource);
}

/**
 * The phrase ids and message of a status change.
 * @param {number} subtype status subtype
 * @returns {{message: number, none: number}} message id and the none phrase (the first phrase is one less)
 */
export function statusAnnouncement(subtype) {
  return { message: statusMessage(subtype), none: PHRASE_NONE_BASE + PHRASE_STEP * subtype };
}
