/**
 * Monument placement: the part tables, footprint tiles and site validity of the monument building types, and the
 * site registration that hands a placed monument to monuments.js. Ported from game/monuments/Placement.c
 * (MonumentPlacementCheck, CheckArea and the per-part tile predicates), the lighthouse part table of
 * game/monuments/ComplexMonumentTables.c and the sun temple part table of game/monuments/SunTempleParts.c with
 * its site rule (game/building/ConstructionSiteChecks.c SunTempleCanPlace and SiteArea). Native callers keep the
 * same tile order: parts in table order, rows then columns inside each square part.
 * Not ported yet: the mausoleum (its part table is re-described per orientation by game/monuments/MausoleumProjection.c),
 * the other monument families (Abu Simbel, Caesareum, Alexandria library, royal tombs, pyramids and mastabas with
 * the words of game/monuments/PyramidPlacementTables.c, obelisks, sphinx and temple complexes), their orientation
 * handling, and the stone of the families whose native cost is not a single amount.
 */
import { BuildingType } from "./buildMenu.js";
import { MonumentKind, createMonumentSite } from "./monuments.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";

/** Tiles from each map edge that a monument part may not reach (native MapGridSizeReachesOutside margin). */
export const MONUMENT_MARGIN = 3;

/** Terrain flag bits used by monument placement (native TerrainFlag values, written in decimal). */
export const MonumentTerrain = Object.freeze({
  tree: 1,
  rock: 2,
  building: 8,
  shrub: 16,
  groundwater: 128,
  meadow: 2048,
  wellAccess: 8192,
  irrigated: 16777216,
  monumentSite: 268435456,
  monumentRock: 536870912,
});

/** Native TerrainMaskPlacementBlocked: every bit except shrub, groundwater, meadow, well access and irrigation. */
export const PLACEMENT_BLOCKED_MASK = (~(
  MonumentTerrain.shrub | MonumentTerrain.groundwater | MonumentTerrain.meadow |
  MonumentTerrain.wellAccess | MonumentTerrain.irrigated
)) >>> 0;

/** Native TerrainMaskMonumentBlocked: the placement mask with trees allowed. */
export const MONUMENT_BLOCKED_MASK = (PLACEMENT_BLOCKED_MASK & ~MonumentTerrain.tree) >>> 0;

/**
 * Lighthouse part table (native lighthouseParts): part 0 is a 6-tile square at the anchor, part 1 a single tile
 * at offset (2, 6). Each entry is {dx, dy, size, kind}; kind 1 selects the free-tile test of part 1.
 */
export const LIGHTHOUSE_PARTS = Object.freeze([
  Object.freeze({ dx: 0, dy: 0, size: 6, kind: 0 }),
  Object.freeze({ dx: 2, dy: 6, size: 1, kind: 1 }),
]);

/** Stone the sun temple needs: 220 blocks of sandstone (native placement amount 22000, 100 units per block). */
export const SUN_TEMPLE_STONE = 220;

/**
 * Builds one frozen part record of a monument part table.
 * @param {number} dx column offset from the anchor
 * @param {number} dy row offset from the anchor
 * @param {number} size side of the square part in tiles
 * @param {number} kind native part kind (drawing code; placement tests do not read it for the sun temple)
 * @returns {Readonly<{dx: number, dy: number, size: number, kind: number}>} the part record
 */
function sunPart(dx, dy, size, kind) {
  return Object.freeze({ dx, dy, size, kind });
}

/**
 * Sun temple part table (native sunTempleParts, 100 square parts in table order): {dx, dy, size, kind}.
 * Every part is tested with the same site rule (native SunTempleCanPlace and SiteArea).
 */
export const SUN_TEMPLE_PARTS = Object.freeze([
  sunPart(-3, -8, 5, 0), sunPart(0, 0, 2, 1), sunPart(-1, 0, 1, 7), sunPart(2, 0, 1, 7),
  sunPart(-2, 0, 1, 7), sunPart(3, 0, 1, 7), sunPart(-3, 0, 1, 7), sunPart(-4, 0, 1, 7),
  sunPart(-5, 0, 1, 7), sunPart(4, 0, 1, 4), sunPart(-6, 0, 1, 5), sunPart(4, -1, 1, 6),
  sunPart(-6, -1, 1, 6), sunPart(4, -2, 1, 6), sunPart(-6, -2, 1, 6), sunPart(4, -3, 1, 6),
  sunPart(-6, -3, 1, 6), sunPart(4, -4, 1, 6), sunPart(-6, -4, 1, 6), sunPart(4, -5, 1, 6),
  sunPart(-6, -5, 1, 6), sunPart(4, -6, 1, 6), sunPart(-6, -6, 1, 6), sunPart(4, -7, 1, 6),
  sunPart(-6, -7, 1, 6), sunPart(4, -8, 1, 6), sunPart(-6, -8, 1, 6), sunPart(4, -9, 1, 3),
  sunPart(-6, -9, 1, 2), sunPart(3, -9, 1, 7), sunPart(-5, -9, 1, 7), sunPart(2, -9, 1, 7),
  sunPart(-4, -9, 1, 7), sunPart(1, -9, 1, 7), sunPart(-3, -9, 1, 7), sunPart(0, -9, 1, 7),
  sunPart(-2, -9, 1, 7), sunPart(-1, -9, 1, 7), sunPart(-4, -8, 1, 11), sunPart(-4, -6, 1, 11),
  sunPart(-4, -4, 1, 11), sunPart(2, -8, 1, 11), sunPart(2, -6, 1, 11), sunPart(2, -4, 1, 11),
  sunPart(-5, -8, 1, 8), sunPart(-5, -7, 1, 8), sunPart(-4, -7, 1, 10), sunPart(3, -8, 1, 8),
  sunPart(3, -7, 1, 8), sunPart(2, -7, 1, 10), sunPart(-5, -6, 1, 8), sunPart(-5, -5, 1, 8),
  sunPart(-4, -5, 1, 10), sunPart(3, -6, 1, 8), sunPart(3, -5, 1, 8), sunPart(2, -5, 1, 10),
  sunPart(-5, -4, 1, 8), sunPart(-5, -3, 1, 8), sunPart(-4, -3, 1, 8), sunPart(3, -4, 1, 8),
  sunPart(3, -3, 1, 8), sunPart(2, -3, 1, 8), sunPart(-3, -3, 1, 8), sunPart(-2, -3, 1, 8),
  sunPart(-1, -3, 1, 8), sunPart(0, -3, 1, 8), sunPart(-5, -2, 1, 8), sunPart(-4, -2, 1, 8),
  sunPart(-3, -2, 1, 8), sunPart(-2, -2, 1, 8), sunPart(-1, -2, 1, 8), sunPart(0, -2, 1, 8),
  sunPart(2, -2, 1, 8), sunPart(3, -2, 1, 8), sunPart(3, -1, 1, 8), sunPart(2, -1, 1, 8),
  sunPart(-5, -1, 1, 8), sunPart(-4, -1, 1, 8), sunPart(-3, -1, 1, 8), sunPart(-2, -1, 1, 8),
  sunPart(-1, -1, 1, 8), sunPart(0, -1, 1, 8), sunPart(1, -3, 1, 9), sunPart(1, -2, 1, 9),
  sunPart(1, -1, 1, 9), sunPart(0, 2, 1, 9), sunPart(1, 2, 1, 9), sunPart(0, 3, 1, 9),
  sunPart(1, 3, 1, 9), sunPart(0, 4, 1, 9), sunPart(1, 4, 1, 9), sunPart(0, 5, 1, 9),
  sunPart(1, 5, 1, 9), sunPart(0, 6, 1, 9), sunPart(1, 6, 1, 9), sunPart(0, 7, 1, 9),
  sunPart(1, 7, 1, 9), sunPart(0, 8, 1, 9), sunPart(1, 8, 1, 9), sunPart(-1, 9, 3, 12),
]);

/**
 * Tells whether one tile of a monument site is free of the monument blocking bits (native SiteArea, used by the
 * sun temple and the mausoleum: TerrainMaskMonumentBlocked, which lets trees through).
 * @param {number} terrain terrain word of the tile
 * @returns {boolean} true when the tile is free for a monument site
 */
export function monumentSiteTileIsFree(terrain) {
  return (terrain & MONUMENT_BLOCKED_MASK) === 0;
}

/**
 * Tells whether one tile of a generic monument part may be used: no blocking bit is set (native MonumentTileIsFree).
 * @param {number} terrain terrain word of the tile
 * @returns {boolean} true when the tile is free
 */
export function monumentTileIsFree(terrain) {
  return (terrain & PLACEMENT_BLOCKED_MASK) === 0;
}

/**
 * Lighthouse tile test (native LighthouseTileIsFree): the tower tile must be free, and the rest of the lighthouse
 * must sit on rock with no other blocking bit.
 * @param {number} terrain terrain word of the tile
 * @param {number} partKind the kind field of the part (0 for the rock base, 1 for the tower tile)
 * @returns {boolean} true when the tile passes
 */
export function lighthouseTileIsFree(terrain, partKind) {
  const bits = terrain & PLACEMENT_BLOCKED_MASK;
  return partKind === 1 ? bits === 0 : bits === MonumentTerrain.rock;
}

/**
 * Monument definitions by BuildingType: the site kind, the part table, the tile test of each part and, when the
 * native cost is known, the stone the monument needs (stoneNeeded).
 */
const MONUMENT_DEFINITIONS = Object.freeze({
  [BuildingType.Lighthouse]: Object.freeze({
    kind: MonumentKind.lighthouse,
    parts: LIGHTHOUSE_PARTS,
    tileTest: lighthouseTileIsFree,
  }),
  [BuildingType.SunTemple]: Object.freeze({
    kind: MonumentKind.sunTemple,
    parts: SUN_TEMPLE_PARTS,
    tileTest: monumentSiteTileIsFree,
    stoneNeeded: SUN_TEMPLE_STONE,
  }),
});

/**
 * Returns the definition of a monument building type.
 * @param {number} type BuildingType value
 * @returns {{kind: string, parts: ReadonlyArray<{dx: number, dy: number, size: number, kind: number}>, tileTest: Function, stoneNeeded?: number} | null}
 *   the definition, or null when the type is not a monument placed through this module
 */
export function monumentDefinition(type) {
  return MONUMENT_DEFINITIONS[type] ?? null;
}

/**
 * Tells whether a building type is placed as a monument (its footprint is its part table, not a square).
 * @param {number} type BuildingType value
 * @returns {boolean} true for the monument types of this module
 */
export function isMonumentPlacementType(type) {
  return monumentDefinition(type) !== null;
}

/**
 * Returns the footprint of a monument at an anchor tile, part by part, in native order. Monuments without an
 * orientation in native code (the lighthouse) ignore the orientation argument.
 * @param {number} type BuildingType value of a monument
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @param {number} [orientation] view orientation 0..3, unused by the monuments ported so far
 * @returns {Array<{kind: number, size: number, tiles: Array<{x: number, y: number}>}>} parts with their square tiles,
 *   empty for types that are not monuments
 */
export function monumentFootprint(type, x, y, orientation = 0) {
  const def = monumentDefinition(type);
  if (!def) return [];
  return def.parts.map((part) => {
    const tiles = [];
    for (let row = 0; row < part.size; row++) {
      for (let col = 0; col < part.size; col++) tiles.push({ x: x + part.dx + col, y: y + part.dy + row });
    }
    return { kind: part.kind, size: part.size, tiles };
  });
}

/**
 * Checks whether a monument can stand with its anchor at (x, y): every tile of every part must lie inside the
 * margin and pass the tile test of its part (native MonumentPlacementCheck). A monument covers no building ids
 * of its own, so buildings are refused through their terrain bits.
 * @param {Object} grids grid object { terrain } (terrain is the per-tile flag word array)
 * @param {number} type BuildingType value of a monument
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @param {number} [orientation] view orientation 0..3, unused by the monuments ported so far
 * @returns {{ok: boolean, reason: string | null}} ok when placeable; reason is "unsupported", "outside-map" or
 *   "terrain" (the first failed tile)
 */
export function checkMonumentSite(grids, type, x, y, orientation = 0) {
  const def = monumentDefinition(type);
  if (!def) return { ok: false, reason: "unsupported" };
  const last = MAP_SIDE - MONUMENT_MARGIN;
  for (const part of monumentFootprint(type, x, y, orientation)) {
    for (const tile of part.tiles) {
      if (tile.x < MONUMENT_MARGIN || tile.y < MONUMENT_MARGIN || tile.x >= last || tile.y >= last) {
        return { ok: false, reason: "outside-map" };
      }
      if (!def.tileTest(grids.terrain[gridIndex(tile.x, tile.y)], part.kind)) return { ok: false, reason: "terrain" };
    }
  }
  return { ok: true, reason: null };
}

/**
 * Registers a placed monument as a site in state.monumentSites (see monuments.js). The stone the monument needs is
 * taken from models[type].stoneNeeded, because the part tables carry no stone count; without it no site is made.
 * @param {Object} state city state with monumentSites (created when missing)
 * @param {number} type BuildingType value of a monument
 * @param {number} buildingId id of the monument's building record
 * @param {{[type: number]: {stoneNeeded?: number}} | null} [models] building models by BuildingType
 * @returns {Object | null} the new site, or null when the type is not a monument or no stone count is given
 */
export function registerMonumentSite(state, type, buildingId, models = null) {
  const def = monumentDefinition(type);
  const stone = models?.[type]?.stoneNeeded ?? def?.stoneNeeded ?? 0;
  if (!def || !(stone > 0)) return null;
  const site = createMonumentSite(buildingId, def.kind, stone);
  state.monumentSites ??= [];
  state.monumentSites.push(site);
  return site;
}
