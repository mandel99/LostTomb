/**
 * Construction preview of the ordinary buildings, the road and the irrigation ditch (native CityBuildingGhost of
 * game/rendering/CityBuildingGhost.c: Building, DrawRoad and DrawWell). A site that takes the building draws its picture
 * in the valid colour; otherwise every tile of the footprint shows its own mask, green where the tile is free and red where
 * it is taken, or red everywhere when the whole site is refused.
 *
 * The web places a footprint by its top-left map tile in every view, so the site rules run at that tile, while the
 * pictures and masks start at the cursor tile of the native preview: the corner that the view faces.
 */
import { MAP_SIDE, gridIndex, mapTileOfGrid } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS, sphinxGhostTile } from "./sphinxGhost.js";
import { waterGhostCursor } from "./waterGhost.js";
import { BuildingType } from "../sim/buildMenu.js";
import { isBuildableTile } from "../sim/buildingImages.js";
import { buildingSize } from "../sim/buildingSizes.js";
import { canPlaceCanalOnRoad, canPlaceRoadOnCanalObject, matchChannel, roadUnderCanal } from "../sim/canalRouting.js";
import { BUILDING_ON_FLOODPLAIN, CREDIT_LIMIT, MAP_MARGIN, TERRAIN_NOT_CLEAR_BITS } from "../sim/construction.js";
import { areaExists, checkPlacement } from "../sim/constructionRequirements.js";
import { inactiveFloodTiles, isFarmType } from "../sim/farmTypes.js";
import { areaQuality } from "../sim/foodSupply.js";
import { gridSizeReachesOutside, mapGridGeometry } from "../sim/mapGeometry.js";
import { LARGE_OBELISK_DEFINITION, SMALL_OBELISK_DEFINITION } from "../sim/obeliskWork.js";
import { ensureTileChain } from "../sim/tileChain.js";

/** Conversion from a tile centre to the projected tile corner. */
const CORNER_X = 30;
const CORNER_Y = 15;
/** Tint of a valid ghost (RGB565). */
const VALID_TINT = 8163;
/** Terrain bits read by the preview (native TerrainFlag values). */
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
const TERRAIN_CANAL = 256;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_OUTSIDE_MAP = 524288;
/** Wall bits a tower may stand on (native TerrainMaskAnyWall). */
const TERRAIN_ANY_WALL = 16384 + 4194304 + 8388608;
/** Property bit of a paved plaza road. */
const FOOTPRINT_PLAZA = 128;
/** Picture groups (native ImageGroup values). */
const Group = Object.freeze({
  Canal: 506, PavedRoad: 530, DirtRoad: 540, ReedGatherer: 293, CattleRanch: 374, FloodplainFarm: 306, MeadowFarm: 494,
  StorageYard: 351, StorageYardSpace: 352, VacantLot: 305, MonumentPartFirst: 564,
});
/** The storage yard roof: its picture in the storage yard group and its place from the first tile. */
const YARD_ROOF_IMAGE = 17;
const YARD_ROOF_X = -4;
const YARD_ROOF_Y = -42;
/** Side of the storage yard site, and of the farm area whose fertility picks the crop picture. */
const YARD_SIDE = 3;
const FARM_SIDE = 3;
/** Fertility points per floodplain farm picture. */
const FERTILITY_STEP = 14;
/** First picture of a dry canal in the canal group. */
const DRY_CANAL = 48;
/**
 * Makes a tool picture row.
 * @param {number} group picture group
 * @param {number} [offset] picture in the group
 * @returns {{group: number, offset: number}} the row
 */
const picture = (group, offset = 0) => ({ group, offset });
/**
 * Picture of a building tool, for the types whose picture is not chosen by the site (native
 * buildingProperties of game/scenario/MissionSceneProgram.c).
 */
const TOOL_PICTURES = new Map([
  [BuildingType.SenetHouse, picture(286)], [BuildingType.Conservatory, picture(320)], [BuildingType.DanceSchool, picture(321)],
  [BuildingType.JugglerSchool, picture(315)], [BuildingType.Plaza, picture(437)], [BuildingType.Gardens, picture(328)],
  [BuildingType.Apothecary, picture(337)], [BuildingType.Mortuary, picture(444)], [BuildingType.Dentist, picture(336)],
  [BuildingType.DistributionCenter, picture(335)], [BuildingType.ScribalSchool, picture(311)], [BuildingType.Library, picture(312)],
  [BuildingType.PoliceStation, picture(333)], [BuildingType.TempleOsiris, picture(294)], [BuildingType.TempleRa, picture(288)],
  [BuildingType.TemplePtah, picture(289)], [BuildingType.TempleSeth, picture(290)], [BuildingType.TempleBast, picture(345)],
  [BuildingType.Bazaar, picture(291)], [BuildingType.Granary, picture(368)], [BuildingType.StorageYard, picture(351)],
  [BuildingType.PersonalMansion, picture(354)], [BuildingType.FamilyMansion, picture(355)], [BuildingType.DynastyMansion, picture(356)],
  [BuildingType.MissionPost, picture(453)], [BuildingType.ArchitectPost, picture(350)], [BuildingType.TownPalace, picture(434)],
  [BuildingType.TaxCollector, picture(332)], [BuildingType.Well, picture(292)], [BuildingType.MilitaryAcademy, picture(442)],
  [BuildingType.Recruiter, picture(435)], [BuildingType.StoneQuarry, picture(456)], [BuildingType.LimestoneQuarry, picture(439)],
  [BuildingType.WoodCutter, picture(334)], [BuildingType.ClayPit, picture(309)], [BuildingType.Brewery, picture(385)],
  [BuildingType.Weaver, picture(391)], [BuildingType.Weaponsmith, picture(392)], [BuildingType.Jeweler, picture(388)],
  [BuildingType.Potter, picture(394)], [BuildingType.HuntingLodge, picture(445)], [BuildingType.Roadblock, picture(367)],
  [BuildingType.ShrineOsiris, picture(344)], [BuildingType.ShrineRa, picture(341)], [BuildingType.ShrinePtah, picture(342)],
  [BuildingType.ShrineSeth, picture(343)], [BuildingType.ShrineBast, picture(340)], [BuildingType.ShrineGod5, picture(344)],
  [BuildingType.ShrineGod6, picture(344)], [BuildingType.ShrineGod7, picture(344)], [BuildingType.ShrineGod8, picture(344)],
  [BuildingType.ShrineGod9, picture(344)], [BuildingType.TempleGod5, picture(294, 1)], [BuildingType.TempleGod6, picture(294, 1)],
  [BuildingType.TempleGod7, picture(294, 1)], [BuildingType.TempleGod8, picture(294, 1)], [BuildingType.TempleGod9, picture(294, 1)],
  [BuildingType.GoldMine, picture(454)], [BuildingType.GemstoneMine, picture(457)], [BuildingType.Firehouse, picture(347)],
  [BuildingType.Wall, picture(407, 26)], [BuildingType.BrickTower, picture(404)], [BuildingType.Tower, picture(404)],
  [BuildingType.CarpentersGuild, picture(360)], [BuildingType.BricklayersGuild, picture(326)], [BuildingType.StonemasonsGuild, picture(357)],
  [BuildingType.WaterSupply, picture(338)], [BuildingType.Courthouse, picture(331)], [BuildingType.MilitaryAcademy2, picture(442)],
  [BuildingType.MilitaryAcademy3, picture(442)], [BuildingType.VillagePalaceUp, picture(316)], [BuildingType.TownPalaceUp, picture(308)],
  [BuildingType.CityPalace, picture(287)], [BuildingType.BazaarUp, picture(314)], [BuildingType.GranaryUp, picture(368)],
  [BuildingType.StorageYardUp, picture(351)], [BuildingType.WorkCamp, picture(346)], [BuildingType.PapyrusMaker, picture(313)],
  [BuildingType.Brickworks, picture(393)], [BuildingType.ChariotMaker, picture(389)], [BuildingType.Physician, picture(339)],
  [BuildingType.GraniteQuarry, picture(307)], [BuildingType.CopperMine, picture(465)], [BuildingType.MortuaryTemple, picture(760)],
  [BuildingType.Causeway, picture(761)], [BuildingType.ValleyTemple, picture(762)], [BuildingType.SandstoneQuarry, picture(466)],
  [BuildingType.Zoo, picture(716)], [BuildingType.ArtisansGuild, picture(741)], [BuildingType.LampMaker, picture(736)],
  [BuildingType.PaintMaker, picture(737)],
]);
/** Buildings a city may have once, by the city field that marks them placed. */
const UNIQUE_FIELDS = new Map([
  [BuildingType.VillagePalaceUp, "palacePlaced"], [BuildingType.TownPalaceUp, "palacePlaced"], [BuildingType.CityPalace, "palacePlaced"],
  [BuildingType.PersonalMansion, "mansionPlaced"], [BuildingType.FamilyMansion, "mansionPlaced"],
  [BuildingType.DynastyMansion, "mansionPlaced"], [BuildingType.DistributionCenter, "distributionCenterPlaced"],
  [BuildingType.MilitaryAcademy, "militaryAcademyPlaced"],
]);
/**
 * Tools whose native table names picture group 0. No library fills that group (the first library's groups start at 1), so
 * its first image is 0 and the table offset is the runtime image itself: the plain system picture 26 for the mud and brick
 * walls, and image 0, which ImageDraw refuses, for the mud tower.
 */
const GROUP_ZERO_PICTURES = new Map([[BuildingType.MudWall, 26], [BuildingType.BrickWall, 26], [BuildingType.MudTower, 0]]);
/** Towers, storage yards and obelisks, which the site or picture rules treat apart. */
const TOWERS = new Set([BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower]);
const YARDS = new Set([BuildingType.StorageYard, BuildingType.StorageYardUp]);
const OBELISKS = new Map([[BuildingType.SmallObelisk, SMALL_OBELISK_DEFINITION], [BuildingType.LargeObelisk, LARGE_OBELISK_DEFINITION]]);

/**
 * Build rotation a tool starts with when it is picked from the build menu (native CityIngameDispatch variation): 1 for the
 * gatehouses, the shrines and the triumphal arch, the view for a temple complex, else 0.
 * @param {number} type building type
 * @param {number} orientation city orientation (0, 2, 4 or 6)
 * @returns {number} the rotation
 */
export function toolStartRotation(type, orientation) {
  if (type >= BuildingType.TempleComplexOsiris && type <= BuildingType.TempleComplexBast) return orientation;
  if (type >= BuildingType.ShrineOsiris && type <= BuildingType.ShrineGod9) return 1;
  switch (type) {
    case BuildingType.MudGatehouse: case BuildingType.BrickGatehouse: case BuildingType.Gatehouse:
    case BuildingType.MudGatehouseUp: case BuildingType.BrickGatehouseUp: case BuildingType.GatehouseUp:
    case BuildingType.TriumphalArch: return 1;
    default: return 0;
  }
}

/**
 * Whether a building may stand in the city only once and already does, or the recruiter total is taken (native
 * ScenarioForbids).
 * @param {Object} state city state with city and totalBuildings
 * @param {number} type building type
 * @returns {boolean} true when the site is refused
 */
function alreadyStands(state, type) {
  if (type === BuildingType.Recruiter) return (state.totalBuildings?.[BuildingType.Recruiter] ?? 0) !== 0;
  const field = UNIQUE_FIELDS.get(type);
  return field !== undefined && (state.city?.[field] ?? 0) !== 0;
}

/**
 * Judges the site of an ordinary building (native Building up to its draw).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {{x: number, y: number}} anchor top-left tile of the footprint (grid coordinates)
 * @param {number} type building type
 * @param {number} view view orientation in quarter turns, 0 to 3
 * @returns {{fits: boolean, cells: boolean[]}} whether the building picture is drawn, and per footprint tile in draw order
 *   whether its mask is green
 */
export function buildingGhostSite(state, grids, anchor, type, view) {
  const size = type === BuildingType.StorageYard ? YARD_SIDE : buildingSize(type);
  const cursor = waterGhostCursor(anchor.x, anchor.y, size, view);
  const map = mapTileOfGrid(cursor.x, cursor.y, state.gridStart ?? 0);
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  let refused = map.x < MAP_MARGIN || map.x - 1 + size >= width - MAP_MARGIN || map.y < MAP_MARGIN
    || map.y - 1 + size >= height - MAP_MARGIN;
  if (areaExists(grids, anchor.x, anchor.y, size, 1, TERRAIN_OUTSIDE_MAP)) refused = true;
  // The obelisks have no site requirement here; checkPlacement would test them as a monument.
  if (!OBELISKS.has(type) && !checkPlacement(grids, state, type, anchor.x, anchor.y).ok) refused = true;
  if (alreadyStands(state, type)) refused = true;
  const flooded = inactiveFloodTiles(state);
  const walkers = ensureTileChain(state)?.gridHeads ?? null;
  const onFloodplain = BUILDING_ON_FLOODPLAIN.has(type);
  let blocked = refused;
  let seenFlood = false;
  let seenDry = false;
  const tiles = [];
  for (let i = 0; i < size * size; i++) {
    const offset = sphinxGhostTile(view, i);
    const index = gridIndex(cursor.x + offset.dx, cursor.y + offset.dy);
    tiles.push(index);
    if (flooded.has(index)) {
      refused = true;
      blocked = true;
      continue;
    }
    const terrain = grids.terrain[index] ?? 0;
    if ((terrain & TERRAIN_FLOODPLAIN) !== 0) {
      if (seenDry || !onFloodplain) blocked = true;
      seenFlood = true;
    } else {
      if (seenFlood) blocked = true;
      seenDry = true;
    }
    let taken = terrain & ~TERRAIN_NOT_CLEAR_BITS;
    if (TOWERS.has(type)) taken &= ~TERRAIN_ANY_WALL;
    if (type === BuildingType.TriumphalArch || type === BuildingType.Plaza) taken &= ~TERRAIN_ROAD;
    else if (type === BuildingType.Roadblock) taken &= TERRAIN_BUILDING;
    if (taken !== 0 || (walkers?.[index] ?? 0) !== 0) blocked = true;
  }
  const first = tiles[0];
  const ground = grids.terrain[first] ?? 0;
  if (type === BuildingType.Plaza && ((ground & TERRAIN_ROAD) === 0 || !isBuildableTile(null, grids, first))) blocked = true;
  if (type === BuildingType.Roadblock && ((ground & TERRAIN_ROAD) === 0 || (ground & TERRAIN_FLOODPLAIN) !== 0
    || (grids.tileDirection?.[first] ?? 0) !== 0)) blocked = true;
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT) refused = true;
  const cells = tiles.map((index) => {
    const terrain = grids.terrain[index] ?? 0;
    if (refused || flooded.has(index) || (walkers?.[index] ?? 0) !== 0) return false;
    if (type === BuildingType.Plaza && !isBuildableTile(null, grids, index)) return false;
    return (terrain & ~TERRAIN_NOT_CLEAR_BITS) === 0 && ((terrain & TERRAIN_FLOODPLAIN) === 0 || onFloodplain);
  });
  return { fits: !refused && !blocked, cells };
}

/**
 * Picture of a building on a site that takes it (native Building picture choices).
 * @param {(group: number) => number | null} first first runtime image of a group
 * @param {Object} state city state with goalDefinitionIds and gridStart
 * @param {Object} grids city grids
 * @param {{x: number, y: number}} cursor cursor tile (grid coordinates)
 * @param {number} type building type
 * @returns {number | null} runtime image id, or null when the building draws no picture
 */
export function buildingGhostImage(first, state, grids, cursor, type) {
  if (type === BuildingType.ReedGatherer) return first(Group.ReedGatherer);
  if (type === BuildingType.CattleRanch) return first(Group.CattleRanch);
  if (type === BuildingType.HouseCrudeHut) return first(Group.VacantLot);
  if (isFarmType(type)) {
    // The native area starts at the cursor tile in every view.
    const flooded = inactiveFloodTiles(state);
    for (let i = 0; i < FARM_SIDE * FARM_SIDE; i++) {
      const index = gridIndex(cursor.x + (i % FARM_SIDE), cursor.y + Math.trunc(i / FARM_SIDE));
      if (!flooded.has(index) && (grids.terrain[index] & TERRAIN_FLOODPLAIN) === 0) continue;
      const base = first(Group.FloodplainFarm);
      const map = mapTileOfGrid(cursor.x, cursor.y, state.gridStart ?? 0);
      return base === null ? null : base + Math.trunc(areaQuality(state, map.x, map.y) / FERTILITY_STEP);
    }
    return first(Group.MeadowFarm);
  }
  if (OBELISKS.has(type)) {
    // Native pyramidChoice: the menu row of the obelisk, which is its goal slot in the scenario.
    const slot = (state.goalDefinitionIds ?? []).indexOf(OBELISKS.get(type));
    return slot < 0 ? null : first(Group.MonumentPartFirst + slot);
  }
  const row = TOOL_PICTURES.get(type);
  if (!row) return null;
  const base = first(row.group);
  return base === null ? null : base + row.offset;
}

/**
 * Preview of the road tool on its tile (native DrawRoad): the canal crossing or the plain road along its neighbours.
 * @param {Object} state city state
 * @param {Object} grids city grids with imageBases
 * @param {{x: number, y: number}} tile cursor tile (grid coordinates)
 * @param {(group: number) => number | null} first first runtime image of a group
 * @returns {number | null} the picture, or null when the tile refuses a road
 */
export function roadGhostImage(state, grids, tile, first) {
  const index = gridIndex(tile.x, tile.y);
  const terrain = grids.terrain[index] ?? 0;
  const objects = inactiveFloodTiles(state);
  if ((terrain & TERRAIN_FLOODPLAIN) !== 0 || objects.has(index)) {
    if (!canPlaceRoadOnCanalObject(grids, index, objects)) return null;
  }
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT || reachesOutside(state, tile)) return null;
  const taken = terrain & ~TERRAIN_NOT_CLEAR_BITS;
  if ((taken & TERRAIN_CANAL) !== 0) {
    const base = first(Group.Canal);
    if (base === null || !roadUnderCanal(grids, index)) return null;
    return base + canalWithRoadOffset(grids, index, base);
  }
  if (taken !== 0) return null;
  const base = first((grids.footprints[index] & FOOTPRINT_PLAZA) !== 0 ? Group.PavedRoad : Group.DirtRoad);
  if (base === null) return null;
  const road = (at) => (grids.terrain[at] & TERRAIN_ROAD) !== 0;
  const alongX = !road(index - MAP_SIDE) && !road(index + MAP_SIDE) && (road(index + 1) || road(index - 1));
  return base + (alongX ? 1 : 0);
}

/**
 * Offset of the bridge picture a road takes on a canal tile (native MapCanalWithRoadImage).
 * @param {Object} grids city grids
 * @param {number} index grid index of the canal tile
 * @param {number} base first image of the canal group
 * @returns {number} offset in the canal group
 */
export function canalWithRoadOffset(grids, index, base) {
  let offset = grids.images[index] - base;
  if (offset >= DRY_CANAL) offset -= DRY_CANAL;
  switch (offset) {
    case 0: case 7: case 9: case 15: case 17: case 19: case 42: case 44: case 46:
      return isBuildableTile(null, grids, index) ? 42 : 15;
    case 1: case 6: case 8: case 16: case 18: case 20: case 43: case 45: case 47:
      return isBuildableTile(null, grids, index) ? 43 : 16;
    case 21: case 28: case 30: case 36: case 38: case 40: return 36;
    case 22: case 27: case 29: case 37: case 39: case 41: return 16;
    default: return 1;
  }
}

/**
 * Whether a tile lies within three tiles of the diamond edge of the map (native MapGridSizeReachesOutside).
 * @param {Object} state city state with mapWidth and mapHeight
 * @param {{x: number, y: number}} tile grid tile
 * @returns {boolean} true near the edge
 */
function reachesOutside(state, tile) {
  return gridSizeReachesOutside(mapGridGeometry(state.mapWidth, state.mapHeight), tile.x, tile.y, MAP_MARGIN);
}

/**
 * Preview of the irrigation ditch tool on its tile (native DrawWell): the dry canal picture that joins its neighbours, or
 * the present picture of a plaza road. During a drag the ditch is laid on the grids already, so the cost of the drag
 * decides instead of the tile. A valid preview matches the channel table, which changes the selection of the program
 * (imageContextMatch.js) as the native preview does.
 * @param {Object} state city state
 * @param {Object} grids city grids with imageBases
 * @param {{x: number, y: number}} tile cursor tile (grid coordinates)
 * @param {(group: number) => number | null} first first runtime image of a group
 * @param {number | null} [dragCost] cost of the drag under way, null without one
 * @returns {number | null} the picture, or null when the tile refuses a canal
 */
export function ditchGhostImage(state, grids, tile, first, dragCost = null) {
  const index = gridIndex(tile.x, tile.y);
  const terrain = grids.terrain[index] ?? 0;
  const road = (terrain & TERRAIN_ROAD) !== 0;
  if (dragCost !== null) {
    if (dragCost === 0) return null;
  } else if (road ? !canPlaceCanalOnRoad(grids, state, index)
    : (terrain & ~TERRAIN_NOT_CLEAR_BITS) !== 0 || inactiveFloodTiles(state).has(index)) return null;
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT || reachesOutside(state, tile)) return null;
  const base = first(Group.Canal);
  if (base === null) return null;
  const selection = matchChannel(grids, state, index);
  if (road) {
    if (selection.recordValue === 0) selection.orientationOffset = (grids.terrain[index - MAP_SIDE] & TERRAIN_ROAD) === 0 ? 1 : 0;
    if ((grids.footprints[index] & FOOTPRINT_PLAZA) !== 0) return grids.images[index];
  }
  return base + selection.orientationOffset + DRY_CANAL;
}

/**
 * Draws the preview of an ordinary building, the road or the irrigation ditch.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, drawPlainImage: Function, viewTurn: number, tint: number}} renderer city renderer
 * @param {Object} state city state
 * @param {Object} grids city grids (images, terrain, footprints, imageBases, orientation)
 * @param {{x: number, y: number}} anchor top-left tile of the footprint (grid coordinates)
 * @param {number} type building type
 * @param {number | null} [dragCost] cost of the drag under way, null without one
 * @returns {void}
 */
export function drawBuildingGhost(ctx, renderer, state, grids, anchor, type, dragCost = null) {
  const first = (group) => renderer.groupRuntimeId(group);
  if (type === BuildingType.Road || type === BuildingType.IrrigationDitch) {
    const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
    const image = type === BuildingType.Road ? roadGhostImage(state, grids, anchor, first) : ditchGhostImage(state, grids, anchor, first, dragCost);
    if (image === null) return void drawMaskDiamond(ctx, sx, sy, false);
    renderer.tint = VALID_TINT;
    renderer.drawFootprintImage(image, sx - CORNER_X, sy - CORNER_Y);
    renderer.tint = 0;
    return;
  }
  const size = type === BuildingType.StorageYard ? YARD_SIDE : buildingSize(type);
  if (size === 0) return;
  const view = renderer.viewTurn;
  const cursor = waterGhostCursor(anchor.x, anchor.y, size, view);
  const { sx, sy } = renderer.tileCentre(cursor.x, cursor.y);
  const site = buildingGhostSite(state, grids, anchor, type, view);
  if (!site.fits) {
    site.cells.forEach((valid, i) => drawMaskDiamond(ctx, sx + PIXEL_OFFSETS[i][0], sy + PIXEL_OFFSETS[i][1], valid));
    return;
  }
  const plain = GROUP_ZERO_PICTURES.get(type);
  if (plain !== undefined) {
    // A square system picture is copied as it is (native ImageDrawSquare24), without the valid tint.
    if (plain !== 0) renderer.drawPlainImage(plain, sx - CORNER_X, sy - CORNER_Y);
    return;
  }
  const image = buildingGhostImage(first, state, grids, cursor, type);
  if (image === null) return;
  const left = sx - CORNER_X;
  const top = sy - CORNER_Y;
  renderer.tint = VALID_TINT;
  renderer.drawFootprintImage(image, left, top);
  if (YARDS.has(type)) {
    const roof = first(Group.StorageYard);
    const space = first(Group.StorageYardSpace);
    if (roof !== null) renderer.drawPlainImage(roof + YARD_ROOF_IMAGE, left + YARD_ROOF_X, top + YARD_ROOF_Y);
    if (space !== null) {
      for (let i = 1; i < YARD_SIDE * YARD_SIDE; i++) {
        renderer.drawFootprintImage(space, left + PIXEL_OFFSETS[i][0], top + PIXEL_OFFSETS[i][1]);
      }
    }
  }
  renderer.tint = 0;
}
