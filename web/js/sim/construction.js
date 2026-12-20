/**
 * Building placement for the web port: the terrain and occupancy checks of the native construction commit,
 * and the writes that publish a building on the city grids (ConstructionCommit, BuildingConstructionAddToMap
 * and MapPlaceSurfaceSquare in the C reconstruction).
 *
 * Grids are a plain object { images, buildingIds, footprints, edges, terrain } of typed arrays, each
 * MAP_SIDE x MAP_SIDE, indexed by y * MAP_SIDE + x. Not ported yet: floodplain and meadow rules that need
 * per-tile flood data, the per-kind requirements (farms, wells, quarries, roads next to a building), the
 * clear-land tool, the wall and gatehouse strips, the venue plazas and the monument sites.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";

/** Tiles kept clear at each map edge; native MapEmptyRectangleFits and MapGridSizeReachesOutside use 3. */
export const MAP_MARGIN = 3;

/** Largest footprint side stored in the low bits of the footprints grid (native propertyFlags, 2 to 6). */
const MAX_FOOTPRINT_SIDE = 6;

/** Footprint byte bits kept when a tile is republished (the native keeps the top three bits). */
const FOOTPRINT_KEPT_BITS = 224;

/** Edge flag on the corner tile from which a building's image is drawn (native edge flag 64). */
export const DRAW_TILE_FLAG = 64;

/** Terrain bits kept when a building is placed (native TerrainMaskKeptOnClear). */
const TERRAIN_KEPT_ON_BUILD = 50671232;

/** Terrain flag bit that marks a tile as holding a building (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;

/** Terrain flag bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;

/**
 * Terrain bits that block an ordinary building (native MapEmptyRectangleFits with mask all bits). The
 * floodplain bit is included, because the floodplain allowance is a per-type property not ported yet.
 */
export const BUILDING_BLOCKING_TERRAIN = 4278179711;

/** Terrain bits that block a road tile: trees, rocks, water, buildings, walls and canals. */
export const ROAD_BLOCKING_TERRAIN = 1 | 2 | 4 | 8 | 256 | 16384 | 4194304 | 8388608;

/** Treasury at or below which the city refuses construction (native WarningOutCredit, -5000). */
export const CREDIT_LIMIT = -5000;

/** Reasons returned by canPlace and placeBuilding when a placement is refused. */
export const PlacementReason = Object.freeze({
  unsupported: "unsupported",
  outsideMap: "outside-map",
  terrain: "terrain",
  occupied: "occupied",
  outOfCredit: "out-of-credit",
  noFreeRecord: "no-free-record",
});

/**
 * Footprint side in tiles of each building type, indexed by BuildingType (native
 * buildingAllocationDefinitions, first field; 0 for types that have no square footprint).
 */
const BUILDING_SIZES = Object.freeze([
  0, 0, 0, 0, 0, 1, 1, 2, 1, 0, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 1, 1,
  4, 2, 3, 4, 2, 3, 1, 1, 3, 1, 2, 3, 3, 3, 1, 2,
  0, 1, 3, 2, 0, 3, 4, 1, 3, 3, 2, 2, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 2, 4, 1, 1, 3, 3, 2, 3, 4, 5,
  2, 1, 1, 1, 0, 5, 2, 0, 1, 2, 2, 0, 1, 1, 4, 3,
  0, 0, 2, 1, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 2, 1, 1, 1, 1, 1, 0, 2, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 0, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 2, 2, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 0, 0,
  0, 2, 2, 2, 2, 2, 3, 2, 3, 4, 4, 4, 5, 6, 2, 4,
  3, 1, 3, 2, 3, 1, 1, 2, 2, 2, 2, 2, 2, 4, 2, 3,
  5, 5, 6, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 1, 1,
  3, 1, 6, 1, 1, 1, 1, 2, 2, 2, 0, 0, 0,
]);

/**
 * Returns the footprint side of a building type.
 * @param {number} type BuildingType value
 * @returns {number} side length in tiles, 0 when the type has no square footprint or is unknown
 */
export function buildingSize(type) {
  return BUILDING_SIZES[type] ?? 0;
}

/**
 * Returns the map tiles a building of this type covers when placed at (x, y), in row-major order, starting
 * from the placement tile; the drawn corner is the tile at row size-1, column 0.
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @returns {Array<{x: number, y: number}>} covered tiles, empty for types without a square footprint
 */
export function constructionTiles(type, x, y) {
  const size = buildingSize(type);
  const tiles = [];
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) tiles.push({ x: x + col, y: y + row });
  }
  return tiles;
}

/**
 * Checks that a square footprint of the given side lies inside the buildable map and clear of the
 * terrain and buildings that block construction.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} size footprint side in tiles
 * @param {number} x placement column
 * @param {number} y placement row
 * @returns {{ok: boolean, reason: string | null}} the result and the refusal reason
 */
function checkFootprint(grids, size, x, y) {
  const last = MAP_SIDE - MAP_MARGIN;
  if (x < MAP_MARGIN || y < MAP_MARGIN || x + size - 1 >= last || y + size - 1 >= last) {
    return { ok: false, reason: PlacementReason.outsideMap };
  }
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      if ((grids.terrain[index] & BUILDING_BLOCKING_TERRAIN) !== 0) return { ok: false, reason: PlacementReason.terrain };
      if (grids.buildingIds[index] !== 0) return { ok: false, reason: PlacementReason.occupied };
    }
  }
  return { ok: true, reason: null };
}

/**
 * Decides whether a building of the given type can be placed with its placement tile at (x, y), following
 * the native commit: the footprint must be inside the margin, free of buildings and free of blocking terrain.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @returns {{ok: boolean, reason: string | null}} ok when placeable; reason names the first failed check
 */
export function canPlace(grids, type, x, y) {
  const size = buildingSize(type);
  if (size === 0) return { ok: false, reason: PlacementReason.unsupported };
  return checkFootprint(grids, size, x, y);
}

/**
 * Places a building: checks the site, charges the treasury the model cost, takes the first free building
 * record and writes the building id, image, footprint, edges and terrain flag of every covered tile.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} type BuildingType value
 * @param {number} x placement column
 * @param {number} y placement row
 * @param {{[type: number]: {cost?: number, image?: number}}} models building models by BuildingType
 * @returns {{ok: boolean, reason: string | null, id: number, cost: number}} result; id is the record index
 */
export function placeBuilding(grids, state, type, x, y, models) {
  const check = canPlace(grids, type, x, y);
  if (!check.ok) return { ok: false, reason: check.reason, id: 0, cost: 0 };
  const city = state.city;
  if (city.treasury <= CREDIT_LIMIT) return { ok: false, reason: PlacementReason.outOfCredit, id: 0, cost: 0 };
  const record = state.buildings.find((b, i) => i > 0 && b.state === BuildingState.Unused);
  if (!record) return { ok: false, reason: PlacementReason.noFreeRecord, id: 0, cost: 0 };

  const size = buildingSize(type);
  const cost = models?.[type]?.cost ?? 0;
  const image = models?.[type]?.image ?? 0;
  const id = record.id;

  city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: city.treasury });

  Object.assign(record, {
    state: BuildingState.InUse,
    player: state.currentCity,
    size,
    houseSize: 0,
    x,
    y,
    gridOffset: gridIndex(x, y),
    buildingType: type,
    subtype: 0,
    housePopulation: 0,
  });

  const sideCode = size >= 2 && size <= MAX_FOOTPRINT_SIDE ? size - 1 : 0;
  const cornerIndex = gridIndex(x, y + size - 1);
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      grids.terrain[index] = ((grids.terrain[index] & TERRAIN_KEPT_ON_BUILD) | TERRAIN_BUILDING) >>> 0;
      grids.buildingIds[index] = id;
      grids.footprints[index] = (grids.footprints[index] & FOOTPRINT_KEPT_BITS) | sideCode;
      grids.images[index] = image;
      grids.edges[index] = index === cornerIndex ? DRAW_TILE_FLAG : 0;
    }
  }
  return { ok: true, reason: null, id, cost };
}

/**
 * Checks one road tile: it must be inside the margin, hold no building and have no blocking terrain.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when a road may be laid on the tile
 */
export function canPlaceRoadTile(grids, x, y) {
  const last = MAP_SIDE - MAP_MARGIN;
  if (x < MAP_MARGIN || y < MAP_MARGIN || x >= last || y >= last) return false;
  const index = gridIndex(x, y);
  if (grids.buildingIds[index] !== 0) return false;
  return (grids.terrain[index] & ROAD_BLOCKING_TERRAIN) === 0;
}

/**
 * Lays a dragged road from (x0, y0) to (x1, y1) along an L-shaped route: first along the row to the end
 * column, then along that column to the end row. Tiles that cannot take a road are skipped, and the cost
 * is charged per laid tile. The native route search is not ported, so the shape of longer routes may differ.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (city, onEvent)
 * @param {number} x0 start column
 * @param {number} y0 start row
 * @param {number} x1 end column
 * @param {number} y1 end row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{laid: number, skipped: number, cost: number}} counts of laid and skipped tiles and the charge
 */
export function placeRoadLine(grids, state, x0, y0, x1, y1, models) {
  const route = [];
  const step = x1 >= x0 ? 1 : -1;
  for (let x = x0; x !== x1 + step; x += step) route.push([x, y0]);
  const vstep = y1 >= y0 ? 1 : -1;
  for (let y = y0 + vstep; y !== y1 + vstep; y += vstep) route.push([x1, y]);
  const unit = models?.[BuildingType.Road]?.cost ?? 0;
  let laid = 0;
  let skipped = 0;
  for (const [x, y] of route) {
    if (!canPlaceRoadTile(grids, x, y)) {
      skipped++;
      continue;
    }
    const index = gridIndex(x, y);
    grids.terrain[index] = (grids.terrain[index] | TERRAIN_ROAD) >>> 0;
    laid++;
  }
  const cost = laid * unit;
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  return { laid, skipped, cost };
}
