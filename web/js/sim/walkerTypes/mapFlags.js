/**
 * Map flags: the reserved walkers that mark the scenario points (the earthquake point, the land and river entries and
 * exits, the fishing points, the short and wide entry rows, the sea landings and the invasion points) on the city map. Every tick a flag steps its animation, looks its point up in the scenario metadata by
 * its resource id and sits on that tile with the matching flag picture (native WalkerMapFlagActionLive, game/walker/MarkerWalkersLive.c).
 * The drawing of the flag and its number is render/walkerLayer.js.
 *
 * createReservedFlags is the creation of the reserved flag walkers (native WalkerReservedInitialize, game/walker/Create.c). The
 * native game calls it only when the map editor starts a scenario (ScenarioNewGameSetup, WindowsCustomScenario EditorPrepare),
 * so a city game never creates flags; they exist in games whose walker chunk already holds them.
 */
import { attachToTile, detachFromTile } from "../tileChain.js";
import { WalkerField, WalkerState, linkRecordAliases, noteClearedRecord } from "../cityState.js";
import { createWalkerRecord } from "../walkerSpawn.js";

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
export const FlagGroup = Object.freeze({ animation: 408, point: 409, herd: 396, river: 446, other: 348, fishing: 713 });

/**
 * Byte positions of the scenario points in the scenario metadata (the native ScenarioMetadata fields of the same names).
 * A flag reads the low byte of each coordinate; the y of a single point is the 16-bit cell after its x.
 */
const PointField = Object.freeze({
  shortEntryX: 652, shortEntryY: 660, fishingPointX: 668, fishingPointY: 684, invasionPointX: 744, invasionPointY: 776,
  earthquakeX: 904, landEntryX: 908, landExitX: 912, riverEntryX: 948, riverExitX: 952,
  wideEntryX: 1000, wideEntryY: 1016, seaLandingX: 1260, seaLandingY: 1272,
});
/** Bytes of one coordinate cell: the 16-bit points, and the 32-bit points of the wide entries and the sea landings. */
const SHORT_CELL = 2;
const WIDE_CELL = 4;
/**
 * Resource ids of the flags (the reserved walker's resourceId): the single points, the first and last id of each point
 * row, and the id of the first invasion point.
 */
const FlagResource = Object.freeze({
  earthquake: 1, landEntry: 2, landExit: 3, riverEntry: 12, riverExit: 13,
  fishingPoints: Object.freeze([14, 21]), shortEntries: Object.freeze([22, 25]), wideEntries: Object.freeze([26, 29]),
  seaLandings: Object.freeze([30, 32]), firstInvasionPoint: 50,
});
/** Invasion rows below this one show the invasion point flag; the rows from it on show the other flag picture. */
const INVASION_FLAG_ROWS = 8;

/**
 * Where a flag stands and which flag picture it shows, from its resource id and the scenario metadata bytes.
 * @param {Uint8Array} meta scenario metadata section
 * @param {number} resource flag resource id
 * @param {(group: number) => number} group first runtime image of an image group
 * @returns {{x: number, y: number, image: number}} tile column and row, and the runtime image id of the pole picture
 */
export function flagPoint(meta, resource, group) {
  const single = (at) => ({ x: meta[at], y: meta[at + SHORT_CELL] });
  const rowPoint = (xAt, yAt, first, cell) => ({ x: meta[xAt + (resource - first) * cell], y: meta[yAt + (resource - first) * cell] });
  const within = ([first, last]) => resource >= first && resource <= last;
  if (resource === FlagResource.earthquake) return { ...single(PointField.earthquakeX), image: group(FlagGroup.point) };
  if (resource === FlagResource.landEntry) return { ...single(PointField.landEntryX), image: group(FlagGroup.point) + 2 };
  if (resource === FlagResource.landExit) return { ...single(PointField.landExitX), image: group(FlagGroup.point) + 3 };
  if (resource === FlagResource.riverEntry) return { ...single(PointField.riverEntryX), image: group(FlagGroup.point) + 4 };
  if (resource === FlagResource.riverExit) return { ...single(PointField.riverExitX), image: group(FlagGroup.point) + 5 };
  if (within(FlagResource.fishingPoints)) {
    return {
      ...rowPoint(PointField.fishingPointX, PointField.fishingPointY, FlagResource.fishingPoints[0], SHORT_CELL),
      image: group(FlagGroup.fishing) + 7,
    };
  }
  if (within(FlagResource.shortEntries)) {
    return {
      ...rowPoint(PointField.shortEntryX, PointField.shortEntryY, FlagResource.shortEntries[0], SHORT_CELL),
      image: group(FlagGroup.herd) + 1,
    };
  }
  if (within(FlagResource.wideEntries)) {
    return {
      ...rowPoint(PointField.wideEntryX, PointField.wideEntryY, FlagResource.wideEntries[0], WIDE_CELL),
      image: group(FlagGroup.herd) + 5,
    };
  }
  if (within(FlagResource.seaLandings)) {
    return {
      ...rowPoint(PointField.seaLandingX, PointField.seaLandingY, FlagResource.seaLandings[0], WIDE_CELL),
      image: group(FlagGroup.river),
    };
  }
  // Every other resource id reads the invasion rows as the native does, the rows outside the table included.
  return {
    ...rowPoint(PointField.invasionPointX, PointField.invasionPointY, FlagResource.firstInvasionPoint, SHORT_CELL),
    image: resource - FlagResource.firstInvasionPoint < INVASION_FLAG_ROWS ? group(FlagGroup.point) + 1 : group(FlagGroup.other),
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

/**
 * Resource ids of the reserved flags in creation order: the earthquake, land entry and land exit flags, a flag without
 * id, then the ids of the river points and point rows and the ids of the invasion rows.
 */
const RESERVED_FLAG_RESOURCES = Object.freeze([
  1, 2, 3, 0,
  ...Array.from({ length: 21 }, (_, index) => 12 + index),
  ...Array.from({ length: 16 }, (_, index) => 50 + index),
]);
/** Direction of a new flag (native WalkerDirectionTop) and the off-map tile it starts on. */
const FLAG_DIRECTION_TOP = 0;
const OFF_MAP_TILE = -1;

/**
 * Creates the reserved flag walkers (native WalkerReservedInitialize, walker part): the walker table is cleared first
 * (WalkerInitScenario: every record, the highest id and the created sequence), then 41 flags are created in order, each
 * through the normal walker creation, so each one draws its phrase counter from the C runtime random and takes a walker name.
 * The flags start off the map (tile -1, -1) and the tick moves them to their scenario points. The clearing of the invasion
 * amounts of the scenario events, which the native function also runs first, belongs to the scenario event table.
 * @param {Object} state city state with walkers, formations and the C runtime random
 * @returns {number[]} ids of the created flags
 */
export function createReservedFlags(state) {
  for (let id = 0; id < state.walkers.length; id += 1) {
    state.walkers[id] = linkRecordAliases({ id, state: WalkerState.Unused }, WalkerField);
    noteClearedRecord(state.walkers[id]);
  }
  state.walkerSequence = 0;
  if (state.grids) state.grids.tileChain = null;
  const ids = [];
  for (const resourceId of RESERVED_FLAG_RESOURCES) {
    const id = createWalkerRecord(state, { type: MAP_FLAG_TYPE, x: OFF_MAP_TILE, y: OFF_MAP_TILE, direction: FLAG_DIRECTION_TOP, owner: 1, maxRoamLength: 0 });
    if (resourceId !== 0) state.walkers[id].resourceId = resourceId;
    ids.push(id);
  }
  return ids;
}

/** Walker updates of the map flag, keyed by walker type id. */
export const WALKER_UPDATES = Object.freeze({ [MAP_FLAG_TYPE]: updateMapFlag });
