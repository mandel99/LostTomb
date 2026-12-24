/**
 * Native settlements of a scenario map: the hut, meeting place and crops pictures the map editor painted become buildings
 * when a new game starts from the map, and any other building tile without a building is cleared. The links between the
 * huts and the meeting places are made by linkNativeHuts (natives.js).
 * Original owner: game/population/NativeSettlements.c (ConvertTile and the first pass of NativeSettlementsBuild), with
 * NativeLandFlag of game/platform/WindowsSimulation.c.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { ImageGroup, groupRuntimeId } from "./buildingImages.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { clearOwnedTiles, clearedSurfaceOf } from "./buildingTiles.js";
import { refreshEmptyGround, refreshMeadowImages } from "./surfaceImages.js";
import { linkNativeHuts } from "./natives.js";

/** Grid row stride of the native map grid (228 cells per row). */
const GRID_STRIDE = 228;
/** Terrain flag of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Edge flag of the land the natives claim (native edge flag 128). */
const NATIVE_LAND_FLAG = 128;
/** Owner of the native buildings (native BuildingAllocate player 1). */
const NATIVE_OWNER = 1;
/** Anger a native building starts with. */
const START_ANGER = 100;
/** Footprint size and land radius of a meeting place and of a hut. */
const MEETING_SIZE = 2;
const MEETING_RADIUS = 6;
const HUT_SIZE = 1;
const HUT_RADIUS = 3;
/** Extra tiles around the claimed land that the map editor clears instead. */
const EDITOR_EXTRA_RADIUS = 2;

/**
 * Marks the land around a native building as claimed (native NativeLandMark), clipped to the map. In the map editor the
 * mark is taken off instead, two tiles further out (native NativeLandUnmark).
 * @param {Object} state city state with grids, gridStart, mapWidth and mapHeight
 * @param {number} x tile column of the building
 * @param {number} y tile row of the building
 * @param {number} size footprint size
 * @param {number} claimed tiles around the footprint
 * @returns {void}
 */
function markNativeLand(state, x, y, size, claimed) {
  const radius = state.editorActive ? claimed + EDITOR_EXTRA_RADIUS : claimed;
  const right = Math.min(state.mapWidth - 1, x + size + radius - 1);
  const bottom = Math.min(state.mapHeight - 1, y + size + radius - 1);
  for (let row = Math.max(0, y - radius); row <= bottom; row += 1) {
    for (let column = Math.max(0, x - radius); column <= right; column += 1) {
      const tile = state.gridStart + row * GRID_STRIDE + column;
      if (state.editorActive) state.grids.edges[tile] &= ~NATIVE_LAND_FLAG;
      else state.grids.edges[tile] |= NATIVE_LAND_FLAG;
    }
  }
}

/**
 * Building type and picture a painted native image stands for (the image tests of native ConvertTile).
 * @param {number} image image id of the tile
 * @param {{hut: number, meeting: number, crops: number}} painted image ids the scenario saved for the painted pictures
 * @param {{native: number, crops: number}} groups first image ids of the native and the crops picture groups
 * @param {number} variant random bit of the tile
 * @returns {{type: number, image: number} | null} the building, or null when the tile is not a native picture
 */
function nativeBuildingOf(image, painted, groups, variant) {
  if (image === painted.hut) return { type: BuildingType.NativeHut, image: groups.native };
  if (image === painted.hut + 1) return { type: BuildingType.NativeHut, image: groups.native + 1 };
  if (image === painted.meeting) return { type: BuildingType.NativeMeeting, image: groups.native + 2 };
  if (image === painted.crops) return { type: BuildingType.NativeCrops, image: groups.crops + variant };
  return null;
}

/**
 * Turns one painted native tile into its building (native ConvertTile in the game mode).
 * @param {Object} state city state
 * @param {number} index grid index of the tile
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {{type: number, image: number}} building the building of the tile (nativeBuildingOf)
 * @param {number} variant random bit of the tile
 * @returns {void}
 */
function convertNativeTile(state, index, x, y, building, variant) {
  const { grids } = state;
  grids.images[index] = building.image;
  const id = allocateBuildingRecord(state, NATIVE_OWNER, building.type, x, y, 0, 0);
  grids.buildingIds[index] = id;
  // The native writes into record 0 when the table is full; that record is not kept here.
  if (!id) return;
  const record = state.buildings[id];
  record.state = BuildingState.InUse;
  if (building.type === BuildingType.NativeCrops) {
    // The variant shares the word of the farm progress, which nativeCropsAdvance moves on.
    record.farmProgress = variant;
    return;
  }
  // The anger byte is the house sentiment byte of the record.
  record.houseSentiment = START_ANGER;
  if (building.type === BuildingType.NativeMeeting) {
    grids.buildingIds[index + 1] = id;
    grids.buildingIds[index + GRID_STRIDE] = id;
    grids.buildingIds[index + GRID_STRIDE + 1] = id;
    markNativeLand(state, x, y, MEETING_SIZE, MEETING_RADIUS);
    if (!state.city.meetingPointX) {
      state.city.meetingPointX = x;
      state.city.meetingPointY = y;
    }
    return;
  }
  record.walkerSpawnDelay = variant;
  markNativeLand(state, x, y, HUT_SIZE, HUT_RADIUS);
}

/**
 * Builds the native settlements of a new game from a scenario map (native NativeSettlementsBuild): every building tile
 * without a building becomes the native building its picture shows, or is cleared; then the huts are linked to their
 * nearest meeting place.
 * @param {Object} state city state with grids, gridStart, mapWidth, mapHeight and nativeImages
 * @param {object | null} context game context with imageTags and runtimeImages
 * @returns {void}
 */
export function buildNativeSettlements(state, context) {
  const { grids, nativeImages } = state;
  if (!nativeImages) return;
  const groups = {
    native: groupRuntimeId(context, ImageGroup.NativeHut) ?? 0,
    crops: groupRuntimeId(context, ImageGroup.GrainCrops) ?? 0,
  };
  const ground = clearedSurfaceOf(state, context);
  let cleared = false;
  for (let y = 0; y < state.mapHeight; y += 1) {
    for (let x = 0; x < state.mapWidth; x += 1) {
      const index = state.gridStart + y * GRID_STRIDE + x;
      if ((grids.terrain[index] & TERRAIN_BUILDING) === 0 || grids.buildingIds[index] !== 0) continue;
      const variant = state.editorActive ? 0 : (grids.random?.[index] ?? 0) & 1;
      const building = nativeBuildingOf(grids.images[index], nativeImages, groups, variant);
      if (building) {
        convertNativeTile(state, index, x, y, building, variant);
      } else {
        clearOwnedTiles(grids, 0, { x, y, buildingType: 0 }, ground, state.gridStart);
        cleared = true;
      }
    }
  }
  if (cleared) {
    // The native redraws the ground around each cleared tile; one pass over the map draws the same tiles.
    refreshEmptyGround(grids, context, grids.orientation ?? 0, state.flood?.lists, state);
    refreshMeadowImages(grids, context);
  }
  linkNativeHuts(state);
}
