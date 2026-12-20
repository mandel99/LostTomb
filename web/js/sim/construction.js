/**
 * Building placement for the web port: the terrain and occupancy checks of the native construction commit,
 * and the writes that publish a building on the city grids (ConstructionCommit, BuildingConstructionAddToMap
 * and MapPlaceSurfaceSquare in the C reconstruction).
 *
 * Grids are a plain object { images, buildingIds, footprints, edges, terrain } of typed arrays, each
 * MAP_SIDE x MAP_SIDE, indexed by y * MAP_SIDE + x. Not ported yet: floodplain and meadow rules that need
 * per-tile flood data, the per-kind requirements (farms, wells, quarries, roads next to a building), the
 * canal and floodplain road images, the clear-land bridges and monuments, the wall and gatehouse strips, the venue plazas and the monument sites.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { roadImage } from "./buildingImages.js";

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

/** Terrain flag bit of a submerged road tile (native TerrainFlagSubmergedRoad). */
const TERRAIN_SUBMERGED_ROAD = 134217728;

/** Terrain flag bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;

/** Terrain flag bit of a water tile (native TerrainFlagWater); bridges are not ported, so such tiles are left alone. */
const TERRAIN_WATER = 4;

/** Terrain flag bit of a rock tile (native TerrainFlagRock); clear land leaves these alone. */
const TERRAIN_ROCK = 2;

/** Terrain flag bit of an elevation tile (native TerrainFlagElevation); clear land leaves these alone. */
const TERRAIN_ELEVATION = 512;

/** Terrain flag bit of a marshland tile (native TerrainFlagMarshland); clear land leaves these alone. */
const TERRAIN_MARSHLAND = 262144;

/** Terrain flag bit of a dune tile (native TerrainFlagDune); clear land leaves these alone. */
const TERRAIN_DUNE = 33554432;

/** Terrain flag bit of a monument floor (native TerrainFlagMonumentFloor); demolished as a building. */
const TERRAIN_MONUMENT_FLOOR = 1073741824;

/** Terrain bits that clear land does not remove: groundwater, meadow, well access, floodplain, irrigation, monument site. */
const TERRAIN_NOT_CLEAR_BITS = 128 | 2048 | 8192 | 65536 | 16777216 | 268435456;

/** Terrain bits kept when clear land removes a tile's content (native TerrainMaskKeptOnClear). */
const TERRAIN_KEPT_ON_CLEAR = 512 | 1024 | 128 | 2048 | 8192 | 65536 | 262144 | 16777216 | 33554432;

/** Footprint byte bits kept when a cleared tile is republished (native propertyFlags bits 4 to 6). */
const FOOTPRINT_KEPT_ON_CLEAR = 112;

/** Footprint byte bits kept when a demolished building's tiles are cleared (the top three bits). */
const FOOTPRINT_KEPT_ON_DEMOLISH = 224;

/** Building types that clear land never demolishes (native PreservedKind plus the protected forts, temples and pyramid). */
const PROTECTED_DEMOLITION_TYPES = new Set([
  BuildingType.BurningRuin, BuildingType.NativeHut, BuildingType.NativeMeeting, BuildingType.NativeCrops,
  BuildingType.MortuaryTemple, BuildingType.Causeway, BuildingType.ValleyTemple, BuildingType.PyramidEntryTile,
  BuildingType.Fort, BuildingType.FortGround, BuildingType.Pyramid,
  BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
  BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast, BuildingType.SubmenuTempleComplexes,
  BuildingType.TempleComplexGod5, BuildingType.TempleComplexGod6, BuildingType.TempleComplexGod7,
  BuildingType.TempleComplexGod8, BuildingType.TempleComplexGod9,
]);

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
 * Recomputes the road images of the road tiles in a rectangle (native MapRefreshRoadRegion): each road tile
 * gets its neighbour-based image and the draw flag. Tiles with a building or no road are left alone.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {object | null} context game context for the road image groups
 * @param {number} left first column
 * @param {number} top first row
 * @param {number} right last column
 * @param {number} bottom last row
 * @returns {void}
 */
function refreshRoadRegion(grids, context, left, top, right, bottom) {
  for (let y = Math.max(0, top); y <= Math.min(MAP_SIDE - 1, bottom); y++) {
    for (let x = Math.max(0, left); x <= Math.min(MAP_SIDE - 1, right); x++) {
      const index = gridIndex(x, y);
      if ((grids.terrain[index] & (TERRAIN_ROAD | TERRAIN_SUBMERGED_ROAD)) === 0) continue;
      if (grids.buildingIds[index] !== 0) continue;
      const image = roadImage(context, grids, x, y);
      if (image !== 0) grids.images[index] = image;
      grids.edges[index] |= DRAW_TILE_FLAG;
    }
  }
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
 * @param {object | null} [context] game context with imageTags and runtimeImages; without it the road images stay 0
 * @returns {{laid: number, skipped: number, cost: number}} counts of laid and skipped tiles and the charge
 */
export function placeRoadLine(grids, state, x0, y0, x1, y1, models, context = null) {
  const route = [];
  const step = x1 >= x0 ? 1 : -1;
  for (let x = x0; x !== x1 + step; x += step) route.push([x, y0]);
  const vstep = y1 >= y0 ? 1 : -1;
  for (let y = y0 + vstep; y !== y1 + vstep; y += vstep) route.push([x1, y]);
  const unit = models?.[BuildingType.Road]?.cost ?? 0;
  let laid = 0;
  let skipped = 0;
  let left = MAP_SIDE;
  let top = MAP_SIDE;
  let right = -1;
  let bottom = -1;
  for (const [x, y] of route) {
    if (!canPlaceRoadTile(grids, x, y)) {
      skipped++;
      continue;
    }
    const index = gridIndex(x, y);
    grids.terrain[index] = (grids.terrain[index] | TERRAIN_ROAD) >>> 0;
    laid++;
    left = Math.min(left, x);
    top = Math.min(top, y);
    right = Math.max(right, x);
    bottom = Math.max(bottom, y);
  }
  if (laid > 0) refreshRoadRegion(grids, context, left - 1, top - 1, right + 1, bottom + 1);
  const cost = laid * unit;
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  return { laid, skipped, cost };
}

/**
 * Clears the land of a rectangle like the native ClearLand tool (ConstructionDemolish): trees, rubble, roads,
 * gardens, walls and similar tiles lose their content; a building is demolished whole, its footprint emptied
 * and its record marked deleted by the player; rock, elevation, marshland, dunes, water and protected buildings
 * are left alone. Each cleared tile or demolished building counts once, and the cost is that count times the
 * ClearLand model cost, charged to the treasury. Cleared tiles get no image (the native refresh would restore
 * the ground image, which is not ported), and the road images around the rectangle are recomputed.
 * Not ported: bridges on water, canal bank bytes, population displacement, storages, ship and ferry queues,
 * pyramid and monument side effects.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state from createCityState (buildings, city, onEvent)
 * @param {number} x0 first corner column
 * @param {number} y0 first corner row
 * @param {number} x1 second corner column
 * @param {number} y1 second corner row
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @param {object | null} [context] game context with imageTags and runtimeImages for the road images
 * @returns {number} the cost charged for the cleared tiles and demolished buildings
 */
export function clearLand(grids, state, x0, y0, x1, y1, models, context = null) {
  const left = Math.max(0, Math.min(x0, x1));
  const right = Math.min(MAP_SIDE - 1, Math.max(x0, x1));
  const top = Math.max(0, Math.min(y0, y1));
  const bottom = Math.min(MAP_SIDE - 1, Math.max(y0, y1));
  let count = 0;
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) {
      const index = gridIndex(x, y);
      const flags = grids.terrain[index];
      const masked = (flags & ~TERRAIN_NOT_CLEAR_BITS) >>> 0;
      if ((masked & (TERRAIN_ROCK | TERRAIN_ELEVATION | TERRAIN_MARSHLAND | TERRAIN_DUNE)) !== 0) continue;
      if ((masked & (TERRAIN_BUILDING | TERRAIN_MONUMENT_FLOOR)) !== 0) {
        if (demolishBuildingAt(grids, state, grids.buildingIds[index])) count++;
        continue;
      }
      if (masked === 0 || (masked & TERRAIN_WATER) !== 0) continue;
      grids.terrain[index] = (flags & TERRAIN_KEPT_ON_CLEAR) >>> 0;
      if ((masked & TERRAIN_CANAL) === 0) {
        grids.footprints[index] &= FOOTPRINT_KEPT_ON_CLEAR;
        grids.edges[index] |= DRAW_TILE_FLAG;
        grids.images[index] = 0;
      }
      count++;
    }
  }
  refreshRoadRegion(grids, context, left - 1, top - 1, right + 1, bottom + 1);
  const unit = models?.[BuildingType.ClearLand]?.cost ?? 0;
  const cost = count * unit;
  state.city.treasury -= cost;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  return cost;
}

/**
 * Demolishes the building of one grid id for clear land: empties its whole footprint and marks its record
 * deleted by the player. Protected types, records already deleted and ids without a record are skipped.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object} state city state with the buildings records
 * @param {number} id building record index from the buildingIds grid (0 for none)
 * @returns {boolean} true when the building was demolished now
 */
function demolishBuildingAt(grids, state, id) {
  if (!id) return false;
  const record = state.buildings[id];
  if (!record || record.state === BuildingState.DeletedByPlayer) return false;
  if (PROTECTED_DEMOLITION_TYPES.has(record.buildingType)) return false;
  const size = Math.max(1, record.size ?? 1);
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const tx = record.x + col;
      const ty = record.y + row;
      if (tx < 0 || ty < 0 || tx >= MAP_SIDE || ty >= MAP_SIDE) continue;
      const index = gridIndex(tx, ty);
      if (grids.buildingIds[index] !== id) continue;
      grids.buildingIds[index] = 0;
      grids.terrain[index] = (grids.terrain[index] & ~TERRAIN_BUILDING) >>> 0;
      grids.footprints[index] &= FOOTPRINT_KEPT_ON_DEMOLISH;
      grids.edges[index] = 0;
      grids.images[index] = 0;
    }
  }
  record.state = BuildingState.DeletedByPlayer;
  return true;
}
