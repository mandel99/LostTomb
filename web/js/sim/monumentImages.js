/**
 * Map images of the Caesareum, the lighthouse, Abu Simbel, the library, the sun temple and the mausoleum (native
 * CaesareumQueryImage, LighthouseQueryImage, AbuSimbelQueryImage, LibraryQueryImage and SunTempleQueryImage of
 * game/monuments/ImageQueries.c, with MonumentUpdateImageParts, LighthouseUpdateMap, LibraryUpdateMap and
 * SunTempleUpdateMap of game/monuments/ImageUpdates.c, and MausoleumQueryImage and
 * MausoleumUpdateMap of game/monuments/MausoleumImages.c). A query picks the part picture for the stage and the view and
 * loads the stage library of the monument into its sprite slot; the update writes the part tiles.
 */
import { BuildingType } from "./buildMenu.js";
import { gridIndex, gridTileOfMap } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare, refreshEmptyGround, refreshMeadowImages, refreshTreeImages } from "./surfaceImages.js";
import { floodListsOf } from "./floodBuild.js";
import { loadSpriteLibrarySlot } from "./spriteSlots.js";
import { monumentPartTable } from "./projectionRecords.js";
import { LIBRARY_PARTS, LIGHTHOUSE_PARTS, SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { mausoleumPartDescribe } from "./mausoleumParts.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";
import { detachRouteSlot } from "./walkerRouteSlots.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";

/** Terrain flags (native TerrainFlagBuilding and TerrainFlagMonumentSite). */
const TERRAIN_BUILDING = 8;
const TERRAIN_MONUMENT_SITE = 268435456;
/** Edge byte flag of the tile a building is drawn from, and the property bits a part tile keeps. */
const DRAW_TILE_FLAG = 64;
const PROPERTY_KEPT = 224;
/** Image groups (native ImageGroupMonumentGround, PartFirst, PartSecond, PartThird, Foundation, Floor, Caesareum, Lighthouse). */
const MONUMENT_GROUND_GROUP = 500;
const PART_FIRST_GROUP = 564;
const PART_SECOND_GROUP = 565;
const PART_THIRD_GROUP = 566;
const FOUNDATION_GROUP = 568;
const FLOOR_GROUP = 759;
const CAESAREUM_GROUP = 764;
const LIGHTHOUSE_GROUP = 765;
/** Sprite slots of the stage libraries (native Load slot arguments). */
const CAESAREUM_SLOT = 18;
const LIGHTHOUSE_SLOT = 19;
const SUN_TEMPLE_SLOTS = [5, 6, 7];
/** Stage library names (native caesareumStageNames, lighthouseStageNames and sunTempleStageScripts). */
const CAESAREUM_STAGE_NAMES = Array.from({ length: 20 }, (_, index) => `caesareum${index + 1}`);
const LIGHTHOUSE_STAGE_NAMES = Array.from({ length: 10 }, (_, index) => `LtHouse${index + 1}`);
const SUN_TEMPLE_STAGE_NAMES = ["suntemple1", "suntemple2", "suntemple3"];
/** Caesareum picture offset by view quarter * 9 + part (native offsets of CaesareumQueryImage). */
const CAESAREUM_OFFSETS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 2, 5, 8, 1, 4, 7, 0, 3, 6, 8, 7, 6, 5, 4, 3, 2, 1, 0, 6, 3, 0, 7, 4, 1, 8, 5, 2];
/** Query flags: 1 draws the part tile by tile, 2 draws only the corner tiles (sun temple) or the dug corners (library). */
const FLAG_TILES = 1;
const FLAG_CORNERS = 2;
const FLAGS_SITE = 5;
const FLAGS_FLOOR = 7;

/**
 * First runtime image of a native group.
 * @param {object | null} context game context
 * @param {number} group native image group
 * @returns {number} runtime image id, 0 when unknown
 */
function groupBase(context, group) {
  return group === 0 ? 0 : groupRuntimeId(context, group) ?? 0;
}

/**
 * Loads a stage library into its sprite slot (native Load: SpriteLibraryLoadFile).
 * @param {object | null} context game context
 * @param {string | undefined} name library name
 * @param {number} slot native library slot
 * @returns {void}
 */
function loadStage(context, name, slot) {
  if (context && name) loadSpriteLibrarySlot(context, slot, name);
}

/**
 * Picture of a Caesareum part (native CaesareumQueryImage); loads the stage library of the root.
 * @param {Object} state city state with buildings
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function caesareumQueryImage(state, context, id, orientation) {
  const part = state.buildings[id].subtype ?? 0;
  const offset = CAESAREUM_OFFSETS[Math.trunc(orientation / 2) * 9 + part];
  loadStage(context, CAESAREUM_STAGE_NAMES[state.buildings[id - part]?.monumentStage ?? 0], CAESAREUM_SLOT);
  return { image: groupBase(context, CAESAREUM_GROUP) + offset, flags: 0 };
}

/**
 * Picture of a lighthouse part (native LighthouseQueryImage): the cornerstone has none and keeps the caller's flags.
 * @param {Object} state city state with buildings
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} flags the caller's flags
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function lighthouseQueryImage(state, context, id, flags) {
  const building = state.buildings[id];
  const kind = LIGHTHOUSE_PARTS[building.subtype ?? 0]?.kind;
  if (kind === 1) return { image: 0, flags };
  if (kind !== 0) return { image: 0, flags };
  loadStage(context, LIGHTHOUSE_STAGE_NAMES[building.monumentStage ?? 0], LIGHTHOUSE_SLOT);
  return { image: groupBase(context, LIGHTHOUSE_GROUP), flags: 0 };
}

/**
 * Picture of a sun temple part (native SunTempleQueryImage).
 * @param {Object} state city state with buildings
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function sunTempleQueryImage(state, context, id, orientation) {
  const building = state.buildings[id];
  const stage = building.monumentStage ?? 0;
  const half = Math.trunc(orientation / 2);
  const back = Math.trunc((8 - orientation) / 2);
  const foundation = groupBase(context, FOUNDATION_GROUP);
  const site = () => ({ image: stage === 1 ? groupBase(context, MONUMENT_GROUND_GROUP) : 0, flags: FLAGS_SITE });
  const floorOrGround = () => ({ image: stage !== 1 ? groupBase(context, FLOOR_GROUP) : groupBase(context, MONUMENT_GROUND_GROUP), flags: FLAGS_SITE });
  switch (SUN_TEMPLE_PARTS[building.subtype ?? 0]?.kind) {
    case 0: {
      const level = stage < 9 ? 0 : (stage > 12 ? 1 : 0) + 1;
      const variant = building.sunTempleVariant ?? 0;
      const [slot, group] = variant === 1 ? [SUN_TEMPLE_SLOTS[1], PART_SECOND_GROUP]
        : variant === 2 ? [SUN_TEMPLE_SLOTS[2], PART_THIRD_GROUP] : [SUN_TEMPLE_SLOTS[0], PART_FIRST_GROUP];
      loadStage(context, SUN_TEMPLE_STAGE_NAMES[level], slot);
      return { image: (half & 1) + groupBase(context, group), flags: 0 };
    }
    case 1: return stage === 2 ? { image: (half & 1) + foundation, flags: 0 } : floorOrGround();
    case 2: return stage === 2 ? { image: (back & 3) + 2 + foundation, flags: 0 } : floorOrGround();
    case 3: return stage === 2 ? { image: ((back + 1) & 3) + 2 + foundation, flags: 0 } : floorOrGround();
    case 4: return stage === 2 ? { image: ((back - 2) & 3) + 2 + foundation, flags: 0 } : floorOrGround();
    case 5: return stage === 2 ? { image: ((back - 1) & 3) + 2 + foundation, flags: 0 } : floorOrGround();
    case 6: return stage === 2 ? { image: (half & 1) + 6 + foundation, flags: 0 } : site();
    case 7: return stage === 2 ? { image: ((half - 1) & 1) + 6 + foundation, flags: 0 } : site();
    case 8: return stage === 2 ? { image: foundation + 8, flags: FLAGS_SITE } : site();
    case 9: return stage === 2 ? { image: foundation + 9, flags: FLAGS_SITE } : site();
    case 10: return stage === 2 ? { image: foundation + 10, flags: 0 } : site();
    case 11: return stage === 2 ? { image: foundation + 11, flags: 0 } : site();
    case 12:
      if (stage === 4) return { image: foundation + 12, flags: 0 };
      if (stage < 1) return { image: groupBase(context, FLOOR_GROUP), flags: FLAGS_FLOOR };
      return { image: groupBase(context, MONUMENT_GROUND_GROUP), flags: FLAGS_SITE };
    default: return { image: 0, flags: 0 };
  }
}

/**
 * Places a part square at its record position (native Square: MapPlaceSurfaceSquare with the empty ground refresh).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {Object} building part record
 * @param {number} size side of the square
 * @param {number} image runtime image id
 * @param {number} terrain terrain flags
 * @param {number} orientation native city orientation
 * @returns {void}
 */
function square(state, grids, context, building, size, image, terrain, orientation) {
  const tile = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  placeSurfaceSquare(grids, tile.x, tile.y, size, size, image, terrain, orientation, building.id, { context, lists: floodListsOf(state) });
}

/**
 * Redraws a Caesareum part (native MonumentUpdateImageParts with CaesareumQueryImage).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function caesareumUpdateMap(state, grids, context, id, orientation) {
  const { image } = caesareumQueryImage(state, context, id, orientation);
  const building = state.buildings[id];
  square(state, grids, context, building, monumentPartTable("caesareum")[building.subtype ?? 0].size, image, TERRAIN_BUILDING, orientation);
}

/**
 * Redraws a lighthouse part (native LighthouseUpdateMap): the cornerstone tile only joins the site.
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function lighthouseUpdateMap(state, grids, context, id, orientation) {
  const { image } = lighthouseQueryImage(state, context, id, 0);
  const building = state.buildings[id];
  const part = LIGHTHOUSE_PARTS[building.subtype ?? 0];
  if (part.kind !== 1) {
    square(state, grids, context, building, part.size, image, TERRAIN_BUILDING, orientation);
    return;
  }
  const tile = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  const index = gridIndex(tile.x, tile.y);
  grids.buildingIds[index] = id;
  grids.terrain[index] = (grids.terrain[index] | TERRAIN_MONUMENT_SITE) >>> 0;
}

/**
 * Redraws a sun temple part (native SunTempleUpdateMap): a whole square, or tile by tile on the monument site with only
 * the corners drawn when the query asks for it.
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function sunTempleUpdateMap(state, grids, context, id, orientation) {
  const { image, flags } = sunTempleQueryImage(state, context, id, orientation);
  const building = state.buildings[id];
  const size = SUN_TEMPLE_PARTS[building.subtype ?? 0].size;
  if ((flags & FLAG_TILES) === 0) {
    square(state, grids, context, building, size, image,
      (building.subtype ?? 0) === 0 ? TERRAIN_BUILDING : TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE, orientation);
    return;
  }
  const origin = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  const ground = groupBase(context, MONUMENT_GROUND_GROUP);
  for (let row = 0; row < size; row++) {
    for (let column = 0; column < size; column++) {
      const tile = gridIndex(origin.x + column, origin.y + row);
      grids.terrain[tile] = (grids.terrain[tile] | TERRAIN_MONUMENT_SITE) >>> 0;
      grids.buildingIds[tile] = id;
      grids.footprints[tile] &= PROPERTY_KEPT;
      grids.edges[tile] |= DRAW_TILE_FLAG;
      const corner = (column === 0 || column === size - 1) && (row === 0 || row === size - 1);
      if (((flags & FLAG_CORNERS) === 0 || corner) && image !== 0) {
        grids.images[tile] = image === ground ? image + (grids.random[tile] & 7) : image;
      }
    }
  }
}

/** Mausoleum groups: the finished blocks (786), the floors (790 in the third era, else 759). */
const MAUSOLEUM_DONE_GROUP = 786;
const MAUSOLEUM_FLOOR_GROUP = 790;
const MAUSOLEUM_FLOOR_ERA = 3;
/** Mausoleum part kind bit that draws a floor when no other picture applies (native 65536 of the descriptor). */
const MAUSOLEUM_FLOOR_KIND = 65536;
/** Root progress flag of block kind k (native 16 << k). */
const MAUSOLEUM_BLOCK_FLAG = 16;
/** Stage thresholds of the mausoleum blocks (native 255 and 65535) and the finished serial number (native UINT16_MAX as I16). */
const MAUSOLEUM_BLOCK_STARTED = 255;
const MAUSOLEUM_BLOCK_FINISHED = 65535;
const FINISHED_SERIAL = -1;
/** Foundation direction by placement quarter and view quarter (native directionImage). */
const MAUSOLEUM_DIRECTIONS = [[0, 1, 0, 1], [3, 2, 3, 2], [0, 1, 0, 1], [3, 2, 3, 2]];
/** Mausoleum stage library by size, block stage and block kind (native scripts[3][3][4]). */
const MAUSOLEUM_SCRIPTS = [0, 1, 2].map((size) => [1, 2, 3].map((stage) => ["a", "b", "c", "d"].map((letter) => `maus${size}_${stage}${letter}`)));
/** First sprite slot of the mausoleum block libraries (native 5 + kind). */
const MAUSOLEUM_FIRST_SLOT = 5;
/** Terrain bits a drawn mausoleum tile keeps (native masks of MausoleumUpdateMap for the floors and for the other pictures). */
const MAUSOLEUM_FLOOR_MASK = 4278114302;
const MAUSOLEUM_PICTURE_MASK = 4278114174;

/**
 * Picture of a mausoleum part (native MausoleumQueryImage).
 * @param {Object} state city state with buildings, mausoleumSize and monumentEra
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function mausoleumQueryImage(state, context, id, orientation) {
  const building = state.buildings[id];
  const placement = building.mausoleumOrientation ?? 0;
  const part = mausoleumPartDescribe(building.subtype ?? 0, orientation, placement);
  const kind = part.kind & 255;
  const finished = (building.serialNumber ?? 0) === FINISHED_SERIAL;
  const stage = building.monumentStage ?? 0;
  let flags = 0;
  if (kind < 4) {
    let group;
    if (finished) group = MAUSOLEUM_DONE_GROUP + kind;
    else {
      let level = 0;
      const root = state.buildings[id - (building.subtype ?? 0)];
      if (stage >= MAUSOLEUM_BLOCK_STARTED && ((root?.complexProgressFlags ?? 0) & (MAUSOLEUM_BLOCK_FLAG << kind)) !== 0) {
        level = stage >= MAUSOLEUM_BLOCK_FINISHED ? 2 : 1;
      }
      loadStage(context, MAUSOLEUM_SCRIPTS[state.mausoleumSize ?? 0]?.[level]?.[kind], MAUSOLEUM_FIRST_SLOT + kind);
      group = PART_FIRST_GROUP + kind;
    }
    return { image: groupBase(context, group) - (Math.trunc((placement + orientation) / 2) & 1) + 1, flags };
  }
  if (kind >= 4 && kind < 8) {
    if (!finished) flags = FLAGS_SITE;
    if (stage === 2) return { image: groupBase(context, FOUNDATION_GROUP) + (kind - 4), flags };
    if (stage === 1) return { image: groupBase(context, MONUMENT_GROUND_GROUP), flags };
  } else if (kind >= 8 && kind < 14) {
    if (!finished) flags = FLAG_TILES;
    if (stage === 2) {
      const direction = MAUSOLEUM_DIRECTIONS[Math.trunc(placement / 2)][Math.trunc(orientation / 2)];
      const image = groupBase(context, FOUNDATION_GROUP);
      const back = (direction - 2) & 3;
      const offset = kind === 8 ? 4 + direction : kind === 9 ? 4 + back : kind === 10 ? 9 + back * 2
        : kind === 11 ? 8 + back * 2 : kind === 12 ? 8 + direction * 2 : 9 + direction * 2;
      return { image: image + offset, flags };
    }
    flags |= 4;
    if (stage === 1) return { image: groupBase(context, MONUMENT_GROUND_GROUP), flags };
  } else return { image: 0, flags };
  if ((part.kind & MAUSOLEUM_FLOOR_KIND) === 0) return { image: 0, flags };
  return { image: groupBase(context, state.monumentEra === MAUSOLEUM_FLOOR_ERA ? MAUSOLEUM_FLOOR_GROUP : FLOOR_GROUP), flags };
}

/**
 * Redraws a mausoleum part (native MausoleumUpdateMap): a whole square, or tile by tile on the monument site.
 * When the part picture is 0 the trees, the empty ground and the meadow of the part rectangle are redrawn
 * (MapRefreshTrees, MapRefreshEmptyRegion with the exact rectangle, MapRefreshMeadow).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function mausoleumUpdateMap(state, grids, context, id, orientation) {
  const building = state.buildings[id];
  const part = mausoleumPartDescribe(building.subtype ?? 0, orientation, building.mausoleumOrientation ?? 0);
  const { image, flags } = mausoleumQueryImage(state, context, id, orientation);
  const size = part.size;
  if ((flags & FLAG_TILES) === 0) {
    square(state, grids, context, building, size, image, TERRAIN_BUILDING, orientation);
    return;
  }
  const origin = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  const ground = groupBase(context, MONUMENT_GROUND_GROUP);
  const floor = image !== 0 && (image === groupBase(context, MAUSOLEUM_FLOOR_GROUP) || image === groupBase(context, FLOOR_GROUP));
  for (let row = 0; row < size; row++) {
    for (let column = 0; column < size; column++) {
      const tile = gridIndex(origin.x + column, origin.y + row);
      const terrain = (grids.terrain[tile] | TERRAIN_MONUMENT_SITE) >>> 0;
      grids.buildingIds[tile] = id;
      grids.footprints[tile] &= PROPERTY_KEPT;
      grids.edges[tile] |= DRAW_TILE_FLAG;
      grids.terrain[tile] = terrain;
      if (image === 0) grids.images[tile] = 0;
      else {
        grids.images[tile] = image + (image === ground ? grids.random[tile] & 7 : 0);
        grids.terrain[tile] = (terrain & (floor ? MAUSOLEUM_FLOOR_MASK : MAUSOLEUM_PICTURE_MASK)) >>> 0;
      }
    }
  }
  if (image !== 0) return;
  const rect = { left: origin.x, top: origin.y, right: origin.x + size - 1, bottom: origin.y + size - 1 };
  refreshTreeImages(grids, context, rect);
  refreshEmptyGround(grids, context, orientation, floodListsOf(state), state, rect);
  refreshMeadowImages(grids, context, rect);
}

/** Abu Simbel library and its sprite slot (native Load(c, "AbuSimbel", 26)). */
const ABU_SIMBEL_LIBRARY = "AbuSimbel";
const ABU_SIMBEL_SLOT = 26;
/** Abu Simbel part kinds (native AbuSimbelCliffFirst to AbuSimbelStatuesSecond). */
const ABU_CLIFF_LAST = 6;
const ABU_MIDCUT_BACK = 7;
const ABU_MIDCUT_FRONT = 8;
const ABU_STAIRS = 9;
const ABU_STATUES_FIRST = 10;
const ABU_STATUES_SECOND = 11;
/** Abu Simbel groups (native ImageGroupAbuSimbel...). */
const ABU_STATUES_REAR = 812;
const ABU_STATUES = 813;
const ABU_MIDCUT_BACK_REAR = 814;
const ABU_MIDCUT_BACK_GROUP = 815;
const ABU_MIDCUT_FRONT_GROUP = 816;
const ABU_STAIRS_GROUP = 817;
const EDGE = [818, 819, 820, 821];
const CORNER = [822, 823, 824, 825];
/** Cliff group by cliff kind and view quarter (native groups[7][4]). */
const ABU_CLIFF_GROUPS = [
  [CORNER[0], CORNER[2], CORNER[3], CORNER[1]], [CORNER[2], CORNER[3], CORNER[1], CORNER[0]], [CORNER[1], CORNER[0], CORNER[2], CORNER[3]],
  [EDGE[1], EDGE[0], EDGE[3], EDGE[2]], [EDGE[2], EDGE[1], EDGE[0], EDGE[3]], [EDGE[0], EDGE[3], EDGE[2], EDGE[1]], [EDGE[3], EDGE[2], EDGE[1], EDGE[0]],
];
/** Front picture offset of the midcut seen from behind (native 14). */
const ABU_MIDCUT_FRONT_REAR = 14;

/**
 * Picture of an Abu Simbel part (native AbuSimbelQueryImage); loads the Abu Simbel library first.
 * @param {Object} state city state with buildings
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function abuSimbelQueryImage(state, context, id, orientation) {
  const building = state.buildings[id];
  const kind = monumentPartTable("abuSimbel")[building.subtype ?? 0]?.kind;
  const view = Math.trunc(orientation / 2);
  const side = view === 0 || view === 3;
  const stage = building.monumentStage ?? 0;
  loadStage(context, ABU_SIMBEL_LIBRARY, ABU_SIMBEL_SLOT);
  const result = (image) => ({ image, flags: 0 });
  if (kind >= 0 && kind <= ABU_CLIFF_LAST) return result(view < 4 ? groupBase(context, ABU_CLIFF_GROUPS[kind][view]) : 0);
  switch (kind) {
    case ABU_MIDCUT_BACK:
      return result(side ? groupBase(context, ABU_MIDCUT_BACK_GROUP) + (view & 1) + stage * 2 : groupBase(context, ABU_MIDCUT_BACK_REAR) + ((~view) & 1));
    case ABU_MIDCUT_FRONT:
      return result(groupBase(context, ABU_MIDCUT_FRONT_GROUP) + (view & 1) + (side ? stage * 2 : ABU_MIDCUT_FRONT_REAR));
    case ABU_STAIRS:
      return result(groupBase(context, ABU_STAIRS_GROUP) + (view & 1) + (stage > 0 ? stage * 2 : 0));
    case ABU_STATUES_FIRST:
    case ABU_STATUES_SECOND:
      return result(side ? groupBase(context, ABU_STATUES) + (view & 1) + stage * 2 : groupBase(context, ABU_STATUES_REAR) + ((~view) & 1));
    default: return result(0);
  }
}

/**
 * Redraws an Abu Simbel part (native MonumentUpdateImageParts with AbuSimbelQueryImage).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function abuSimbelUpdateMap(state, grids, context, id, orientation) {
  const { image } = abuSimbelQueryImage(state, context, id, orientation);
  const building = state.buildings[id];
  square(state, grids, context, building, monumentPartTable("abuSimbel")[building.subtype ?? 0].size, image, TERRAIN_BUILDING, orientation);
}

/** Library groups (native ImageGroupLibraryFront to ImageGroupLibraryGateSecond). */
const LIBRARY_FRONT = 766;
const LIBRARY_HALL = 767;
const LIBRARY_FRONT_PLAIN = 768;
const LIBRARY_GROUND_DUG = 769;
const LIBRARY_GROUND_LARGE = 770;
const LIBRARY_GROUND_MEDIUM = 771;
const LIBRARY_GROUND_SMALL = 773;
const LIBRARY_GROUND_TINY = 774;
const LIBRARY_GROUND_PAVED = 775;
const LIBRARY_SIDE_FIRST = 776;
const LIBRARY_SIDE_SECOND = 777;
const LIBRARY_SIDE_THIRD = 778;
const LIBRARY_SIDE_FOURTH = 779;
const LIBRARY_SIDE_FIFTH = 780;
const LIBRARY_SIDE_FIFTH_LATE = 781;
const LIBRARY_CORNER_FIRST = 782;
const LIBRARY_CORNER_SECOND = 783;
const LIBRARY_GATE_FIRST = 784;
const LIBRARY_GATE_SECOND = 785;
/** Library sprite slots (native 20 front, 21 hall, 22 plain front, 23 extras). */
const LIBRARY_FRONT_SLOT = 20;
const LIBRARY_HALL_SLOT = 21;
const LIBRARY_PLAIN_SLOT = 22;
const LIBRARY_EXTRA_SLOT = 23;
/** Library stage thresholds: the hall libraries by stage (b1 below 8, b2 below 11, b3 below 14, b4 below 18, else b5). */
const LIBRARY_HALL_STAGES = [8, 11, 14, 18];
/** Stage from which the extra parts are built (native 16) and from which the second extra library applies (20). */
const LIBRARY_EXTRA_STAGE = 16;
const LIBRARY_EXTRA2_STAGE = 20;
/**
 * Front and plain-front library numbers of the main parts by stage from 4 (native goto chains of kinds 1 and 2):
 * [first, second] where kind 1 seen from the front loads LibMaina<first> and from behind LibMainc<second>, and kind 2 the
 * mirror (front LibMainc<second>, behind LibMaina<first>); 0 is the empty lot.
 */
const LIBRARY_MAIN_STAGES = [[4, 1, 0], [6, 1, 1], [7, 2, 1], [9, 2, 2], [10, 3, 2], [12, 3, 3], [13, 4, 3], [15, 4, 4], [17, 5, 4], [19, 5, 5]];
/**
 * Extra parts 3 to 24 (native cases 3 to 24): [low, built, midFront, midBack, lateFront, lateBack, late] where low is the
 * picture below stage 2 ("none" or "dug"), built the first stage with pictures (before it the ground), mid the pictures up
 * to stage late - 1 and late those from stage late on. A picture is "ground", [group] (the view parity added) or
 * [group, true] (no parity). Parts with built 21 load no library.
 */
const LIBRARY_EXTRA_PARTS = [
  null, null, null,
  ["dug", 16, "ground", [LIBRARY_CORNER_SECOND], [LIBRARY_GROUND_LARGE, true], [LIBRARY_CORNER_SECOND], 21],
  ["dug", 16, "ground", [LIBRARY_CORNER_FIRST], [LIBRARY_GROUND_LARGE, true], [LIBRARY_CORNER_FIRST], 21],
  ["none", 16, "ground", [LIBRARY_SIDE_FOURTH], [LIBRARY_GROUND_MEDIUM, true], [LIBRARY_SIDE_FOURTH], 21],
  ["none", 16, "ground", [LIBRARY_SIDE_THIRD], [LIBRARY_GROUND_MEDIUM, true], [LIBRARY_SIDE_THIRD], 21],
  ["none", 16, "ground", [LIBRARY_GATE_SECOND], [LIBRARY_GROUND_SMALL, true], [LIBRARY_GATE_SECOND], 20],
  ["none", 16, "ground", [LIBRARY_GATE_FIRST], [LIBRARY_GROUND_SMALL, true], [LIBRARY_GATE_FIRST], 20],
  ["none", 16, "ground", [LIBRARY_SIDE_SECOND], [LIBRARY_GROUND_TINY, true], [LIBRARY_SIDE_SECOND], 21],
  ["none", 21, null, null, [LIBRARY_GROUND_PAVED, true], [LIBRARY_GROUND_SMALL, true], 21],
  ["none", 21, null, null, [LIBRARY_GROUND_PAVED, true], [LIBRARY_GROUND_SMALL, true], 21],
  ["none", 16, "ground", [LIBRARY_SIDE_FIRST], [LIBRARY_GROUND_TINY, true], [LIBRARY_SIDE_FIRST], 21],
  ["none", 16, [LIBRARY_SIDE_FIFTH], [LIBRARY_SIDE_FIFTH_LATE], [LIBRARY_SIDE_FIFTH], [LIBRARY_SIDE_FIFTH_LATE], 21],
  ["none", 16, [LIBRARY_SIDE_FIFTH_LATE], [LIBRARY_SIDE_FIFTH], [LIBRARY_SIDE_FIFTH_LATE], [LIBRARY_SIDE_FIFTH], 21],
  ["none", 16, [LIBRARY_SIDE_FIRST], "ground", [LIBRARY_SIDE_FIRST], [LIBRARY_GROUND_TINY, true], 21],
  ["none", 16, [LIBRARY_SIDE_SECOND], "ground", [LIBRARY_SIDE_SECOND], [LIBRARY_GROUND_TINY, true], 21],
  ["none", 21, null, null, [LIBRARY_GROUND_SMALL, true], [LIBRARY_GROUND_PAVED, true], 21],
  ["none", 21, null, null, [LIBRARY_GROUND_SMALL, true], [LIBRARY_GROUND_PAVED, true], 21],
  ["none", 16, [LIBRARY_SIDE_THIRD], "ground", [LIBRARY_SIDE_THIRD], [LIBRARY_GROUND_MEDIUM, true], 21],
  ["none", 16, [LIBRARY_SIDE_FOURTH], "ground", [LIBRARY_SIDE_FOURTH], [LIBRARY_GROUND_MEDIUM, true], 21],
  ["dug", 16, [LIBRARY_CORNER_FIRST], "ground", [LIBRARY_CORNER_FIRST], [LIBRARY_GROUND_LARGE, true], 21],
  ["dug", 16, [LIBRARY_CORNER_SECOND], "ground", [LIBRARY_CORNER_SECOND], [LIBRARY_GROUND_LARGE, true], 21],
  ["none", 16, [LIBRARY_GATE_FIRST], "ground", [LIBRARY_GATE_FIRST], [LIBRARY_GROUND_SMALL, true], 20],
  ["none", 16, [LIBRARY_GATE_SECOND], "ground", [LIBRARY_GATE_SECOND], [LIBRARY_GROUND_SMALL, true], 20],
];
/** Parts built only from stage 21 load no library (native cases 10, 11, 17 and 18). */
const LIBRARY_PAVED_STAGE = 21;

/**
 * Library picture of a part kind for a stage and a view quarter (native LibraryQueryImage after its stage and kind
 * reads), with the group lookup and the library load passed in.
 * @param {number} kind part kind
 * @param {number} stage effective stage
 * @param {number} view view quarter (orientation / 2)
 * @param {(group: number) => number} group first image of a native group
 * @param {(name: string, slot: number) => void} load library load into a sprite slot
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function libraryPartImage(kind, stage, view, group, load) {
  const front = view < 2;
  const parity = view & 1;
  const ground = () => ({ image: group(MONUMENT_GROUND_GROUP), flags: FLAG_TILES });
  const none = { image: 0, flags: FLAG_TILES };
  const main = (letter, number) => {
    const plain = letter === "c";
    load(`LibMain${letter}${number}`, plain ? LIBRARY_PLAIN_SLOT : LIBRARY_FRONT_SLOT);
    return { image: parity + group(plain ? LIBRARY_FRONT_PLAIN : LIBRARY_FRONT), flags: 0 };
  };
  if (kind === 0) {
    if (stage < 2) return none;
    if (stage <= 4) return ground();
    const index = LIBRARY_HALL_STAGES.findIndex((limit) => stage < limit);
    load(`LibMainb${index < 0 ? LIBRARY_HALL_STAGES.length + 1 : index + 1}`, LIBRARY_HALL_SLOT);
    return { image: parity + group(LIBRARY_HALL), flags: 0 };
  }
  if (kind === 1 || kind === 2) {
    if (stage < 2) return none;
    if (stage < 4) return ground();
    let row = LIBRARY_MAIN_STAGES[0];
    for (const entry of LIBRARY_MAIN_STAGES) if (stage >= entry[0]) row = entry;
    const [, first, second] = row;
    // Kind 1 shows the front from the front views, kind 2 the plain front; the empty lot is the ground.
    const fromFront = kind === 1 ? front : !front;
    if (fromFront) return main("a", first);
    if (second === 0) return ground();
    return main("c", second);
  }
  const entry = LIBRARY_EXTRA_PARTS[kind];
  if (!entry) return { image: 0, flags: 0 };
  const [low, built, midFront, midBack, lateFront, lateBack, late] = entry;
  if (stage < 2) return low === "dug" ? { image: group(LIBRARY_GROUND_DUG), flags: FLAGS_FLOOR } : none;
  if (stage < built) return ground();
  if (built !== LIBRARY_PAVED_STAGE) load(stage < LIBRARY_EXTRA2_STAGE ? "LibExtra" : "LibExtra2", LIBRARY_EXTRA_SLOT);
  const picture = stage >= late ? (front ? lateFront : lateBack) : (front ? midFront : midBack);
  if (picture === "ground") return ground();
  return { image: (picture[1] ? 0 : parity) + group(picture[0]), flags: 0 };
}

/**
 * Picture of a library part (native LibraryQueryImage): parts above stage 2 follow the stage of the root.
 * @param {Object} state city state with buildings
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {{image: number, flags: number}} picture and draw flags
 */
export function libraryQueryImage(state, context, id, orientation) {
  const building = state.buildings[id];
  let stage = building.monumentStage ?? 0;
  if (stage > 2) stage = state.buildings[id - (building.subtype ?? 0)]?.monumentStage ?? 0;
  const kind = LIBRARY_PARTS[building.subtype ?? 0]?.kind;
  return libraryPartImage(kind, stage, Math.trunc(orientation / 2), (group) => groupBase(context, group),
    (name, slot) => loadStage(context, name, slot));
}

/** Library part numbers whose dug picture keeps only some tiles (native LibraryCorner cases 13 to 16). */
const LIBRARY_CORNER_PARTS = new Map([
  [13, (row, column) => column === 0 && row >= 2],
  [14, (row, column) => column >= 2 && row >= 2],
  [15, (row, column) => column === 0 && row === 0],
  [16, (row, column) => column >= 2 && row === 0],
]);
/** Library root stage from which a part tile turns into a plain building tile (native stage < 3 test). */
const LIBRARY_BUILDING_STAGE = 3;

/**
 * Redraws a library part (native LibraryUpdateMap): a whole square, or tile by tile with the site flag while the root
 * stage is below 3; the dug ground keeps only the corner tiles of parts 13 to 16.
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function libraryUpdateMap(state, grids, context, id, orientation) {
  const { image, flags } = libraryQueryImage(state, context, id, orientation);
  const building = state.buildings[id];
  const index = building.subtype ?? 0;
  const root = id - index;
  const size = LIBRARY_PARTS[index].size;
  if ((flags & FLAG_TILES) === 0) {
    square(state, grids, context, building, size, image, TERRAIN_BUILDING, orientation);
    return;
  }
  const origin = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  const ground = groupBase(context, MONUMENT_GROUND_GROUP);
  const dug = groupBase(context, LIBRARY_GROUND_DUG);
  const corner = LIBRARY_CORNER_PARTS.get(index);
  for (let row = 0; row < size; row++) {
    const stage = state.buildings[root]?.monumentStage ?? 0;
    for (let column = 0; column < size; column++) {
      const tile = gridIndex(origin.x + column, origin.y + row);
      if (stage < LIBRARY_BUILDING_STAGE) grids.terrain[tile] = (grids.terrain[tile] | TERRAIN_MONUMENT_SITE) >>> 0;
      else grids.terrain[tile] = TERRAIN_BUILDING;
      grids.footprints[tile] &= PROPERTY_KEPT;
      grids.edges[tile] |= DRAW_TILE_FLAG;
      grids.buildingIds[tile] = id;
      if ((flags & FLAG_CORNERS) !== 0 && image === dug && !(corner ? corner(row, column) : true)) continue;
      if (image !== 0) grids.images[tile] = image === ground ? image + (grids.random[tile] & 7) : image;
    }
  }
}

/** Walker types that work on a mausoleum (walker/WalkerTypeIds.h). */
const LABORER_TYPE = 85;
const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;
/** Actions of those walkers that follow the part when the view turns (walker/WalkerActionIds.h). */
const GOING_TO_SITE = 9;
const CARPENTER_WORKING = 10;
const STONEMASON_WAITING = 10;
const STONEMASON_WORKING = 11;
const LABORER_HAULING = 26;
const LABORER_RETURNING = 27;
const LABORER_WORKING = 28;

/**
 * Sends a walker to a part that moved and drops its route (the retarget label of MausoleumRepositionPart).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {Object} building part record
 * @returns {void}
 */
function retargetToPart(state, walker, building) {
  walker.destinationX = building.roadAccessX;
  walker.destinationY = building.roadAccessY;
  walker.destinationGridOffset = building.gridOffset;
  detachRouteSlot(state, walker);
  walker.roamLength = 0;
}

/**
 * Places a mausoleum part again after a view turn and redraws it (native MausoleumRepositionPart): the part table depends on
 * the view, so the part takes its tile from the placement anchor. A walker on its way to the part is sent to the new tile, a
 * walker that works on it moves with it, and so does the way of the laborer that hauls to a waiting stonemason.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id part record id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function mausoleumRepositionPart(state, grids, context, id, orientation) {
  const building = state.buildings[id];
  const part = mausoleumPartDescribe(building.subtype ?? 0, orientation, building.mausoleumOrientation ?? 0);
  building.x = building.originX + part.dx;
  building.y = building.originY + part.dy;
  building.gridOffset = mapTileGridIndex(building.x, building.y, state.gridStart ?? 0);
  building.roadAccessX = building.x;
  building.roadAccessY = building.y;
  const walker = building.monumentWorkerId ? state.walkers?.[building.monumentWorkerId] : null;
  if (walker) {
    const { type, actionState: action } = walker;
    const builder = type === CARPENTER_TYPE || type === STONEMASON_TYPE;
    if ((builder && action === GOING_TO_SITE) || (type === LABORER_TYPE && action === LABORER_RETURNING)) {
      retargetToPart(state, walker, building);
    } else if ((type === CARPENTER_TYPE && action === CARPENTER_WORKING) || (type === LABORER_TYPE && action === LABORER_WORKING)
      || (type === STONEMASON_TYPE && (action === STONEMASON_WAITING || action === STONEMASON_WORKING))) {
      const chain = ensureTileChain(state);
      if (chain) detachFromTile(chain, walker);
      walker.x = building.x;
      walker.y = building.y;
      walker.gridOffset = building.gridOffset;
      if (type === STONEMASON_TYPE) walker.destinationGridOffset = building.gridOffset;
      if (chain) attachToTile(chain, walker);
      if (type === STONEMASON_TYPE && action === STONEMASON_WAITING) {
        // As in the original, the laborer is read from the current walker, not from the waiting stonemason.
        const related = state.walkers[state.currentWalkerId ?? 0]?.leadingWalkerId ?? 0;
        const laborer = related ? state.walkers[related] : null;
        if (laborer?.type === LABORER_TYPE && laborer.actionState === LABORER_HAULING) retargetToPart(state, laborer, building);
      }
    }
  }
  mausoleumUpdateMap(state, grids, context, id, orientation);
}

/** Map update of a monument part by building type (native updateMap entry of the monument objects). */
const PART_UPDATES = Object.freeze({
  [BuildingType.SunTemple]: sunTempleUpdateMap,
  [BuildingType.Mausoleum]: mausoleumUpdateMap,
  [BuildingType.AlexandriaLibrary]: libraryUpdateMap,
  [BuildingType.Caesareum]: caesareumUpdateMap,
  [BuildingType.Lighthouse]: lighthouseUpdateMap,
  [BuildingType.AbuSimbel]: abuSimbelUpdateMap,
});

/**
 * Redraws monument parts after a work step changed their stage (native update of the part image in the stage
 * advances and work ticks). Without map grids there is nothing to draw.
 * @param {Object} state city state with buildings, grids, spriteSlotContext and cityOrientation
 * @param {number} firstId id of the first part
 * @param {number} [count] number of parts in id order
 * @returns {void}
 */
export function redrawMonumentParts(state, firstId, count = 1) {
  if (!state.grids?.images) return;
  const context = state.spriteSlotContext ?? state.lifecycleContext ?? null;
  for (let id = firstId; id < firstId + count; id++) {
    PART_UPDATES[state.buildings[id]?.buildingType]?.(state, state.grids, context, id, state.cityOrientation ?? 0);
  }
}
