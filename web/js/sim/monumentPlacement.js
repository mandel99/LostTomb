/**
 * Monument placement: the part tables, footprint tiles and site validity of the monument building types, and the
 * site registration that hands a placed monument to monuments.js. Ported from game/monuments/Placement.c
 * (MonumentPlacementCheck, CheckArea and the per-part tile predicates), the lighthouse part table of
 * game/monuments/ComplexMonumentTables.c and the sun temple part table of game/monuments/SunTempleParts.c with
 * its site rule (game/building/ConstructionSiteChecks.c SunTempleCanPlace and SiteArea). Native callers keep the
 * same tile order: parts in table order, rows then columns inside each square part.
 * The small and large obelisks (native ConstructionCommit obelisk case: one square part of 3 or 5 tiles, the
 * floodplain-free terrain mask, and the granite withdrawn once at placement, which is no site stone).
 * The granite stock check and withdrawal and the one-obelisk-at-a-time rule (native ObeliskFirstUnfinished) are here.
 * Pyramids and mastabas are in pyramidPlacement.js (preview, tables, site registration).
 * The mausoleum part table is re-described per view and orientation (mausoleumParts.js, native MausoleumPartDescribe).
 * The royal tomb site rule (native RoyalTombPlacementCheck) is royalTombSiteCheck below; the tomb part tables come
 * from the startup projection (projectionRecords.js, royalTombPartTable), and the four royal tomb types are registered.
 * Abu Simbel and Caesareum use their seeded part tables (monumentPartTable) and no stone cost (native AbuSimbelCanPlace
 * and CaesareumCanPlace withdraw nothing). Caesareum uses the generic part tile test (native MonumentTileIsFree); Abu
 * Simbel uses its own tile test with the special part of kind 9 (native AbuSimbelTileIsFree).
 * The sphinx site is sphinxPlacement.js and the temple complex site templeComplexPlacement.js.
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { obeliskFirstUnfinished } from "./obeliskWork.js";
import { yardStockOf, withdrawFromYards } from "./storage.js";
import { undoRecordOf } from "./undoArming.js";
import { MonumentKind, createMonumentSite } from "./monuments.js";
import { MAUSOLEUM_PART_ROWS, MAUSOLEUM_STONE, mausoleumParts } from "./mausoleumParts.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { mapGridGeometry, gridSizeReachesOutside } from "./mapGeometry.js";
import { ROYAL_TOMB_SPECIAL_PART, monumentPartTable, royalTombPartTable } from "./projectionRecords.js";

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
 * Builds one frozen square part of a monument part table, anchored at its top-left tile (native footprint of
 * MapEmptyRectangleFits, which starts at the anchor tile).
 * @param {number} size side of the square in tiles
 * @returns {Readonly<{dx: number, dy: number, size: number, kind: number}>} the part record at the anchor
 */
function squarePart(size) {
  return Object.freeze({ dx: 0, dy: 0, size, kind: 0 });
}

/**
 * Monument definition of one royal tomb: its startup part table and its special part index. The tomb has no stone
 * cost in the part tables, so placement needs none, and its site is checked by royalTombSiteCheck.
 * @param {"small" | "medium" | "large" | "grand"} tomb royal tomb name
 * @returns {Object} frozen definition with kind, parts and specialPart
 */
function royalTombDefinition(tomb) {
  return Object.freeze({
    kind: MonumentKind.royalTomb,
    parts: royalTombPartTable(tomb),
    specialPart: ROYAL_TOMB_SPECIAL_PART[tomb],
  });
}

/** Small obelisk part table (native footprint 3 tiles): one square part. */
export const SMALL_OBELISK_PARTS = Object.freeze([squarePart(3)]);

/** Large obelisk part table (native footprint 5 tiles): one square part. */
export const LARGE_OBELISK_PARTS = Object.freeze([squarePart(5)]);

/**
 * Terrain bits that block an obelisk tile: every bit except groundwater, meadow, well access and irrigation, so
 * shrub, the floodplain bit and the monument site bit block too (the native mask with allowFloodplain off). Written
 * in decimal, as the rest of this module.
 */
export const OBELISK_BLOCKED_MASK = 4278179711;

/**
 * Alexandria library part table (native librarySeeds, 25 parts in table order): {dx, dy, size, kind}. The size of
 * each part is its width in tiles: the native LibraryEntranceDefinition reads it as the first word of the part
 * (preservedWord2 of the projection record), and LibraryWorkTile takes its centre from it before stage 3.
 */
export const LIBRARY_PARTS = Object.freeze([
  sunPart(-3, -4, 1, 23), sunPart(2, -4, 1, 24), sunPart(-3, -3, 6, 0), sunPart(-2, 3, 4, 1), sunPart(-2, -7, 4, 2),
  sunPart(-3, 3, 1, 7), sunPart(2, 3, 1, 8), sunPart(-4, -2, 1, 17), sunPart(3, -2, 1, 18), sunPart(-5, -1, 2, 13),
  sunPart(3, -1, 2, 14), sunPart(-4, 1, 1, 10), sunPart(3, 1, 1, 11), sunPart(-5, 4, 3, 3), sunPart(2, 4, 3, 4),
  sunPart(-5, -7, 3, 21), sunPart(2, -7, 3, 22), sunPart(3, 2, 2, 6), sunPart(-5, 2, 2, 5), sunPart(-5, -4, 2, 19),
  sunPart(3, -4, 2, 20), sunPart(-5, 1, 1, 9), sunPart(4, 1, 1, 12), sunPart(-5, -2, 1, 15), sunPart(4, -2, 1, 16),
]);

/** Library part width per subtype (the size of each LIBRARY_PARTS row), for libraryWorkTile before stage 3. */
export const LIBRARY_PART_WIDTHS = Object.freeze(LIBRARY_PARTS.map((part) => part.size));

/** Papyrus a scroll library withdraws at placement (native amount 500, in stored units: 100 to a load). */
export const LIBRARY_PAPYRUS = 500;

/** Granite the small obelisk withdraws at placement: 100 blocks (native amount 10000, in stored units: 100 to a block). */
export const SMALL_OBELISK_STONE = 10000;

/** Granite the large obelisk withdraws at placement: 200 blocks (native amount 20000, in stored units). */
export const LARGE_OBELISK_STONE = 20000;

/** Sandstone the sun temple and the mausoleum withdraw at placement: 220 and 240 blocks (native specialResource amounts). */
export const SUN_TEMPLE_SANDSTONE = 22000;
export const MAUSOLEUM_SANDSTONE = 24000;

/**
 * Goods each building type takes from the storage yards when it is placed (native ConstructionCommit: the library and
 * obelisk branch and the specialResource label), in stored units.
 */
export const PLACEMENT_GOODS = Object.freeze({
  [BuildingType.Library]: Object.freeze({ resource: ResourceId.Papyrus, amount: LIBRARY_PAPYRUS }),
  [BuildingType.SmallObelisk]: Object.freeze({ resource: ResourceId.Granite, amount: SMALL_OBELISK_STONE }),
  [BuildingType.LargeObelisk]: Object.freeze({ resource: ResourceId.Granite, amount: LARGE_OBELISK_STONE }),
  [BuildingType.SunTemple]: Object.freeze({ resource: ResourceId.Sandstone, amount: SUN_TEMPLE_SANDSTONE }),
  [BuildingType.Mausoleum]: Object.freeze({ resource: ResourceId.Sandstone, amount: MAUSOLEUM_SANDSTONE }),
});

/**
 * Tells whether one tile of an obelisk is free (native MapEmptyRectangleFits with the obelisk mask, floodplain off).
 * @param {number} terrain terrain word of the tile
 * @returns {boolean} true when no obelisk-blocking bit is set
 */
export function obeliskTileIsFree(terrain) {
  return (terrain & OBELISK_BLOCKED_MASK) === 0;
}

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

/** Part kind of the special piece of Abu Simbel, the one that needs a free tile (native AbuSimbelTileIsFree). */
export const ABU_SIMBEL_SPECIAL_KIND = 9;

/**
 * Abu Simbel tile test (native AbuSimbelTileIsFree, the special-part test of the seeded monument): the special part
 * (kind 9) needs a tile with no placement blocking bit; every other part needs monument rock with no other bit.
 * @param {number} terrain terrain word of the tile
 * @param {number} partKind the kind field of the part
 * @returns {boolean} true when the tile passes
 */
export function abuSimbelTileIsFree(terrain, partKind) {
  const bits = terrain & PLACEMENT_BLOCKED_MASK;
  return partKind === ABU_SIMBEL_SPECIAL_KIND ? bits === 0 : bits === ROYAL_ROCK_BITS;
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
 * Part list of a monument definition for an orientation: the mausoleum re-describes its table per orientation, the
 * other monuments use their fixed table.
 * @param {{parts: ReadonlyArray<Object>, describeParts?: Function}} def monument definition
 * @param {number} orientation native view orientation
 * @returns {ReadonlyArray<{dx: number, dy: number, size: number, kind: number}>} the parts to place
 */
function partsOf(def, orientation) {
  return def.describeParts ? def.describeParts(orientation) : def.parts;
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
  [BuildingType.AlexandriaLibrary]: Object.freeze({
    kind: MonumentKind.library,
    parts: LIBRARY_PARTS,
    tileTest: monumentTileIsFree,
  }),
  [BuildingType.SunTemple]: Object.freeze({
    kind: MonumentKind.sunTemple,
    parts: SUN_TEMPLE_PARTS,
    tileTest: monumentSiteTileIsFree,
    stoneNeeded: SUN_TEMPLE_STONE,
  }),
  [BuildingType.Mausoleum]: Object.freeze({
    kind: MonumentKind.mausoleum,
    parts: Object.freeze(MAUSOLEUM_PART_ROWS.map(([dx, dy, size, kind]) => Object.freeze({ dx, dy, size, kind }))),
    describeParts: (orientation) => mausoleumParts(orientation, orientation),
    tileTest: monumentSiteTileIsFree,
    stoneNeeded: MAUSOLEUM_STONE,
  }),
  [BuildingType.AbuSimbel]: Object.freeze({
    kind: MonumentKind.abuSimbel,
    parts: monumentPartTable("abuSimbel"),
    tileTest: abuSimbelTileIsFree,
  }),
  [BuildingType.Caesareum]: Object.freeze({
    kind: MonumentKind.caesareum,
    parts: monumentPartTable("caesareum"),
    tileTest: monumentTileIsFree,
  }),
  [BuildingType.SmallRoyalTomb]: royalTombDefinition("small"),
  [BuildingType.MediumRoyalTomb]: royalTombDefinition("medium"),
  [BuildingType.LargeRoyalTomb]: royalTombDefinition("large"),
  [BuildingType.GrandRoyalTomb]: royalTombDefinition("grand"),
  [BuildingType.SmallObelisk]: Object.freeze({
    kind: MonumentKind.obelisk,
    parts: SMALL_OBELISK_PARTS,
    tileTest: obeliskTileIsFree,
  }),
  [BuildingType.LargeObelisk]: Object.freeze({
    kind: MonumentKind.obelisk,
    parts: LARGE_OBELISK_PARTS,
    tileTest: obeliskTileIsFree,
  }),
});

/** Monument rock bits of a royal tomb tile (native TerrainMaskMonumentRock: rock and monument rock). */
const ROYAL_ROCK_BITS = MonumentTerrain.rock | MonumentTerrain.monumentRock;

/** Grid steps from the special part's anchor to its four probe tiles: up, down, left, right (native neighbour order). */
const ROYAL_PROBE_STEPS = Object.freeze([-MAP_SIDE, MAP_SIDE, -1, 1]);

/**
 * Royal tomb tile test (native RoyalTombTerrainAllowed): the special part needs a tile with no placement-blocking
 * bit; every other part needs the monument rock bits and nothing else blocking.
 * @param {number} terrain terrain word of the tile
 * @param {number} part index of the tomb part the tile belongs to
 * @param {number} specialPart index of the special part of the tomb
 * @returns {boolean} true when the tile passes
 */
export function royalTombTileIsAllowed(terrain, part, specialPart) {
  const bits = terrain & PLACEMENT_BLOCKED_MASK;
  return part === specialPart ? bits === 0 : bits === ROYAL_ROCK_BITS;
}

/**
 * Playable diamond of the city map for the monument site checks.
 * @param {{mapWidth?: number, mapHeight?: number}|null|undefined} state city state with the map size
 * @returns {Object | null} diamond bounds, or null when the state holds no map size
 */
export function monumentSiteGeometry(state) {
  return state?.mapWidth ? mapGridGeometry(state.mapWidth, state.mapHeight ?? state.mapWidth) : null;
}

/**
 * Tells whether a monument tile is too close to the map edge (the MapGridSizeReachesOutside test of CheckArea, size 3).
 * @param {Object | null} geometry playable diamond, or null for the plain grid margin
 * @param {number} x grid column
 * @param {number} y grid row
 * @returns {boolean} true when the tile is refused
 */
function tileReachesOutside(geometry, x, y) {
  const last = MAP_SIDE - MONUMENT_MARGIN;
  if (x < MONUMENT_MARGIN || y < MONUMENT_MARGIN || x >= last || y >= last) return true;
  return geometry !== null && gridSizeReachesOutside(geometry, x, y, MONUMENT_MARGIN);
}

/**
 * Checks the square of one tomb part (native CheckArea): every tile lies inside the margin and passes the test.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain words
 * @param {{size: number}} part part with its square side
 * @param {number} x anchor column of the part
 * @param {number} y anchor row of the part
 * @param {(terrain: number) => boolean} test tile test of the part
 * @param {Object | null} geometry playable diamond (mapGridGeometry), or null for the plain grid margin
 * @returns {string | null} null when every tile passes, else "outside-map" or "terrain" (the first failed tile)
 */
function partSquareReason(grids, part, x, y, test, geometry) {
  for (let row = 0; row < part.size; row++) {
    for (let col = 0; col < part.size; col++) {
      const tx = x + col;
      const ty = y + row;
      if (tileReachesOutside(geometry, tx, ty)) return "outside-map";
      if (!test(grids.terrain[gridIndex(tx, ty)])) return "terrain";
    }
  }
  return null;
}

/**
 * Checks whether a royal tomb can stand with its anchor at (x, y) (native RoyalTombPlacementCheck). The special part
 * passes when one of the four tiles around its anchor (up, down, left, right) passes the special tile test. Every
 * part then passes its square check.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain words
 * @param {ReadonlyArray<{dx: number, dy: number, size: number}>} parts tomb part table in native order
 * @param {number} specialPart index of the special part
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @param {Object | null} [geometry] playable diamond (mapGridGeometry), or null for the plain grid margin
 * @returns {{ok: boolean, reason: string | null}} ok when placeable; reason is "outside-map" or "terrain"
 */
export function royalTombSiteCheck(grids, parts, specialPart, x, y, geometry = null) {
  for (let index = 0; index < parts.length; index++) {
    const part = parts[index];
    const px = x + part.dx;
    const py = y + part.dy;
    const test = (terrain) => royalTombTileIsAllowed(terrain, index, specialPart);
    if (index === specialPart) {
      const centre = gridIndex(px, py);
      const touches = ROYAL_PROBE_STEPS.some((step) => test(grids.terrain[centre + step]));
      if (!touches) return { ok: false, reason: "terrain" };
    }
    const reason = partSquareReason(grids, part, px, py, test, geometry);
    if (reason) return { ok: false, reason };
  }
  return { ok: true, reason: null };
}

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
 * The parts of a monument as placed in a view (the mausoleum re-describes its parts per view).
 * @param {number} type BuildingType value of a monument
 * @param {number} orientation native view orientation
 * @returns {ReadonlyArray<{dx: number, dy: number, size: number, kind: number}>} the parts, empty for other types
 */
export function monumentParts(type, orientation) {
  const def = monumentDefinition(type);
  return def ? partsOf(def, orientation) : [];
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
 * @param {number} [orientation] view orientation (native orientation value); used by the mausoleum only
 * @returns {Array<{kind: number, size: number, tiles: Array<{x: number, y: number}>}>} parts with their square tiles,
 *   empty for types that are not monuments
 */
export function monumentFootprint(type, x, y, orientation = 0) {
  const def = monumentDefinition(type);
  if (!def) return [];
  return partsOf(def, orientation).map((part) => {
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
 * @param {number} [orientation] view orientation (native orientation value); used by the mausoleum only
 * @param {Object | null} [geometry] playable diamond (monumentSiteGeometry), or null for the plain grid margin
 * @returns {{ok: boolean, reason: string | null}} ok when placeable; reason is "unsupported", "outside-map" or
 *   "terrain" (the first failed tile)
 */
export function checkMonumentSite(grids, type, x, y, orientation = 0, geometry = null) {
  const def = monumentDefinition(type);
  if (!def) return { ok: false, reason: "unsupported" };
  if (def.specialPart !== undefined) return royalTombSiteCheck(grids, def.parts, def.specialPart, x, y, geometry);
  for (const part of monumentFootprint(type, x, y, orientation)) {
    for (const tile of part.tiles) {
      if (tileReachesOutside(geometry, tile.x, tile.y)) {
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

/**
 * Tells whether the city's stored goods cover what a building takes at placement (native ConstructionCommit: less than the
 * amount refuses the placement). Types without such goods always pass.
 * @param {Object | null} state city state with buildings and city, or null to skip the check
 * @param {number} type BuildingType value
 * @returns {boolean} true when the goods cover the amount or none is taken
 */
export function monumentStockCovers(state, type) {
  const goods = PLACEMENT_GOODS[type];
  if (!goods || !state?.buildings) return true;
  return yardStockOf(state, goods.resource) >= goods.amount;
}

/**
 * Takes the goods of a building at placement from the storage yards (native WithdrawCity) and counts them in the undo costs,
 * which an undo puts back into storage.
 * @param {Object} state city state with buildings and city
 * @param {number} type BuildingType value
 * @returns {number} the goods withdrawn, 0 when the type takes none
 */
export function withdrawMonumentStone(state, type) {
  const goods = PLACEMENT_GOODS[type];
  if (!goods || !state?.buildings) return 0;
  undoRecordOf(state).costs[goods.resource] += goods.amount;
  return withdrawFromYards(state, goods.resource, goods.amount);
}

/**
 * Tells whether placing an obelisk is refused by the one-obelisk-at-a-time rule (native ObeliskFirstUnfinished: the
 * current city has an obelisk in use in a monument slot whose progress byte is below 100).
 * @param {Object | null} state city state with buildings and city.monumentBuildingIds, or null to skip the rule
 * @param {number} type BuildingType value of the building to place
 * @returns {boolean} true when another obelisk of the city is still unfinished
 */
export function oneObeliskAtATimeBlocks(state, type) {
  if (!state || monumentDefinition(type)?.kind !== MonumentKind.obelisk) return false;
  return obeliskFirstUnfinished(state) > 0;
}
