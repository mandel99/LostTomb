/**
 * Construction preview of the ferry landing (native FerryGhostDraw and FerryGhostScan of
 * game/rendering/FerryGhost.c). Before a landing is placed, the crossing scan from the cursor (native
 * FerryScanCrossing) gives the shore facing and the scan length. The scan cone across the water draws every free
 * landing it meets in the valid tint, and four green masks on each tile whose shore faces back, whose water search fits
 * and whose route to the cursor is valid. A free landing under the cursor draws its picture; a cursor whose 2x2 water
 * search fits and whose cone found something draws the landing as the water lift ghost does; otherwise four red masks
 * mark the cursor. Once the first landing is placed, a free landing under the cursor draws its picture facing the
 * shore; else the cone of the first landing is drawn again, and a valid route draws the water ghost, an invalid one
 * the red masks.
 *
 * The web places a landing by its top-left map tile; the preview works at the cursor tile of the native search (the
 * corner the view faces). The scan length of the last first-stage frame is kept like the native ferryCrossing value,
 * which the placed-first stage reads as its cone radius. The route tests of one cursor position are kept in the
 * caller's route cache, because each one searches the water of the whole map; a new cursor position starts a new
 * cache.
 */
import { MAP_SIDE, gridIndex, gridTileOfMap, mapTileOfGrid } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS } from "./sphinxGhost.js";
import { drawWaterGhost, waterGhostCursor } from "./waterGhost.js";
import { BuildingType } from "../sim/buildMenu.js";
import { FerryLink, ferryRouteIsValid, scanCrossing } from "../sim/ferry.js";
import { shorePattern } from "../sim/ferryLanding.js";
import { floodLookup, waterOrientationSize2 } from "../sim/waterLifts.js";
import { WalkerDirection } from "../sim/walkers.js";

/** Picture group of the ferry landing (native BuildingTypeProperties imageGroup of FerryLanding; its offset is 0). */
const LANDING_GROUP = 520;
/** Valid tint of the ghost pictures (RGB565). */
const VALID_TINT = 8163;
/** Side of a landing. */
const LANDING_SIZE = 2;
/** Masks drawn on a tile (native arrow loop). */
const ARROW_MASKS = 4;
/** Widest half row of the scan cone. */
const CONE_HALF = 5;
/** Pixel offset of a tile's top-left corner from its centre (the native projected point). */
const CORNER_X = 30;
const CORNER_Y = 15;
/** Unlinked landing (native linkedFerryBuildingId -1). */
const UNLINKED = -1;

/** The last crossing scan of the first stage (native ferryCrossing direction and length). */
const crossing = { direction: WalkerDirection.top, length: 0 };

/**
 * Top-left tile of the landing whose cursor tile is (x, y) (native RotatePoint and MapFerryLandingAt shift).
 * @param {number} x cursor column
 * @param {number} y cursor row
 * @param {number} view view orientation, a WalkerDirection value
 * @returns {{x: number, y: number}} the top-left tile
 */
function landingCorner(x, y, view) {
  if (view === WalkerDirection.left) return { x, y: y - 1 };
  if (view === WalkerDirection.bottom) return { x: x - 1, y: y - 1 };
  if (view === WalkerDirection.right) return { x: x - 1, y };
  return { x, y };
}

/**
 * Whether the square whose cursor tile is (x, y) holds one whole ferry landing (native MapFerryLandingAt).
 * @param {Object} state city state with grids, buildings, gridStart, mapWidth and mapHeight
 * @param {number} x cursor column
 * @param {number} y cursor row
 * @param {number} view view orientation
 * @returns {boolean} true on a landing
 */
function isLanding(state, x, y, view) {
  const at = landingCorner(x, y, view);
  const map = mapTileOfGrid(at.x, at.y, state.gridStart ?? 0);
  if (map.x < 0 || map.y < 0 || map.x + 1 >= (state.mapWidth ?? 0) || map.y + 1 >= (state.mapHeight ?? 0)) return false;
  const ids = state.grids.buildingIds;
  const tile = gridIndex(at.x, at.y);
  const id = ids[tile];
  if (!id || state.buildings?.[id]?.buildingType !== BuildingType.FerryLanding) return false;
  return ids[tile + 1] === id && ids[tile + MAP_SIDE] === id && ids[tile + MAP_SIDE + 1] === id;
}

/**
 * Whether the building on a tile waits for its partner (native linkedFerryBuildingId == -1).
 * @param {Object} state city state with grids and buildings
 * @param {number} tile grid index
 * @returns {boolean} true for an unlinked landing record
 */
function unlinkedAt(state, tile) {
  return (state.buildings?.[state.grids.buildingIds[tile]]?.linkedFerryBuildingId ?? 0) === UNLINKED;
}

/**
 * Cost of the 2x2 water search of the landing whose cursor tile is (x, y) (native LiftOrientation, no flood water).
 * @param {Object} state city state with grids, flood, gridStart, mapWidth and mapHeight
 * @param {number} x cursor column
 * @param {number} y cursor row
 * @param {number} view view orientation
 * @param {(index: number) => Object | null} floodAt flood tile lookup (floodLookup of the state)
 * @returns {number} the search cost, 0 when the landing fits
 */
function waterCost(state, x, y, view, floodAt) {
  const at = landingCorner(x, y, view);
  const map = mapTileOfGrid(at.x, at.y, state.gridStart ?? 0);
  const bounds = { x: map.x, y: map.y, width: state.mapWidth ?? 0, height: state.mapHeight ?? 0 };
  return waterOrientationSize2(state.grids.terrain, gridIndex(at.x, at.y), bounds, floodAt, view, false).cost;
}

/**
 * Landing picture facing a direction in the view (native GhostImage with CityViewRelativeDirection).
 * @param {number} base first image of the landing group
 * @param {number} direction map direction
 * @param {number} view view orientation
 * @returns {number} the runtime image id
 */
function landingImage(base, direction, view) {
  let relative = direction - view;
  if (relative < 0) relative += 8;
  return base + Math.trunc(relative / 2);
}

/**
 * Draws a landing picture in the valid tint at a tile's projected point (native DrawGhost).
 * @param {Object} renderer city renderer
 * @param {number} image runtime image id
 * @param {{sx: number, sy: number}} centre tile centre
 * @returns {void}
 */
function drawLanding(renderer, image, centre) {
  renderer.tint = VALID_TINT;
  renderer.drawFootprintImage(image, centre.sx - CORNER_X, centre.sy - CORNER_Y);
  renderer.tint = 0;
}

/**
 * Draws the four masks of a tile (native arrow loop).
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{sx: number, sy: number}} centre tile centre
 * @param {boolean} valid green or red
 * @returns {void}
 */
function drawArrows(ctx, centre, valid) {
  for (let a = 0; a < ARROW_MASKS; a++) {
    drawMaskDiamond(ctx, centre.sx + PIXEL_OFFSETS[a][0], centre.sy + PIXEL_OFFSETS[a][1], valid);
  }
}

/**
 * The route test of two landings through the route cache (native ConstructionFerryRouteIsValid).
 * @param {Object} grids city grids
 * @param {{view: number, ferryState: number, routes: Map<string, boolean>}} scan view, link stage and route cache
 * @param {number} x1 first landing column
 * @param {number} y1 first landing row
 * @param {number} x2 second landing column
 * @param {number} y2 second landing row
 * @param {number} layout landing side
 * @param {number} orientation shore facing of the route
 * @param {number} wanted facing the route must have
 * @returns {boolean} true when the route is valid
 */
function routeValid(grids, scan, x1, y1, x2, y2, layout, orientation, wanted) {
  const key = `${x1},${y1},${x2},${y2},${layout},${orientation},${wanted},${scan.ferryState},${crossing.length},${scan.view}`;
  if (!scan.routes.has(key)) {
    scan.routes.set(key, ferryRouteIsValid(grids, x1, y1, x2, y2, layout, orientation, wanted, scan.ferryState,
      crossing.length, scan.view).valid);
  }
  return scan.routes.get(key);
}

/**
 * Scans the cone from a landing across the water and draws what it finds (native FerryGhostScan).
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {Object} renderer city renderer
 * @param {Object} state city state
 * @param {{base: number, view: number, ferryState: number, routes: Map<string, boolean>, floodAt: Function}} scan
 *   landing image base, view, link stage, route cache and flood tile lookup
 * @param {number} direction shore facing of the landing
 * @param {number} x landing cursor column
 * @param {number} y landing cursor row
 * @param {number} range scan length
 * @returns {boolean} true when a landing or a valid route was drawn
 */
function ghostScan(ctx, renderer, state, scan, direction, x, y, range) {
  const origin = gridIndex(x, y);
  const facing = (direction + 4) % 8;
  const ids = state.grids.buildingIds;
  let half = 0;
  let drawn = false;
  for (let i = 0, back = 0; i <= range * 2; i++, back--) {
    for (let j = -half, k = half; j <= half; j++, k--) {
      let dx;
      let dy;
      if (direction === WalkerDirection.top) { dx = j; dy = back; }
      else if (direction === WalkerDirection.right) { dx = i; dy = k; }
      else if (direction === WalkerDirection.bottom) { dx = k; dy = i; }
      else { dx = back; dy = j; }
      const tx = x + dx;
      const ty = y + dy;
      const centre = renderer.tileCentre(tx, ty);
      const tile = gridIndex(tx, ty);
      const water = waterCost(state, tx, ty, scan.view, scan.floodAt);
      if (isLanding(state, tx, ty, scan.view) && unlinkedAt(state, tile) && tile !== origin && ids[tile] !== ids[origin]) {
        drawLanding(renderer, landingImage(scan.base, facing, scan.view), centre);
        drawn = true;
      }
      const shore = shorePattern(state.grids, scan.view, tx, ty) * 2;
      if (shore === facing && water === 0 && routeValid(state.grids, scan, tx, ty, x, y, LANDING_SIZE, shore, facing)) {
        drawArrows(ctx, centre, true);
        drawn = true;
      }
    }
    half = Math.min(half + 1, CONE_HALF);
  }
  return drawn;
}

/**
 * Draws the ferry landing ghost.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {Object} renderer city renderer
 * @param {Object} state city state with grids, buildings, ferryLink, city, flood, gridStart, mapWidth and mapHeight
 * @param {{x: number, y: number}} anchor top-left tile of the landing (grid coordinates)
 * @param {Map<string, boolean>} [routes] route cache of this cursor position
 * @returns {{routeOk: boolean}} whether the preview found a valid route (native ferryLandingOk)
 */
export function drawFerryGhost(ctx, renderer, state, anchor, routes = new Map()) {
  const grids = state.grids;
  const view = grids.orientation ?? renderer.viewTurn * 2;
  const base = renderer.groupRuntimeId(LANDING_GROUP);
  if (base === null) return { routeOk: false };
  const cursor = waterGhostCursor(anchor.x, anchor.y, LANDING_SIZE, renderer.viewTurn);
  const centre = renderer.tileCentre(cursor.x, cursor.y);
  const tile = gridIndex(cursor.x, cursor.y);
  const link = state.ferryLink ?? { ferryState: FerryLink.none, firstFerry: 0 };
  const scan = { base, view, ferryState: link.ferryState ?? 0, routes, floodAt: floodLookup(state) };
  if (!scan.ferryState) {
    // The native ghost reads the facing of the previous frame's scan; a steady cursor reads its own.
    const found = scanCrossing(grids, view, cursor.x, cursor.y, {
      obstructed: (x, y) => (grids.tileDirection?.[gridIndex(x, y)] ?? 0) !== 0,
    });
    crossing.direction = found.direction;
    crossing.length = found.length;
    const direction = crossing.direction;
    const water = waterCost(state, cursor.x, cursor.y, view, scan.floodAt);
    let ghost = false;
    if (isLanding(state, cursor.x, cursor.y, view) && unlinkedAt(state, tile)) {
      ghost = true;
      ghostScan(ctx, renderer, state, scan, direction, cursor.x, cursor.y, crossing.length);
      drawLanding(renderer, landingImage(base, direction, view), centre);
    }
    if (water === 0 && ghostScan(ctx, renderer, state, scan, direction, cursor.x, cursor.y, crossing.length)) {
      drawWaterGhost(ctx, renderer, state, anchor, BuildingType.FerryLanding);
      return { routeOk: true };
    }
    if (!ghost) drawArrows(ctx, centre, false);
    return { routeOk: false };
  }
  const first = state.buildings?.[link.firstFerry];
  if (!first) return { routeOk: false };
  const shore = shorePattern(grids, view, cursor.x, cursor.y) * 2;
  const facing = (first.industryOrientation ?? 0) * 2;
  const ids = grids.buildingIds;
  if (isLanding(state, cursor.x, cursor.y, view) && ids[tile] !== link.firstFerry && unlinkedAt(state, tile)) {
    drawLanding(renderer, landingImage(base, shore, view), centre);
    return { routeOk: false };
  }
  const at = gridTileOfMap(first.x, first.y, state.gridStart ?? 0);
  ghostScan(ctx, renderer, state, scan, facing, at.x, at.y, crossing.length);
  if (routeValid(grids, scan, cursor.x, cursor.y, at.x, at.y, first.size ?? LANDING_SIZE, shore, (facing + 4) % 8)) {
    drawWaterGhost(ctx, renderer, state, anchor, BuildingType.FerryLanding);
    return { routeOk: true };
  }
  drawArrows(ctx, centre, false);
  return { routeOk: false };
}
