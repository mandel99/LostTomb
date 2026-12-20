/**
 * Monument placement: the part tables, footprint tiles and site validity of the monument building types, and the
 * site registration that hands a placed monument to monuments.js. Ported from game/monuments/Placement.c
 * (MonumentPlacementCheck, CheckArea and the per-part tile predicates) with the lighthouse part table of
 * game/monuments/ComplexMonumentTables.c. Native callers keep the same tile order: parts in table order, rows
 * then columns inside each square part.
 * Not ported yet: the part tables of the other monument families (Abu Simbel, Caesareum, Alexandria library,
 * royal tombs, sun temple, mausoleum and the pyramid placement words in game/monuments/PyramidPlacementTables.c),
 * their orientation handling, and the stone needed by each monument (the caller passes it in models).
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

/** Monument definitions by BuildingType: the site kind, the part table and the tile test of each part. */
const MONUMENT_DEFINITIONS = Object.freeze({
  [BuildingType.Lighthouse]: Object.freeze({
    kind: MonumentKind.lighthouse,
    parts: LIGHTHOUSE_PARTS,
    tileTest: lighthouseTileIsFree,
  }),
});

/**
 * Returns the definition of a monument building type.
 * @param {number} type BuildingType value
 * @returns {{kind: string, parts: ReadonlyArray<{dx: number, dy: number, size: number, kind: number}>, tileTest: Function} | null}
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
  const stone = models?.[type]?.stoneNeeded ?? 0;
  if (!def || !(stone > 0)) return null;
  const site = createMonumentSite(buildingId, def.kind, stone);
  state.monumentSites ??= [];
  state.monumentSites.push(site);
  return site;
}
