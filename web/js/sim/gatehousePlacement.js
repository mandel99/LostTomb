/**
 * Gatehouse placement of the construction commit and the gatehouse map picture: the site test of the four-part gate strip
 * (native GatehouseSiteFits, game/building/ConstructionSiteChecks.c), the tile lists of the strip for the preview
 * (native GhostDrawSquares and GatehouseMarkConstruction) and the picture writer (native GatehouseUpdateMap,
 * game/building/TempleImages.c, called by BuildingConstructionAddToMap for Gatehouse and GatehouseUp). The part, order and
 * image group tables are the gate tables of game/building/TempleImageTables.c.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { groupRuntimeId } from "./buildingImages.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { gridSizeReachesOutside } from "./mapGeometry.js";
import { surfaceBoundsOf } from "./surfaceBounds.js";
import { placeSurfaceSquare, surroundOf } from "./surfaceImages.js";
import { MAP_SIDE, gridIndex, gridTileOfMap } from "../render/cityGeometry.js";

/** Image group of each gate part (native gateStyle); the group of the patron god stands where the table holds the god marker. */
export const GATE_STYLE = Object.freeze([430, 488, 487, 430]);
/** Marker of GATE_STYLE that is replaced by the image group of the god (native 430 test of GatehouseUpdateMap). */
const GOD_STYLE_MARKER = 430;
/** Image group of the god picture per god, Osiris first (native gateGods). */
export const GATE_GODS = Object.freeze([486, 482, 485, 483, 484]);
/** Part order per view, four parts each (native gateOrder). */
export const GATE_ORDER = Object.freeze([
  [0, 1, 2, 3], [0, 1, 2, 3], [0, 2, 1, 3], [3, 1, 2, 0], [3, 2, 1, 0], [3, 2, 1, 0], [3, 1, 2, 0], [0, 2, 1, 3],
]);
/** Gate parts {onRoad, size, dy, dx} (native gateParts). */
export const GATE_PARTS = Object.freeze([
  Object.freeze({ onRoad: 0, size: 2, dy: 0, dx: 0 }), Object.freeze({ onRoad: 1, size: 1, dy: 2, dx: 0 }),
  Object.freeze({ onRoad: 1, size: 1, dy: 2, dx: 1 }), Object.freeze({ onRoad: 0, size: 2, dy: 3, dx: 0 }),
]);

/** God status values (native GodStatusLocal and GodStatusPatron) and the god count. */
const GOD_STATUS_LOCAL = 1;
const GOD_STATUS_PATRON = 2;
const GOD_COUNT = 5;

/** Terrain bits: road, floodplain and monument site (native TerrainFlagRoad, TerrainFlagFloodplain, TerrainFlagMonumentSite). */
const TERRAIN_ROAD = 64;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_MONUMENT_SITE = 268435456;
/** Bits a one-tile empty-rectangle test keeps when the floodplain is not allowed (native MapEmptyRectangleFits constant). */
const FIT_BLOCKING_TERRAIN = 4278179711;
/** Every bit of the terrain word (native mask minus one). */
const ALL_TERRAIN_BITS = 4294967295;
/** Tiles kept clear inside the map rectangle (native MapEmptyRectangleFits). */
const FIT_MARGIN = 3;

/** Terrain flags the gate part tiles are written with (native 32840 on a road part, 32776 otherwise). */
const PART_FLAGS_ON_ROAD = 32840;
const PART_FLAGS = 32776;
/** Side of the square whose walls are drawn again around a gatehouse (native GatehouseUpdateMap). */
const WALL_REFRESH_SIDE = 5;

/** Rotation values of the gate strip: along the rows (native mode 0) and along the columns (native mode 1). */
export const GATE_ROTATIONS = 2;

/**
 * Tells whether a type is one of the gatehouse tools that place the four-part strip (native Gatehouse and GatehouseUp).
 * @param {number} type BuildingType value
 * @returns {boolean} true for the strip tools
 */
export function isGatehouseStripType(type) {
  return type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp;
}

/**
 * Tests one tile like a one-by-one MapEmptyRectangleFits without the required image: inside the map rectangle with a
 * three tile margin and clear of the diamond edge, off the non-floodplain flood tiles, and with no blocking bit of the mask
 * and no walker (a floodplain tile is allowed only when the footprint is all floodplain, which one tile always is).
 * @param {object} grids city grids with terrain and the optional walker grid
 * @param {Set<number> | null} inactive grid indexes of the non-floodplain flood tiles
 * @param {number} x grid column
 * @param {number} y grid row
 * @param {number} mask terrain bits the test looks at
 * @returns {boolean} true when the tile fits
 */
function tileFits(grids, inactive, x, y, mask) {
  const bounds = surfaceBoundsOf(grids);
  const left = bounds.whole ? 0 : bounds.left;
  const top = bounds.whole ? 0 : bounds.top;
  const width = bounds.whole ? MAP_SIDE : bounds.width;
  const height = bounds.whole ? MAP_SIDE : bounds.height;
  if (x - left < FIT_MARGIN || y - top < FIT_MARGIN || x - left >= width - FIT_MARGIN || y - top >= height - FIT_MARGIN) return false;
  if (bounds.geometry !== null && gridSizeReachesOutside(bounds.geometry, x, y, FIT_MARGIN)) return false;
  const index = gridIndex(x, y);
  if (inactive?.has(index)) return false;
  const flags = (grids.terrain[index] & (mask | TERRAIN_FLOODPLAIN | TERRAIN_MONUMENT_SITE) & FIT_BLOCKING_TERRAIN) >>> 0;
  if (flags !== 0) return false;
  const walkers = grids.walkerIds ?? grids.loadWalkerIds ?? null;
  return walkers === null || walkers[index] === 0;
}

/**
 * Lists the tiles of the gate strip with the test result of each (native GatehouseSiteFits per tile and the tile loop of
 * GhostDrawSquares: a tile fails when its part is not on the road or the tile holds a road, and the tile is not empty).
 * @param {object} grids city grids
 * @param {object | null} state city state for the flood lists
 * @param {number} x grid column of the placement tile
 * @param {number} y grid row of the placement tile
 * @param {number} mode rotation of the strip: 0 along the rows, 1 along the columns, any other value keeps the anchor
 * @returns {Array<{x: number, y: number, free: boolean}>} tiles in the native order, free when the tile passes
 */
export function gatehouseSiteTiles(grids, state, x, y, mode) {
  const inactive = state ? inactiveFloodTiles(state) : null;
  const tiles = [];
  for (const part of GATE_PARTS) {
    let tileX = x;
    let tileY = y;
    if (mode === 0) {
      tileX += part.dx;
      tileY += part.dy;
    } else if (mode === 1) {
      tileX += part.dy;
      tileY += part.dx;
    }
    for (let column = 0; column < part.size; column++) {
      for (let row = 0; row < part.size; row++) {
        const px = tileX + column;
        const py = tileY + row;
        const free = !((!part.onRoad || tileFits(grids, inactive, px, py, TERRAIN_ROAD)) &&
          !tileFits(grids, inactive, px, py, ALL_TERRAIN_BITS));
        tiles.push({ x: px, y: py, free });
      }
    }
  }
  return tiles;
}

/**
 * Tells whether the gate strip fits at a tile (native GatehouseSiteFits).
 * @param {object} grids city grids
 * @param {object | null} state city state for the flood lists
 * @param {number} x grid column of the placement tile
 * @param {number} y grid row of the placement tile
 * @param {number} mode rotation of the strip (the build rotation)
 * @returns {boolean} true when every tile of the four parts passes
 */
export function gatehouseSiteFits(grids, state, x, y, mode) {
  return gatehouseSiteTiles(grids, state, x, y, mode).every((tile) => tile.free);
}

/**
 * Picks the god of the gate pictures (native CityGodWithStatus for the patron, then the local god, else Osiris).
 * @param {ArrayLike<number> | null | undefined} statuses god status per god
 * @returns {number} god index
 */
export function gatehouseGod(statuses) {
  for (const wanted of [GOD_STATUS_PATRON, GOD_STATUS_LOCAL]) {
    for (let god = 0; god < GOD_COUNT; god++) if (statuses?.[god] === wanted) return god;
  }
  return 0;
}

/**
 * Gives the view of a gatehouse: its direction plus the surface orientation, wrapped to eight (native GatehouseUpdateMap).
 * @param {number} direction the record orientation byte
 * @param {number} orientation the city orientation in quarter turns (0 to 3)
 * @returns {number} view 0 to 7
 */
export function gatehouseView(direction, orientation) {
  const view = direction + orientation * 2;
  return view >= 8 ? view - 8 : view;
}

/**
 * Writes the four parts of a gatehouse on the map (native GatehouseUpdateMap): each part is a square of the part image of
 * its slot, on road parts with the road flags; then the walls of the square around the gatehouse are drawn again by the
 * wall refresh of the caller (the native context holds it as a callback, too).
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {{buildings: Array, gridStart?: number, cityOrientation?: number}} state city state
 * @param {object} grids city grids
 * @param {number} id record id of the gatehouse
 * @param {(state: object, x: number, y: number, size: number, grids: object, context?: object) => void} refreshWalls wall
 *   refresh of a square region (refreshWallRegion of imageRefresh.js)
 * @param {ArrayLike<number> | null} [godStatuses] god status per god
 * @param {number} [viewOrientation] city orientation in quarter turns; the state's orientation when omitted
 * @returns {void}
 */
export function gatehouseUpdateMap(context, state, grids, id, refreshWalls, godStatuses = null, viewOrientation = undefined) {
  const building = state.buildings[id];
  if (!building) return;
  const origin = gridTileOfMap(building.x, building.y, state.gridStart ?? 0);
  const orientation = viewOrientation ?? Math.trunc((state.cityOrientation ?? grids.orientation ?? 0) / 2);
  const direction = building.orientation ?? 0;
  const godGroup = GATE_GODS[gatehouseGod(godStatuses)];
  const view = gatehouseView(direction, orientation);
  const bias = view === 0 || view === 3 || view === 4 || view === 7 ? 1 : 0;
  for (let slot = 0; slot < GATE_STYLE.length; slot++) {
    const part = GATE_PARTS[GATE_ORDER[view][slot]];
    let x = origin.x;
    let y = origin.y;
    if (direction === 0) {
      x += part.dx;
      y += part.dy;
    } else if (direction === 1) {
      x += part.dy;
      y += part.dx;
    }
    const group = GATE_STYLE[slot] === GOD_STYLE_MARKER ? godGroup : GATE_STYLE[slot];
    const base = groupRuntimeId(context, group);
    placeSurfaceSquare(grids, x, y, part.size, part.size, (base ?? 0) + bias,
      part.onRoad ? PART_FLAGS_ON_ROAD : PART_FLAGS, orientation * 2, id, surroundOf(state, context));
  }
  refreshWalls(state, building.x, building.y, WALL_REFRESH_SIDE, grids, context ?? undefined);
}

/**
 * Tells whether a record is a gatehouse of the strip tools that is in use.
 * @param {{buildingType?: number, state?: number} | undefined} building building record
 * @returns {boolean} true for a gatehouse in use
 */
export function isLiveGatehouse(building) {
  return !!building && building.state === BuildingState.InUse && isGatehouseStripType(building.buildingType);
}

/**
 * Builds the preview of the gate strip (native GhostDrawGatehouse): the red or green tile masks of the four parts when the
 * strip does not fit, else the part pictures in the order of the view, each anchored at the top tile of its square.
 * @param {object} grids city grids
 * @param {object | null} state city state for the flood lists
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} x grid column of the cursor tile
 * @param {number} y grid row of the cursor tile
 * @param {number} rotation the build rotation (0 or 1)
 * @param {number} orientation the city orientation in quarter turns
 * @param {ArrayLike<number> | null} godStatuses god status per god
 * @returns {{fits: boolean, cells: Array<{x: number, y: number, valid: boolean}>, parts: Array<{image: number, anchor: {x: number, y: number}}>}}
 *   the tile masks and, when the strip fits, the part pictures
 */
export function gatehousePreview(grids, state, context, x, y, rotation, orientation, godStatuses) {
  const tiles = gatehouseSiteTiles(grids, state, x, y, rotation);
  const fits = tiles.every((tile) => tile.free);
  const cells = tiles.map((tile) => ({ x: tile.x, y: tile.y, valid: tile.free }));
  if (!fits) return { fits, cells, parts: [] };
  const godGroup = GATE_GODS[gatehouseGod(godStatuses)];
  const view = gatehouseView(rotation, orientation);
  const frame = view === 0 || view === 3 || view === 4 || view === 7 ? 1 : 0;
  const parts = [];
  for (let slot = 0; slot < GATE_STYLE.length; slot++) {
    const part = GATE_PARTS[GATE_ORDER[view][slot]];
    let tileX = x;
    let tileY = y;
    if (rotation === 0) {
      tileX += part.dx;
      tileY += part.dy;
    } else if (rotation === 1) {
      tileX += part.dy;
      tileY += part.dx;
    }
    // The native draw moves the anchor to the screen-top tile of the square for the turned views.
    if (orientation === 1) tileX += part.size - 1;
    else if (orientation === 2) {
      tileX += part.size - 1;
      tileY += part.size - 1;
    } else if (orientation !== 0) tileY += part.size - 1;
    const group = GATE_STYLE[slot] === GOD_STYLE_MARKER ? godGroup : GATE_STYLE[slot];
    const base = groupRuntimeId(context, group);
    if (base !== null) parts.push({ image: base + frame, anchor: { x: tileX, y: tileY } });
  }
  return { fits, cells, parts };
}
