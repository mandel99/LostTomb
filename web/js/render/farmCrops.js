/**
 * Crop and laborer sprites of the farms, drawn every frame over the farm ground (native MapDrawFarm with the extra flag
 * set, from CityTop DrawBase at the footprint tile of a farm). Original owner: game/map/FarmTiles.c (MapDrawFarm,
 * MapFarmTilesMeadow, MapFarmTilesFloodplain). The ground image of a farm (the extra flag clear) is placed by
 * farmOperations.js. The reed gatherer and the cattle ranch branches of MapDrawFarm place a ground image only; a 2x2
 * reed gatherer never has the footprint tile that calls this draw, and the cattle ranch is not a farm type.
 */
import { BuildingType } from "../sim/buildMenu.js";
import { FloodState } from "../sim/flood.js";

/** Crop image group of each farm type (the native stack table of MapDrawFarm by FarmCropIndex). */
const CROP_GROUPS = Object.freeze({
  [BuildingType.BarleyFarm]: 369,
  [BuildingType.FlaxFarm]: 463,
  [BuildingType.GrainFarm]: 325,
  [BuildingType.LettuceFarm]: 282,
  [BuildingType.PomegranatesFarm]: 322,
  [BuildingType.ChickpeasFarm]: 324,
  [BuildingType.FigFarm]: 384,
  [BuildingType.HennaFarm]: 715,
});
/** Laborer image groups of a floodplain farm (ImageGroups.h: LaborerSow, LaborerTend, LaborerHarvest). */
const GROUP_LABORER_SOW = 157;
const GROUP_LABORER_TEND = 158;
const GROUP_LABORER_HARVEST = 159;
/** Farm progress maximum (the native farmMaxProgress 2000). */
const FARM_MAX_PROGRESS = 2000;
/** Tile metrics of the city view: half of the 58-pixel tile width, half height and height in pixels. */
const TILE_HALF_WIDTH = 29;
const TILE_HALF_HEIGHT = 15;
const TILE_HEIGHT = 30;
/** Map row stride of the city grids. */
const ROW_STRIDE = 228;
/** Crop parts of a meadow farm: tile steps in x and y and the drawing order. */
const MEADOW_X = Object.freeze([-2, -1, 0, 1, 2]);
const MEADOW_Y = Object.freeze([0, 1, 2, 1, 0]);
const MEADOW_ORDER = Object.freeze([0, 4, 1, 3, 2]);
/** Crop parts of a floodplain farm: tile steps in x and y, in drawing order. */
const FLOOD_X = Object.freeze([0, 1, 2, -1, 0, 1, -2, -1, 0]);
const FLOOD_Y = Object.freeze([-2, -1, 0, -1, 0, 1, 0, 1, 2]);
/** Laborer kinds of a floodplain farm: none, tending, sowing (working), harvesting. */
const LaborerKind = Object.freeze({ none: 0, tend: 1, work: 2, harvest: 3 });
/** Laborer animation frames of a floodplain farm, and the laborer image rows per sprite value. */
const LABORER_FRAMES = 7;
const LABORER_ROW = 8;
/** Native orientations (OrientationIds.h). */
const Orientation = Object.freeze({ top: 0, right: 2, bottom: 4, left: 6 });

/**
 * Draws the crops of a meadow farm (MapFarmTilesMeadow with the extra flag): five crop parts, each four progress
 * steps of the one before, in the native drawing order.
 * @param {Object} renderer CityRenderer (imageHeight, drawPlainImage)
 * @param {number} x left of the footprint's top tile in backing-store pixels
 * @param {number} y top of the footprint's top tile in backing-store pixels
 * @param {number} image runtime id of the first crop image
 * @param {number} parts farm progress in tenths
 * @returns {void}
 */
function drawMeadowCrops(renderer, x, y, image, parts) {
  const crops = [];
  let step = Math.trunc(parts / 10);
  for (let i = 0; i < MEADOW_X.length; i += 1) {
    crops.push(image + (step < 4 ? step : 5));
    step -= 4;
    if (step < 0) step = 0;
  }
  for (const part of MEADOW_ORDER) {
    const px = x + MEADOW_X[part] * TILE_HALF_WIDTH;
    const py = y + MEADOW_Y[part] * TILE_HALF_HEIGHT + TILE_HEIGHT * 2 - renderer.imageHeight(crops[part]);
    renderer.drawPlainImage(crops[part], px, py);
  }
}

/**
 * Grid index of the farm tile that holds the laborer sprite value (native FloodFarmTile, by the city orientation).
 * @param {Object} building farm building record
 * @param {number} origin grid index of map tile 0, 0
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {number} the grid index, 0 for an unknown orientation
 */
function floodFarmTile(building, origin, orientation) {
  const base = origin + building.x + building.y * ROW_STRIDE;
  const size = building.size;
  switch (orientation) {
    case Orientation.top: return base + (size - 1) * ROW_STRIDE;
    case Orientation.right: return base;
    case Orientation.bottom: return base + size - 1;
    case Orientation.left: return base + (size - 1) * (ROW_STRIDE + 1);
    default: return 0;
  }
}

/**
 * Draws the crops and the laborer of a floodplain farm (MapFarmTilesFloodplain with the extra flag): nine crop parts,
 * each two progress steps of the one before, and on one part the laborer, whose kind follows the progress and the
 * flood: tending while the crop is young, harvesting while the flood is imminent, working otherwise. No laborer is
 * drawn without workers, without the sprite value or while locusts swarm.
 * @param {Object} renderer CityRenderer (imageHeight, drawPlainImage, drawRuntimeImage, groupRuntimeId, spriteFrames, random)
 * @param {Object} city city values: buildings, origin, orientation, floodState, day, tick, locustCountdown
 * @param {number} buildingId farm building id
 * @param {number} x left of the footprint's top tile in backing-store pixels
 * @param {number} y top of the footprint's top tile in backing-store pixels
 * @param {number} image runtime id of the first crop image
 * @param {number} parts farm progress in tenths
 * @returns {void}
 */
function drawFloodplainCrops(renderer, city, buildingId, x, y, image, parts) {
  const building = city.buildings[buildingId];
  const tile = floodFarmTile(building, city.origin, city.orientation);
  const sprite = renderer.spriteFrames[tile] ?? 0;
  const scaled = 10 * parts;
  let kind = LaborerKind.none;
  let slot = -1;
  if (sprite !== 0 && (building.numWorkers ?? 0) > 0) {
    if (scaled < Math.trunc(FARM_MAX_PROGRESS / 5)) {
      kind = LaborerKind.tend;
      slot = 4;
    } else if (city.floodState === FloodState.Imminent) {
      kind = LaborerKind.harvest;
      slot = renderer.random[tile + city.day] % LABORER_FRAMES;
    } else {
      kind = LaborerKind.work;
      slot = Math.trunc((scaled / (FARM_MAX_PROGRESS + 1)) * 9);
    }
  }
  let step = Math.trunc(parts / 10);
  for (let i = 0; i < FLOOD_X.length; i += 1) {
    const crop = image + (step < 5 ? step : 5);
    const px = x + FLOOD_X[i] * TILE_HALF_WIDTH;
    const py = y + FLOOD_Y[i] * TILE_HALF_HEIGHT + TILE_HEIGHT * 2 - renderer.imageHeight(crop);
    renderer.drawPlainImage(crop, px, py);
    step -= 2;
    if (step < 0) step = 0;
    if (kind === LaborerKind.none || slot !== i || city.locustCountdown >= 1) continue;
    let frame;
    let group;
    if (kind === LaborerKind.tend) {
      frame = ((city.tick >> 3) + buildingId) & 7;
      group = GROUP_LABORER_TEND;
    } else if (kind === LaborerKind.work) {
      frame = (renderer.random[tile] + i) % LABORER_FRAMES;
      group = GROUP_LABORER_SOW;
    } else {
      frame = renderer.random[tile] % LABORER_FRAMES;
      group = GROUP_LABORER_HARVEST;
    }
    const worker = renderer.groupRuntimeId(group) + frame + sprite * LABORER_ROW - LABORER_ROW;
    // ImageDraw at the tile centre less the sprite offset, five rows up.
    renderer.drawRuntimeImage(worker, px + TILE_HALF_WIDTH, py + TILE_HALF_HEIGHT * 3 - 5);
  }
}

/**
 * Draws the crops of a farm over its ground (MapDrawFarm with the extra flag set): a farm off the floodplain draws
 * its meadow crops, a floodplain farm whose region holds no water draws its floodplain crops and laborer.
 * @param {Object} renderer CityRenderer
 * @param {Object} city city values: buildings, origin, orientation, floodState, day, tick, locustCountdown,
 *   isFloodplainFarm(id) and regionHasWater(id)
 * @param {number} buildingId farm building id
 * @param {number} x left of the footprint's top tile in backing-store pixels
 * @param {number} y top of the footprint's top tile in backing-store pixels
 * @returns {void}
 */
export function drawFarmCrops(renderer, city, buildingId, x, y) {
  const building = city.buildings[buildingId];
  const group = CROP_GROUPS[building?.buildingType];
  if (group === undefined) return;
  const image = renderer.groupRuntimeId(group);
  const parts = Math.trunc((building.farmProgress ?? 0) / 10);
  if (!city.isFloodplainFarm(buildingId)) drawMeadowCrops(renderer, x, y, image, parts);
  else if (!city.regionHasWater(buildingId)) drawFloodplainCrops(renderer, city, buildingId, x, y, image, parts);
}
