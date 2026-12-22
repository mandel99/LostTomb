/**
 * Construction preview of the entertainment venues (native VenueGhostDraw of game/rendering/VenueGhost.c with the tables
 * of game/platform/WindowsCityConstruction.c). The site is checked and its road tiles fill the occupancy grid, then the
 * venue's parts take their slots the way the build does (venues.js selectSlot): the pavilion, the bandstand stage pair
 * and the booth. A refused site or a part without a free slot shows a red mask on every tile; otherwise the parts and
 * the plaza ground pictures are drawn in the valid colour.
 */
import { gridTileOfMap, mapTileOfGrid } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { VenueKind, VenueImageGroup, fillRoadGrid, selectSlot, venueOrientationImages, venueSiteValid } from "../sim/venues.js";

/** Tile pixel halves. */
const TILE_HALF_WIDTH = 30;
const TILE_HALF_HEIGHT = 15;
/** Tints of the valid and the refused ghost (RGB565). */
const VALID_TINT = 8163;
const REFUSED_TINT = 63587;
/** Cells of the occupancy grid (five by five). */
const OCCUPANCY_CELLS = 25;
/** Ground picture of each site tile by view orientation (native boothGhostTiles and the like), row by row. */
const BOOTH_TILES = Object.freeze([[0, 1, 2, 3], [2, 0, 3, 1], [3, 2, 1, 0], [1, 3, 0, 2]]);
const BANDSTAND_TILES = Object.freeze([
  [0, 1, 2, 3, 4, 5, 6, 7, 8], [6, 3, 0, 7, 4, 1, 8, 5, 2], [8, 7, 6, 5, 4, 3, 2, 1, 0], [2, 5, 8, 1, 4, 7, 0, 3, 6],
]);
const PAVILION_TILES = Object.freeze([
  [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
  [12, 8, 4, 0, 13, 9, 5, 1, 14, 10, 6, 2, 15, 11, 7, 3],
  [15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0],
  [3, 7, 11, 15, 2, 6, 10, 14, 1, 5, 9, 13, 0, 4, 8, 12],
]);
const FESTIVAL_SQUARE_TILES = Object.freeze([
  [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24],
  [20, 15, 10, 5, 0, 21, 16, 11, 6, 1, 22, 17, 12, 7, 2, 23, 18, 13, 8, 3, 24, 19, 14, 9, 4],
  [24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0],
  [4, 9, 14, 19, 24, 3, 8, 13, 18, 23, 2, 7, 12, 17, 22, 1, 6, 11, 16, 21, 0, 5, 10, 15, 20],
]);
/** Plaza picture group of an unknown kind (native ImageGroupPlaza). */
const PLAZA_GROUP = 376;
/** View turns whose pavilion picture is drawn from another tile of its 2x2 square. */
const VIEW_RIGHT = 1;
const VIEW_BOTTOM = 2;
const VIEW_LEFT = 3;

/**
 * Side of a venue's site (native VenueGhostDraw size).
 * @param {number} kind venue building type
 * @returns {number} tiles per side
 */
function siteSide(kind) {
  if (kind === VenueKind.booth) return 2;
  if (kind === VenueKind.bandstand) return 3;
  if (kind === VenueKind.pavilion) return 4;
  return kind === VenueKind.festivalSquare ? 5 : 1;
}

/**
 * Ground picture of one site tile (native GroundImage).
 * @param {Function} first group's first runtime image, or null
 * @param {number} kind venue building type
 * @param {number} view view turn 0 to 3
 * @param {number} row site row
 * @param {number} column site column
 * @returns {number | null} runtime image id
 */
function groundImage(first, kind, view, row, column) {
  const at = (group, offset) => {
    const base = first(group);
    return base === null ? null : base + offset;
  };
  switch (kind) {
    case VenueKind.booth: return at(VenueImageGroup.boothStages, BOOTH_TILES[view][column + row * 2]);
    case VenueKind.bandstand: return at(VenueImageGroup.bandstand, BANDSTAND_TILES[view][row * 3 + column]);
    case VenueKind.pavilion: return at(VenueImageGroup.pavilionStages, PAVILION_TILES[view][column + row * 4]);
    case VenueKind.festivalSquare: return at(VenueImageGroup.festivalSquare, FESTIVAL_SQUARE_TILES[view][row * 5 + column]);
    default: return at(PLAZA_GROUP, 0);
  }
}

/**
 * Plans the venue preview at a site: whether it is refused and where its parts go (the slot choice of VenueGhostDraw).
 * @param {Object} state city state with grids, mapOrigin and gridStart
 * @param {number} kind venue building type
 * @param {number} x site column in map tiles
 * @param {number} y site row in map tiles
 * @returns {{siteValid: boolean, blocked: boolean, pavilion: Object|null, stagePair: Object|null, booth: Object|null}} plan
 */
export function venueGhostPlan(state, kind, x, y) {
  const grids = state.grids;
  const siteValid = venueSiteValid(grids, state, kind, x, y);
  let blocked = !siteValid;
  const occupancy = new Array(OCCUPANCY_CELLS).fill(0);
  fillRoadGrid(occupancy, grids.terrain, state.mapOrigin ?? 0, x, y, kind);
  let pavilion = null;
  let stagePair = null;
  let booth = null;
  if (kind === VenueKind.pavilion) {
    pavilion = selectSlot(occupancy, x, y, kind, VenueKind.pavilion);
    if (!pavilion) blocked = true;
  }
  if (kind === VenueKind.bandstand || kind === VenueKind.pavilion) {
    stagePair = selectSlot(occupancy, x, y, kind, VenueKind.bandstand);
    if (!stagePair) blocked = true;
  }
  if (kind === VenueKind.bandstand || kind === VenueKind.booth || kind === VenueKind.pavilion) {
    booth = selectSlot(occupancy, x, y, kind, VenueKind.booth);
    if (!booth) blocked = true;
  }
  return { siteValid, blocked, pavilion, stagePair, booth };
}

/**
 * Draws the venue preview with its top left site tile at the cursor.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, viewTurn: number, tint: number}} renderer city renderer
 * @param {Object} state city state with grids, mapOrigin and gridStart
 * @param {{x: number, y: number}} anchor site tile (grid coordinates)
 * @param {number} kind venue building type
 * @returns {void}
 */
export function drawVenueGhost(ctx, renderer, state, anchor, kind) {
  const gridStart = state.gridStart ?? 0;
  const { x: x0, y: y0 } = mapTileOfGrid(anchor.x, anchor.y, gridStart);
  const plan = venueGhostPlan(state, kind, x0, y0);
  const view = renderer.viewTurn;
  const first = (group) => renderer.groupRuntimeId(group);
  const centre = (x, y) => {
    const tile = gridTileOfMap(x, y, gridStart);
    return renderer.tileCentre(tile.x, tile.y);
  };
  const draw = (image, x, y) => {
    if (image === null) return;
    const { sx, sy } = centre(x, y);
    renderer.drawFootprintImage(image, sx - TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
  };
  const stagePictures = plan.stagePair
    ? venueOrientationImages(view * 2, first(VenueImageGroup.venueRoad) ?? 0, plan.stagePair.rotated) : null;
  const size = siteSide(kind);
  renderer.tint = plan.siteValid ? VALID_TINT : REFUSED_TINT;
  for (let row = 0; row < size; row++) {
    const y = y0 + row;
    for (let column = 0; column < size; column++) {
      const x = x0 + column;
      if (plan.blocked) {
        const { sx, sy } = centre(x, y);
        drawMaskDiamond(ctx, sx, sy, false);
        continue;
      }
      const { booth, stagePair, pavilion } = plan;
      if (booth && x === booth.x && y === booth.y) {
        draw(first(VenueImageGroup.booth), x, y);
        continue;
      }
      if (stagePair) {
        if (x === stagePair.x && y === stagePair.y) {
          draw(stagePictures?.main ?? null, x, y);
          continue;
        }
        const second = stagePair.rotated !== 0 ? x === stagePair.x + 1 && y === stagePair.y : x === stagePair.x && y === stagePair.y + 1;
        if (second) {
          draw(stagePictures?.next ?? null, x, y);
          continue;
        }
      }
      if (pavilion) {
        if (x === pavilion.x && y === pavilion.y) {
          const dx = view === VIEW_RIGHT || view === VIEW_BOTTOM ? 1 : 0;
          const dy = view === VIEW_BOTTOM || view === VIEW_LEFT ? 1 : 0;
          draw(first(VenueImageGroup.pavilion), x + dx, y + dy);
          continue;
        }
        if (x >= pavilion.x && y >= pavilion.y && x < pavilion.x + 2 && y < pavilion.y + 2) continue;
      }
      draw(groundImage(first, kind, view, row, column), x, y);
    }
  }
  renderer.tint = 0;
}
