/**
 * Map flags: the reserved walkers that mark the scenario points (entry, exit, river, boat, fishing, herd, prey, disembark
 * and invasion points) on the city map. Every tick a flag steps its animation, looks its point up in the scenario metadata by
 * its resource id and sits on that tile with the matching flag picture (native WalkerMapFlagActionLive, game/walker/MarkerWalkersLive.c).
 * The drawing of the flag and its number is render/walkerLayer.js.
 *
 * Not ported: the creation of the reserved flag walkers of a new game (native WalkerReservedInitialize, game/walker/Create.c). The new
 * game builder (newGame.js) writes saved chunks, not live walkers, and the native creation also draws from the C runtime random
 * through the walker name counters, so the flags exist only in games whose walker chunk already holds them.
 */
import { attachToTile, detachFromTile } from "../tileChain.js";

/** Walker type id of the map flag (game/walker/WalkerTypeIds.h MapFlag). */
export const MAP_FLAG_TYPE = 36;
/** Animation frames of a flag and the tile size in cross-country pixels. */
const FLAG_FRAMES = 8;
const PIXELS_PER_TILE = 15;
/** Columns of the map grid. */
const GRID_SIZE = 228;
/** Cross-country offset added when a walker is placed on a tile (native PlaceOnTile). */
const PLACE_OFFSET = 7;

/** Image groups of the flag pictures (native Group indexes in MarkerWalkersLive.c). */
const FlagGroup = Object.freeze({ animation: 408, point: 409, herd: 396, river: 446, other: 348, fishing: 713 });

/**
 * Byte positions of the point coordinates in the scenario metadata (native MarkerWalkersLive.c; one byte per coordinate,
 * the y byte two bytes after the x byte for the fixed points). The tables of a point group are indexed by twice the resource
 * id, or four times it for the prey and disembark groups.
 */
const PointBytes = Object.freeze({
  entry: 904, exit: 908, riverEntry: 912, boatEntry: 948, boatExit: 952,
  fishingX: 640, fishingY: 656, herdX: 608, herdY: 616, preyX: 896, preyY: 912,
  disembarkX: 1140, disembarkY: 1152, invasionX: 644, invasionY: 676,
});
/** Resource ids of the flag kinds (the reserved walker's resourceId). */
const FlagResource = Object.freeze({ entry: 1, exit: 2, river: 3, boatEntry: 12, boatExit: 13 });

/**
 * Where a flag stands and which flag picture it shows, from its resource id and the scenario metadata bytes.
 * @param {Uint8Array} meta scenario metadata section
 * @param {number} resource flag resource id
 * @param {(group: number) => number} group first runtime image of an image group
 * @returns {{x: number, y: number, image: number}} tile column and row, and the runtime image id of the pole picture
 */
export function flagPoint(meta, resource, group) {
  const pair = (at) => ({ x: meta[at], y: meta[at + 2] });
  if (resource === FlagResource.entry) return { ...pair(PointBytes.entry), image: group(FlagGroup.point) };
  if (resource === FlagResource.exit) return { ...pair(PointBytes.exit), image: group(FlagGroup.point) + 2 };
  if (resource === FlagResource.river) return { ...pair(PointBytes.riverEntry), image: group(FlagGroup.point) + 3 };
  if (resource === FlagResource.boatEntry) return { ...pair(PointBytes.boatEntry), image: group(FlagGroup.point) + 4 };
  if (resource === FlagResource.boatExit) return { ...pair(PointBytes.boatExit), image: group(FlagGroup.point) + 5 };
  if (resource >= 14 && resource <= 21) {
    return { x: meta[PointBytes.fishingX + resource * 2], y: meta[PointBytes.fishingY + resource * 2], image: group(FlagGroup.fishing) + 7 };
  }
  if (resource >= 22 && resource <= 25) {
    return { x: meta[PointBytes.herdX + resource * 2], y: meta[PointBytes.herdY + resource * 2], image: group(FlagGroup.herd) + 1 };
  }
  if (resource >= 26 && resource <= 29) {
    return { x: meta[PointBytes.preyX + resource * 4], y: meta[PointBytes.preyY + resource * 4], image: group(FlagGroup.herd) + 5 };
  }
  if (resource >= 30 && resource <= 32) {
    return { x: meta[PointBytes.disembarkX + resource * 4], y: meta[PointBytes.disembarkY + resource * 4], image: group(FlagGroup.river) };
  }
  return {
    x: meta[PointBytes.invasionX + resource * 2],
    y: meta[PointBytes.invasionY + resource * 2],
    image: resource - 50 < 8 ? group(FlagGroup.point) + 1 : group(FlagGroup.other),
  };
}

/**
 * Runs one tick of a map flag (native WalkerMapFlagActionLive): steps the animation, moves the flag to its scenario point
 * and sets its pole picture.
 * @param {Object} state city state with scenarioMetadata (section with data), imageGroupBases and grids
 * @param {Object} walker map flag walker record, updated in place
 * @returns {void}
 */
export function updateMapFlag(state, walker) {
  const meta = state.scenarioMetadata?.data;
  if (!meta) return;
  const group = (number) => state.imageGroupBases?.[number] ?? 0;
  walker.animationFrame += 1;
  if (walker.animationFrame >= FLAG_FRAMES) walker.animationFrame = 0;
  walker.imageId = walker.animationFrame + group(FlagGroup.animation);
  const chain = state.grids?.tileChain;
  if (chain) detachFromTile(chain, walker);
  const point = flagPoint(meta, walker.resourceId, group);
  walker.x = point.x;
  walker.y = point.y;
  walker.cartImageId = point.image;
  walker.crossCountryX = (walker.x * PIXELS_PER_TILE) + PLACE_OFFSET;
  walker.crossCountryY = (walker.y * PIXELS_PER_TILE) + PLACE_OFFSET;
  walker.gridOffset = (state.mapOrigin ?? 0) + walker.x + walker.y * GRID_SIZE;
  if (chain) attachToTile(chain, walker);
}

/** Walker updates of the map flag, keyed by walker type id. */
export const WALKER_UPDATES = Object.freeze({ [MAP_FLAG_TYPE]: updateMapFlag });
