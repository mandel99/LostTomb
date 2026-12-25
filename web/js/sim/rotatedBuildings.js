/**
 * Map images of the buildings whose picture depends on the view (native MapRefreshRotatedBuildingImages and its
 * helpers in game/map/RotatedBuildings.c, with MapBuildingTilesAddWater of game/map/WaterBuildingImages.c). The pass runs
 * after a view turn, at the end of the saved-game load (InitRotatedBuildings) and in the map sweep.
 *
 * Ported kinds: shrines, statues, gatehouses, the sphinx, the waterfront buildings, water lifts, venues, the temple
 * complexes, the sun temple, the Caesareum, the lighthouse, the pyramid entry tile, the mortuary temple, causeway and
 * valley temple, the mausoleum, Abu Simbel, the library, the royal tombs and the pyramids.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { MAP_SIDE, gridIndex, gridTileOfMap } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { sweepHasPassed, sweepOfState } from "./mapSweep.js";
import { gatehouseUpdateMap, isGatehouseStripType } from "./gatehousePlacement.js";
import { refreshWallRegion } from "./imageRefresh.js";
import { refreshPyramidPartImages } from "./pyramidImages.js";
import { royalTombUpdateMap } from "./royalTombImages.js";
import { isRoyalTombType } from "./royalTombProgress.js";
import { updateWaterLiftImage, waterLiftImageBases } from "./waterLifts.js";
import { isVenueType } from "./venues.js";
import { refreshVenueTiles } from "./savedGameImages.js";
import { templeComplexUpdateMap } from "./templeComplexImages.js";
import { abuSimbelUpdateMap, caesareumUpdateMap, libraryUpdateMap, lighthouseUpdateMap, mausoleumRepositionPart, mausoleumUpdateMap, sunTempleUpdateMap } from "./monumentImages.js";

/** Terrain bits (native TerrainFlagWater, Building, Road) and the bits a cleared tile keeps (TerrainMaskKeptOnClear). */
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
const TERRAIN_KEPT_ON_CLEAR = 512 | 1024 | 128 | 2048 | 8192 | 65536 | 262144 | 16777216 | 33554432;
/** Edge byte flag of the tile a building is drawn from (native 64 of tileStates). */
const DRAW_TILE_FLAG = 64;
/** Property byte masks of the water footprint (native: size 2 keeps 225 and sets 1, size 3 keeps 239 and sets 2). */
const WATER_SIZE2_KEPT = 225;
const WATER_SIZE3_KEPT = 239;
/** Native city orientations. */
const ORIENTATION_TOP = 0;
const ORIENTATION_RIGHT = 2;
const ORIENTATION_BOTTOM = 4;

/** Image group of each shrine (BuildingProperties imageGroup in MissionSceneProgram.c). */
const SHRINE_GROUPS = new Map([
  [BuildingType.ShrineOsiris, 344], [BuildingType.ShrineRa, 341], [BuildingType.ShrinePtah, 342],
  [BuildingType.ShrineSeth, 343], [BuildingType.ShrineBast, 340], [BuildingType.ShrineGod5, 344],
  [BuildingType.ShrineGod6, 344], [BuildingType.ShrineGod7, 344], [BuildingType.ShrineGod8, 344],
  [BuildingType.ShrineGod9, 344],
]);
/** Image group of each statue (BuildingProperties imageGroup) and the variant groups by size (747, 746, 745). */
const STATUE_GROUPS = new Map([[BuildingType.SmallStatue, 330], [BuildingType.MediumStatue, 277], [BuildingType.LargeStatue, 276]]);
const STATUE_VARIANT_GROUPS = [747, 746, 745];
/** Statue orientation byte: low four bits are the facing, the rest the variant; four facings per variant. */
const STATUE_FACING_MASK = 15;
const STATUE_VARIANT_SHIFT = 4;
const DIRECTIONS = 4;
/** Sphinx part groups (native 564, 565, 566). */
const SPHINX_FIRST = 564;
const SPHINX_SECOND = 565;
const SPHINX_THIRD = 566;
/** Waterfront groups: normal and river-of-blood (WaterBuilding), and the upgraded dock (524). */
const WATER_GROUPS = new Map([
  [BuildingType.Shipwright, [523, 723]], [BuildingType.FishingWharf, [515, 727]], [BuildingType.TransportWharf, [514, 725]],
  [BuildingType.WarshipWharf, [525, 724]], [BuildingType.Dock, [546, 729]], [BuildingType.FerryLanding, [520, 728]],
]);
const DOCK_UP_GROUP = 524;
/** Temple complex types the pass redraws (native: Osiris, Ra, Ptah, Seth and Bast only). */
const TEMPLE_COMPLEX_TYPES = new Set([BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
  BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast]);
/** Pyramid entry tile, mortuary temple, causeway and valley temple groups. */
const ENTRY_TILE_GROUP = 497;
const MORTUARY_TEMPLE_GROUP = 760;
const CAUSEWAY_GROUP = 761;
const VALLEY_TEMPLE_GROUP = 762;

/**
 * First runtime image of a native group, 0 when the group is unknown.
 * @param {object | null} context game context
 * @param {number} group native image group
 * @returns {number} runtime image id
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/**
 * Places a building square at its record position (native Square: MapPlaceSurfaceSquare over size x size, which also
 * refreshes the empty ground around it).
 * @param {object | null} context game context
 * @param {Object} state city state with gridStart
 * @param {Object} grids city grids
 * @param {Object} building building record
 * @param {number} image runtime image id
 * @param {number} terrain terrain flags
 * @param {number} orientation native city orientation
 * @returns {void}
 */
function square(context, state, grids, building, image, terrain, orientation) {
  const tile = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  const size = building.size || 1;
  placeSurfaceSquare(grids, tile.x, tile.y, size, size, image, terrain, orientation, building.id, surroundOf(state, context));
}

/**
 * Writes a waterfront footprint (native MapBuildingTilesAddWater): every tile becomes building, a dry tile loses its
 * other bits, the building id and image are set and the corner tile of the view gets the draw flag.
 * @param {Object} state city state with gridStart, mapWidth and mapHeight
 * @param {Object} grids city grids
 * @param {number} size 2 or 3
 * @param {number} id building id
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} image runtime image id
 * @param {number} orientation native city orientation
 * @returns {void}
 */
export function addWaterBuildingTiles(state, grids, size, id, x, y, image, orientation) {
  let accessX = size - 1;
  let accessY = size - 1;
  if (orientation === ORIENTATION_TOP) { accessX = 0; accessY = size - 1; }
  else if (orientation === ORIENTATION_RIGHT) { accessX = 0; accessY = 0; }
  else if (orientation === ORIENTATION_BOTTOM) { accessX = size - 1; accessY = 0; }
  if (x < 0 || y < 0 || x + size - 1 >= (state.mapWidth ?? MAP_SIDE) || y + size - 1 >= (state.mapHeight ?? MAP_SIDE)) return;
  const origin = gridTileOfMap(x, y, state.gridStart ?? 0);
  for (let row = 0; row < size; row++) {
    for (let column = 0; column < size; column++) {
      const tile = gridIndex(origin.x + column, origin.y + row);
      const old = grids.terrain[tile];
      grids.terrain[tile] = (old & TERRAIN_WATER) === 0
        ? ((old & TERRAIN_KEPT_ON_CLEAR) | TERRAIN_BUILDING) >>> 0
        : (old | TERRAIN_BUILDING) >>> 0;
      grids.buildingIds[tile] = id;
      grids.footprints[tile] = size === 2 ? (grids.footprints[tile] & WATER_SIZE2_KEPT) | 1 : (grids.footprints[tile] & WATER_SIZE3_KEPT) | 2;
      grids.images[tile] = image;
      grids.edges[tile] = row * 8 + column;
      if (column === accessX && row === accessY) grids.edges[tile] |= DRAW_TILE_FLAG;
    }
  }
}

/**
 * Facing of a building relative to the view (native RelativeDirection).
 * @param {Object} building building record
 * @param {number} orientation native city orientation
 * @returns {number} 0 to 3
 */
function relativeDirection(building, orientation) {
  const d = (building.orientation ?? 0) - Math.trunc(orientation / 2);
  return d < 0 ? d + DIRECTIONS : d;
}

/**
 * Image of a statue (native Statue): the facing turned by the view, then the variant block.
 * @param {object | null} context game context
 * @param {Object} building statue record
 * @param {number} orientation native city orientation
 * @returns {number} runtime image id
 */
export function statueImage(context, building, orientation) {
  const packed = building.orientation ?? 0;
  const variant = packed >> STATUE_VARIANT_SHIFT;
  let d = (packed & STATUE_FACING_MASK) - Math.trunc(orientation / 2) - 1;
  if (d < 0) d += DIRECTIONS;
  const size = building.size || 1;
  const base = variant < 2
    ? groupBase(context, STATUE_GROUPS.get(building.buildingType)) + variant * DIRECTIONS
    : groupBase(context, STATUE_VARIANT_GROUPS[Math.min(size, 3) - 1]) + variant * DIRECTIONS - 8;
  return base + d;
}

/**
 * Image of a new shrine or statue (native ConstructionLoad): the shrine group of the god, or the statue of the record's facing.
 * @param {object | null} context game context
 * @param {Object} building building record with buildingType, size and orientation
 * @param {number} orientation native city orientation
 * @returns {number | null} runtime image id, or null for another kind
 */
export function newMonumentPieceImage(context, building, orientation) {
  const type = building.buildingType;
  if (SHRINE_GROUPS.has(type)) return groupBase(context, SHRINE_GROUPS.get(type));
  return STATUE_GROUPS.has(type) ? statueImage(context, building, orientation) : null;
}

/**
 * Image of a sphinx part (native SphinxImage).
 * @param {object | null} context game context
 * @param {number} subtype part subtype (0 to 5)
 * @param {number} orientation native city orientation
 * @returns {number} runtime image id
 */
export function sphinxImage(context, subtype, orientation) {
  const a = orientation === 0 || orientation === 6 ? SPHINX_FIRST : SPHINX_THIRD;
  const b = orientation === 0 || orientation === 6 ? SPHINX_THIRD : SPHINX_FIRST;
  let image = groupBase(context, subtype === 0 || subtype === 3 ? a : subtype === 1 || subtype === 4 ? SPHINX_SECOND : b);
  if (orientation === 0 || orientation === 4) image += 1;
  return image;
}

/**
 * Redraws a waterfront building (native WaterBuilding; ConstructionLoad draws a new one the same way).
 * @param {object | null} context game context
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {Object} building building record
 * @param {number} orientation native city orientation
 * @param {boolean} [placing] true for a new building (native ConstructionPublishWaterfront): an upgraded dock takes the dock picture
 * @returns {void}
 */
export function waterBuildingUpdateMap(context, state, grids, building, orientation, placing = false) {
  const type = building.buildingType;
  const d = relativeDirection(building, orientation);
  let image;
  if (type === BuildingType.DockUp && !placing) image = groupBase(context, DOCK_UP_GROUP) + d;
  else {
    const [normal, blood] = WATER_GROUPS.get(type === BuildingType.DockUp ? BuildingType.Dock : type);
    image = groupBase(context, sweepHasPassed(sweepOfState(state), building.x) ? blood : normal) + d;
  }
  const size = type === BuildingType.FishingWharf || type === BuildingType.TransportWharf || type === BuildingType.FerryLanding ? 2 : 3;
  addWaterBuildingTiles(state, grids, size, building.id, building.x, building.y, image, orientation);
}

/**
 * Rewrites the building images that depend on the view (native MapRefreshRotatedBuildingImages), then every pyramid from
 * its root (PyramidsUpdateAllImages).
 * @param {object} context game context with imageTags and runtimeImages
 * @param {{buildings: Array}} state city state holding the building records
 * @param {object} grids the city grids (the map renderer)
 * @param {number} orientation the native city orientation (0, 2, 4 or 6)
 * @param {boolean} [loading] true while a saved map is drawn (native ConstructionLoad): the mausoleum parts keep their tiles
 * @returns {void}
 */
export function refreshRotatedBuildingImages(context, state, grids, orientation, loading = false) {
  const turn = Math.trunc(orientation / 2);
  for (const building of state.buildings) {
    if (!building || building.state === BuildingState.Unused) continue;
    const type = building.buildingType;
    if (SHRINE_GROUPS.has(type)) {
      square(context, state, grids, building, groupBase(context, SHRINE_GROUPS.get(type)), TERRAIN_BUILDING, orientation);
    } else if (STATUE_GROUPS.has(type)) {
      square(context, state, grids, building, statueImage(context, building, orientation), TERRAIN_BUILDING, orientation);
    } else if (isGatehouseStripType(type)) {
      gatehouseUpdateMap(context, state, grids, building.id, refreshWallRegion, state.godConfig?.godStatus ?? state.godStatus ?? null, turn);
    } else if (type === BuildingType.Sphinx) {
      square(context, state, grids, building, sphinxImage(context, building.subtype ?? 0, orientation), TERRAIN_BUILDING, orientation);
    } else if (WATER_GROUPS.has(type) || type === BuildingType.DockUp) {
      waterBuildingUpdateMap(context, state, grids, building, orientation);
    } else if (type === BuildingType.WaterLift) {
      grids.waterLiftBases ??= waterLiftImageBases(context);
      updateWaterLiftImage(grids, state, building.id);
    } else if (isVenueType(type)) {
      refreshVenueTiles(context, state, grids, building, orientation);
    } else if (TEMPLE_COMPLEX_TYPES.has(type)) {
      templeComplexUpdateMap(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.SunTemple) {
      sunTempleUpdateMap(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.Mausoleum) {
      (loading ? mausoleumUpdateMap : mausoleumRepositionPart)(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.AbuSimbel) {
      abuSimbelUpdateMap(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.AlexandriaLibrary) {
      libraryUpdateMap(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.Caesareum) {
      caesareumUpdateMap(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.Lighthouse) {
      lighthouseUpdateMap(state, grids, context, building.id, orientation);
    } else if (type === BuildingType.PyramidEntryTile) {
      square(context, state, grids, building, groupBase(context, ENTRY_TILE_GROUP), TERRAIN_BUILDING | TERRAIN_ROAD, orientation);
    } else if (type === BuildingType.MortuaryTemple || type === BuildingType.Causeway || type === BuildingType.ValleyTemple) {
      const group = type === BuildingType.MortuaryTemple ? MORTUARY_TEMPLE_GROUP : type === BuildingType.Causeway ? CAUSEWAY_GROUP : VALLEY_TEMPLE_GROUP;
      const image = groupBase(context, group) + (type === BuildingType.ValleyTemple ? turn : turn & 1);
      if (image !== 0) square(context, state, grids, building, image, TERRAIN_BUILDING, orientation);
    } else if (isRoyalTombType(type)) {
      royalTombUpdateMap(state, building.id, { grids, context });
    }
  }
  for (const building of state.buildings) {
    if (!building || building.state === BuildingState.Unused || building.buildingType !== BuildingType.Pyramid || building.subtype !== 0) continue;
    refreshPyramidPartImages(state, building.id, { context, rotation: turn });
  }
}
