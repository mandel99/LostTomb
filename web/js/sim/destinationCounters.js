/**
 * Delivery destination counters (DayStepDestinations, InitDestinations; SceneRecordRebuild.c BuildingDestinationCountersRebuild).
 * Every month the pending delivery counters of the receiving buildings restart and are counted again from the walkers that
 * carry goods to them.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";

/** Building types that count pending deliveries besides the Brewery to Potter range (BuildingDestinationKindCounted). */
const COUNTED_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library, BuildingType.Shipwright,
  BuildingType.Jeweler, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch, BuildingType.PapyrusMaker,
  BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.Zoo, BuildingType.ArtisansGuild, BuildingType.LampMaker,
  BuildingType.PaintMaker,
]);

/**
 * Tells whether a building type counts its pending deliveries.
 * @param {number} kind building type
 * @returns {boolean} true for the Brewery to Potter range and the listed types
 */
export function isCountedKind(kind) {
  return (kind >= BuildingType.Brewery && kind <= BuildingType.Potter) || COUNTED_TYPES.has(kind);
}

/**
 * Wraps a value to a signed 16-bit integer (the native int16 counters).
 * @param {number} value integer value
 * @returns {number} the wrapped value
 */
function wrapInt16(value) { return (value << 16) >> 16; }

/**
 * Recounts the pending deliveries of every receiving building (BuildingDestinationCountersRebuild): the counters of the
 * in-use counted buildings, the granaries and the recruiters restart at zero; each walker that carries goods then adds to
 * the building it travels to (walker entertainmentBuildingId): one walker for most types, the straw or clay load of a
 * brickworks, and a granary's walker count and carried amount. The native recruiter branch is dead because the whitelist
 * leaves recruiters out; it is kept.
 * @param {{buildings: Array<Object>, walkers: Array<Object>}} state city state
 * @returns {void}
 */
export function rebuildDestinationCounters(state) {
  const buildings = state.buildings;
  for (let id = 1; id < buildings.length; id++) {
    const building = buildings[id];
    if (!building || building.state !== BuildingState.InUse) continue;
    const kind = building.buildingType;
    if (isCountedKind(kind) || kind === BuildingType.Granary || kind === BuildingType.Recruiter) {
      building.destinationWalkerCount = 0;
      building.destinationPayloadTotal = 0;
    }
  }
  const walkers = state.walkers;
  for (let id = 1; id < walkers.length; id++) {
    const walker = walkers[id];
    if (!walker || walker.state === WalkerState.Unused || !walker.carriedAmount) continue;
    const destination = buildings[walker.entertainmentBuildingId];
    if (!destination) continue;
    const kind = destination.buildingType;
    if (isCountedKind(kind)) {
      if (kind === BuildingType.Recruiter) {
        if (walker.resourceId === ResourceId.Chariots) destination.destinationPayloadTotal = wrapInt16((destination.destinationPayloadTotal ?? 0) + 1);
        else if (walker.resourceId === ResourceId.Weapons) destination.destinationWalkerCount = wrapInt16((destination.destinationWalkerCount ?? 0) + 1);
      } else if (kind === BuildingType.Brickworks) {
        if (walker.resourceId === ResourceId.Straw) destination.destinationPayloadTotal = wrapInt16((destination.destinationPayloadTotal ?? 0) + 1);
        else if (walker.resourceId === ResourceId.Clay) destination.destinationWalkerCount = wrapInt16((destination.destinationWalkerCount ?? 0) + 1);
      } else {
        destination.destinationWalkerCount = wrapInt16((destination.destinationWalkerCount ?? 0) + 1);
      }
    } else if (kind === BuildingType.Granary) {
      destination.destinationWalkerCount = wrapInt16((destination.destinationWalkerCount ?? 0) + 1);
      destination.destinationPayloadTotal = wrapInt16((destination.destinationPayloadTotal ?? 0) + walker.carriedAmount);
    }
  }
}
