/**
 * Construction preview painted into the city grids while the button is held (native ConstructionPreview of
 * game/building/ConstructionPreview.c with ConstructionMarkFootprint and GatehouseMarkConstruction). Roads, ditches, walls,
 * plazas, gardens and cleared land show the tiles as the commit would leave them; houses and single buildings mark their
 * tiles, which the ground pass draws as cleared land. A session starts from the map backup of the construction undo
 * (undoArming.js) and puts it back before every new paint, when the drag is cancelled and before the commit. The city does
 * not tick while a session is painted, so the backup stays current.
 */
import { MAP_SIDE, gridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { BuildingType, BuildMenuRow } from "./buildMenu.js";
import { buildingSize } from "./buildingSizes.js";
import { BUILDING_ON_FLOODPLAIN, CREDIT_LIMIT, TERRAIN_NOT_CLEAR_BITS, paintClearLand, refreshRoadRegion } from "./construction.js";
import { layRoute } from "./constructionDrag.js";
import { TERRAIN_FLOODPLAIN, TERRAIN_GROUNDWATER, TERRAIN_ROAD, regionCountReached } from "./constructionRequirements.js";
import { isFarmType } from "./farmTypes.js";
import { walkerTileSet } from "./freeTileSearch.js";
import { GATE_ORDER, GATE_PARTS } from "./gatehousePlacement.js";
import { refreshSurroundingEmpty } from "./surfaceImages.js";
import { isPaintType, paintRectangle } from "./surfacePaint.js";
import { isWallType, paintWallStrip } from "./wallPlacement.js";
import { setConstructionMarks } from "./waterLiftConnection.js";
import { floodLookup, waterOrientationSize2, waterOrientationSize3 } from "./waterLifts.js";

/** Effect sound slot of a demolition (SoundEffectInitialization.c, the dig sound). */
const DEMOLITION_SOUND = 2;
/** Tiles between a marked footprint and the edge of the map. */
const EDGE_TILES = 3;
/** Recruiters a city may have before the preview marks no more. */
const NO_RECRUITER = 0;
/** Tools that search a shore for a square of two and of three tiles, and hide the ghost on a free one. */
const SHORE_TWO = new Set([BuildingType.FishingWharf, BuildingType.WaterLift, BuildingType.TransportWharf, BuildingType.FerryLanding]);
const SHORE_THREE = new Set([BuildingType.Shipwright, BuildingType.Dock, BuildingType.WarshipWharf]);
/** Tools whose preview marks nothing: they keep their own ghost while the button is held. */
const UNMARKED = new Set([
  BuildingType.Road, BuildingType.IrrigationDitch, BuildingType.ClearLand, BuildMenuRow.WaterLiftTool,
  BuildingType.Bandstand, BuildingType.Booth, BuildingType.Pavilion, BuildingType.FestivalSquare,
  BuildingType.FortCharioteers, BuildingType.FortArchers, BuildingType.FortInfantry,
  BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth,
  BuildingType.TempleComplexBast, BuildingType.TempleComplexGod5, BuildingType.TempleComplexGod6, BuildingType.TempleComplexGod7,
  BuildingType.TempleComplexGod8, BuildingType.TempleComplexGod9, BuildingType.SmallBridge, BuildingType.LargeBridge, BuildingType.Sphinx, BuildingType.SunTemple,
  BuildingType.Mausoleum, BuildingType.AlexandriaLibrary, BuildingType.Caesareum, BuildingType.Lighthouse,
  BuildingType.SmallRoyalTomb, BuildingType.AbuSimbel, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb,
  BuildingType.GrandRoyalTomb, BuildingType.Pyramid,
  // The altar and the oracle have size 0: the native floodplain test of an empty area passes and ends the preview.
  BuildingType.TempleComplexAltar, BuildingType.TempleComplexOracle,
  // The tools with a rock, water, wall or groundwater requirement leave the native default case before it marks.
  BuildingType.StoneQuarry, BuildingType.SandstoneQuarry, BuildingType.LimestoneQuarry, BuildingType.GraniteQuarry,
  BuildingType.GemstoneMine, BuildingType.GoldMine, BuildingType.CopperMine, BuildingType.ClayPit,
  BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower, BuildingType.Well, BuildingType.WaterSupply,
]);
/** Tools that may be marked over a road, by the side of the marked square. */
const OVER_ROAD_SIDES = new Map([
  [BuildingType.TriumphalArch, 3], [BuildingType.MudGatehouse, 2], [BuildingType.BrickGatehouse, 2],
  [BuildingType.MudGatehouseUp, 2], [BuildingType.BrickGatehouseUp, 2], [BuildingType.SmallObelisk, 3],
  [BuildingType.LargeObelisk, 5], [BuildingType.Roadblock, 1],
]);
/** Storage yards mark three tiles a side. */
const YARD_SIDE = 3;
/** Tools of which a city has one, by the city field that stops the marks. */
const UNIQUE_FIELDS = new Map([
  [BuildingType.DistributionCenter, "distributionCenterPlaced"], [BuildingType.PersonalMansion, "mansionPlaced"],
  [BuildingType.FamilyMansion, "mansionPlaced"], [BuildingType.DynastyMansion, "mansionPlaced"],
  [BuildingType.VillagePalace, "palacePlaced"], [BuildingType.TownPalace, "palacePlaced"],
  [BuildingType.TaxCollector, "palacePlaced"], [BuildingType.TaxCollectorUp, "palacePlaced"],
  [BuildingType.VillagePalaceUp, "palacePlaced"], [BuildingType.TownPalaceUp, "palacePlaced"],
  [BuildingType.CityPalace, "palacePlaced"], [BuildingType.MilitaryAcademy, "militaryAcademyPlaced"],
]);
/** Mansions, which also need groundwater under the site before they are marked. */
const MANSIONS = new Set([BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion]);

/**
 * Tells whether a tool paints its result into the map during the drag.
 * @param {number} type BuildingType value
 * @returns {boolean} true for the road, the ditch, the walls, the plaza, the gardens and clear land
 */
export function isPaintedTool(type) {
  return type === BuildingType.Road || type === BuildingType.IrrigationDitch || type === BuildingType.ClearLand
    || isWallType(type) || isPaintType(type);
}

/**
 * Cost shown beside a preview: a city at its credit limit previews nothing (native ConstructionPreview returns with cost 0).
 * @param {Object} state city state
 * @param {number} cost cost of the drag
 * @returns {number} the shown cost
 */
export function previewCost(state, cost) {
  return (state.city?.treasury ?? 0) <= CREDIT_LIMIT ? 0 : cost;
}

/**
 * Starts a preview session.
 * @param {Object<string, ArrayLike<number>> | null} saved grid copies of the construction backup, null when it was skipped
 * @returns {{saved: Object | null, marked: Array<Object>, dirty: boolean}} the session
 */
export function openPreview(saved) {
  return { saved, marked: [], dirty: false };
}

/**
 * Puts the map back as it was before the paint: the grids of the backup and the records that clear land marked.
 * @param {{saved: Object | null, marked: Array<Object>, dirty: boolean} | null} session preview session
 * @param {Object} grids city grids
 * @returns {void}
 */
export function restorePreview(session, grids) {
  if (!session?.dirty) return;
  session.dirty = false;
  if (session.saved) {
    for (const [name, values] of Object.entries(session.saved)) grids[name]?.set(values);
  } else setConstructionMarks(grids);
  // The last mark goes first, so a record marked twice ends with its first values.
  for (const { record, state, demolitionMarked } of session.marked.reverse()) {
    record.state = state;
    if (demolitionMarked === undefined) delete record.demolitionMarked;
    else record.demolitionMarked = demolitionMarked;
  }
  session.marked = [];
}

/**
 * Paints the result of a painted tool on restored grids.
 * @param {{saved: Object | null, marked: Array<Object>, dirty: boolean}} session preview session
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {number} type tool of the drag
 * @param {{x: number, y: number}} from pressed cell in grid tiles
 * @param {{x: number, y: number}} to cell under the pointer in grid tiles
 * @param {{models?: Object, context?: object | null, republishVenues?: (state: Object) => void}} options building models, the
 *   game context for the images and the venue pass of clear land
 * @returns {void}
 */
export function paintPreview(session, state, grids, type, from, to, options) {
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT) return;
  const context = options.context ?? null;
  // Without a backup nothing could be put back, so nothing is painted.
  if (!session.saved) return;
  session.dirty = true;
  setConstructionMarks(grids);
  if (type === BuildingType.ClearLand) {
    session.marked = paintClearLand(grids, state, from, to, { roadContext: context, republishVenues: options.republishVenues });
  } else if (isWallType(type)) paintWallStrip(grids, state, type, from, to, options.models);
  else if (isPaintType(type)) paintRectangle(grids, state, context, type, from, to);
  else paintRoute(state, grids, type, from, to, context);
}

/**
 * Asks for the demolition sound of a clear land drag, once per frame while buildings are marked (native ConstructionDemolish
 * requests it for every building of every preview; the sound player drops a request while the file is still playing).
 * @param {{marked: Array<Object>} | null} session preview session
 * @param {Object} state city state with the soundEffect hook
 * @returns {void}
 */
export function requestPreviewSound(session, state) {
  if (session?.marked?.length) state.soundEffect?.(state, DEMOLITION_SOUND);
}

/**
 * Lays the route of a road or ditch drag with its images and the ground around each tile (native MapSetRoadTile and
 * MapSetCanalTile). A walk that fails keeps the tiles laid so far.
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {number} type Road or IrrigationDitch
 * @param {{x: number, y: number}} from pressed cell in grid tiles
 * @param {{x: number, y: number}} to cell under the pointer in grid tiles
 * @param {object | null} context game context for the images
 * @returns {void}
 */
function paintRoute(state, grids, type, from, to, context) {
  const { tiles } = layRoute(grids, state, type, from.x, from.y, to.x, to.y);
  if (tiles.length === 0) return;
  if (type === BuildingType.Road) {
    const columns = tiles.map((tile) => tile.x);
    const rows = tiles.map((tile) => tile.y);
    refreshRoadRegion(grids, context, Math.min(...columns) - 1, Math.min(...rows) - 1, Math.max(...columns) + 1, Math.max(...rows) + 1, state);
  }
  for (const { x, y } of tiles) {
    refreshSurroundingEmpty(grids, x - 1, y - 1, EDGE_TILES, context, grids.orientation ?? 0, state.flood?.lists, state);
  }
}

/**
 * Marks the tiles of a house rectangle, or of the single building under the pointer.
 * @param {{saved: Object | null, marked: Array<Object>, dirty: boolean}} session preview session
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {number} type tool of the drag
 * @param {{x: number, y: number}} tile cell under the pointer in grid tiles
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @param {Array<{x: number, y: number, valid: boolean}>} [houses] cells of a house drag
 * @returns {boolean} true when the site is accepted, which hides the ghost of this frame (native placementOk)
 */
export function markPreview(session, state, grids, type, tile, viewTurn, houses) {
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT) return false;
  if (type === BuildingType.HouseCrudeHut) {
    session.dirty = true;
    setConstructionMarks(grids, (houses ?? []).filter((cell) => cell.valid).map((cell) => gridIndex(cell.x, cell.y)));
    return false;
  }
  const site = singleSite(state, grids, type, tile, viewTurn);
  session.dirty = true;
  setConstructionMarks(grids, site.marks);
  return site.accepted;
}

/**
 * Finds the tiles a single building marks (native ConstructionPreview, the cases that mark a footprint or search a shore).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {number} type building tool
 * @param {{x: number, y: number}} tile cell under the pointer in grid tiles
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{accepted: boolean, marks: number[]}} whether the site is accepted, and the grid indexes to mark
 */
export function singleSite(state, grids, type, tile, viewTurn) {
  if (SHORE_TWO.has(type) || SHORE_THREE.has(type)) return { accepted: shoreAccepts(state, grids, type, tile, viewTurn), marks: [] };
  const refused = { accepted: false, marks: [] };
  if (UNMARKED.has(type) || isFarmType(type)) return refused;
  if (type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp) return gatehouseSite(state, grids, tile, viewTurn);
  const field = UNIQUE_FIELDS.get(type);
  if (field !== undefined && (state.city?.[field] ?? 0) !== 0) return refused;
  if (type === BuildingType.Recruiter && (state.totalBuildings?.[type] ?? 0) > NO_RECRUITER) return refused;
  const size = buildingSize(type);
  // The native count starts at the pointer cell in every view.
  if (MANSIONS.has(type) && !regionCountReached(grids, tile.x, tile.y, size, 0, TERRAIN_GROUNDWATER, 1)) return refused;
  const roadSide = OVER_ROAD_SIDES.get(type);
  if (type === BuildingType.Roadblock && (grids.terrain[gridIndex(tile.x, tile.y)] & TERRAIN_ROAD) === 0) return refused;
  if (roadSide !== undefined) return footprintSite(state, grids, roadSide, tile, viewTurn, TERRAIN_ROAD, false);
  const yard = type === BuildingType.StorageYard || type === BuildingType.StorageYardUp;
  return footprintSite(state, grids, yard ? YARD_SIDE : size, tile, viewTurn, 0, !yard && BUILDING_ON_FLOODPLAIN.has(type));
}

/**
 * Tests a square and lists its tiles (native ConstructionMarkFootprint): it keeps three tiles to the map edge, holds no
 * walker and no blocking terrain, and lies either wholly on the floodplain, where the building may stand there, or wholly
 * off it.
 * @param {Object} state city state with walkers, gridStart, mapWidth and mapHeight
 * @param {Object} grids city grids with terrain
 * @param {number} size side of the square
 * @param {{x: number, y: number}} tile corner of the square that faces the view, in grid tiles
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @param {number} ignored terrain bits that do not block
 * @param {boolean} floodplain whether the building may stand on the floodplain
 * @returns {{accepted: boolean, marks: number[]}} whether the square is free, and its grid indexes
 */
function footprintSite(state, grids, size, tile, viewTurn, ignored, floodplain) {
  const refused = { accepted: false, marks: [] };
  const corner = turnedCorner(tile, size, viewTurn);
  const map = mapTileOfGrid(corner.x, corner.y, state.gridStart ?? 0);
  if (map.x < EDGE_TILES || map.y < EDGE_TILES) return refused;
  if (size + map.x - 1 >= (state.mapWidth ?? MAP_SIDE) - EDGE_TILES) return refused;
  if (size + map.y - 1 >= (state.mapHeight ?? MAP_SIDE) - EDGE_TILES) return refused;
  const walkers = walkerTileSet(state, state.gridStart ?? 0);
  const marks = [];
  let seenFlood = false;
  let seenDry = false;
  for (let row = 0; row < size; row++) {
    for (let column = 0; column < size; column++) {
      const index = gridIndex(corner.x + column, corner.y + row);
      const flags = grids.terrain[index];
      if ((flags & TERRAIN_FLOODPLAIN) !== 0) {
        if (!floodplain || seenDry) return refused;
        seenFlood = true;
      } else {
        if (seenFlood) return refused;
        seenDry = true;
      }
      if ((flags & ~ignored & ~TERRAIN_NOT_CLEAR_BITS) !== 0 || walkers.has(index)) return refused;
      marks.push(index);
    }
  }
  return { accepted: true, marks };
}

/**
 * Top-left tile of a square whose corner facing the view is under the pointer (native RotatePoint).
 * @param {{x: number, y: number}} tile cell under the pointer in grid tiles
 * @param {number} size side of the square
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{x: number, y: number}} the top-left tile
 */
function turnedCorner(tile, size, viewTurn) {
  const step = size - 1;
  return {
    x: viewTurn === 1 || viewTurn === 2 ? tile.x - step : tile.x,
    y: viewTurn === 2 || viewTurn === 3 ? tile.y - step : tile.y,
  };
}

/**
 * Marks the four parts of a stone gatehouse, each on its own test (native GatehouseMarkConstruction). The part is moved to
 * the corner that faces the view, which the square test moves back.
 * @param {Object} state city state with buildRotation
 * @param {Object} grids city grids
 * @param {{x: number, y: number}} tile cell under the pointer in grid tiles
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{accepted: boolean, marks: number[]}} whether any part is free, and the grid indexes of the free parts
 */
function gatehouseSite(state, grids, tile, viewTurn) {
  const layout = state.buildRotation ?? 0;
  const result = { accepted: false, marks: [] };
  for (const slot of GATE_ORDER[layout]) {
    const part = GATE_PARTS[slot];
    let { x, y } = tile;
    if (layout === 0) {
      x += part.dx;
      y += part.dy;
    } else if (layout === 1) {
      x += part.dy;
      y += part.dx;
    }
    const step = part.size - 1;
    if (viewTurn === 1 || viewTurn === 2) x += step;
    if (viewTurn === 2 || viewTurn === 3) y += step;
    const site = footprintSite(state, grids, part.size, { x, y }, viewTurn, TERRAIN_ROAD, false);
    if (!site.accepted) continue;
    result.accepted = true;
    result.marks.push(...site.marks);
  }
  return result;
}

/**
 * Tells whether a waterside building finds a free shore under the pointer (native MapWaterDetermineOrientationSize2 and
 * Size3 with cost 0).
 * @param {Object} state city state with the flood lists, gridStart, mapWidth and mapHeight
 * @param {Object} grids city grids with terrain
 * @param {number} type building tool
 * @param {{x: number, y: number}} tile cell under the pointer in grid tiles
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {boolean} true for a free shore
 */
function shoreAccepts(state, grids, type, tile, viewTurn) {
  const three = SHORE_THREE.has(type);
  const corner = turnedCorner(tile, three ? 3 : 2, viewTurn);
  const map = mapTileOfGrid(corner.x, corner.y, state.gridStart ?? 0);
  const bounds = { x: map.x, y: map.y, width: state.mapWidth ?? MAP_SIDE, height: state.mapHeight ?? MAP_SIDE };
  const base = gridIndex(corner.x, corner.y);
  const flood = floodLookup(state);
  const found = three ? waterOrientationSize3(grids.terrain, base, bounds, flood, viewTurn * 2)
    : waterOrientationSize2(grids.terrain, base, bounds, flood, viewTurn * 2, false);
  return found.cost === 0;
}
