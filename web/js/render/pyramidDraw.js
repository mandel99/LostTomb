/**
 * Draw of a pyramid part (native PyramidDrawPart, game/rendering/PyramidDraw.c, called from CityTop DrawBase for the base tile of
 * each part). The part replaces the ordinary base draw: it lifts a part that is still being built by the height of its layer, draws
 * the bricks (and the mastaba decoration), the ramps of the work positions and the walkers that work on the part, in three groups
 * so the workers pass in front of and behind the ramps. The part linked to a ramp of a neighbour draws that ramp and its workers
 * after itself. The walkers of the pyramid stand at their work positions (monumentPartCoordinates.js).
 *
 * Record fields read: buildingType, subtype, gridOffset, x, y, pyramidSizeVariant, pyramidWorkPhase (stage), pyramidWorkColumn
 * (blocks), pyramidWorkRow (layer), pyramidTargetLayers, pyramidRamp1Height, pyramidRamp2Height and the ramp work positions and
 * picture pyramidWorkerXA, pyramidWorkerYA, pyramidWorkerXB, pyramidWorkerYB and pyramidWorkerImage. The link a part gets from a
 * neighbour is kept on the record (rampLink) until that part's own work state or the view changes, which is when the native
 * PyramidUpdatePieceImage rewrites the record.
 */
import { BuildingType } from "../sim/buildMenu.js";
import { PYRAMID_PART_SHAPES } from "../sim/pyramidShapeData.js";
import { STYLE_ONE_HEIGHTS } from "../sim/pyramidCoordinateData.js";
import { pyramidWalkerPixelOffset } from "../sim/monumentPartCoordinates.js";
import { ensureTileChain } from "../sim/tileChain.js";
import { MAP_SIDE, DIAMOND_LEFT, DIAMOND_TOP, TILE_HALF_WIDTH, TILE_HALF_HEIGHT } from "./cityGeometry.js";
import { SG3_LAYER } from "../assets/sg3.js";
import { drawFigure } from "./walkerLayer.js";
import { MonumentImageGroup } from "./monumentDraw.js";

/** Pyramid style values the draw tells apart (native PyramidStyle: bent 1, ramp shaped 3, mastaba 5). */
const STYLE_BENT = 1;
const STYLE_RAMP_SHAPED = 3;
const STYLE_MASTABA = 5;
/** Viewport tile half sizes of the native view (a tile is 58 pixels wide inside its 60 pixel pitch; the draw adds the one pixel back). */
const VIEWPORT_HALF_WIDTH = TILE_HALF_WIDTH - 1;
const VIEWPORT_HALF_HEIGHT = TILE_HALF_HEIGHT;
/** Pixels per layer of a regular part, and the stage below which a part is lifted. */
const LAYER_HEIGHT = 90;
const LIFTED_STAGE_LIMIT = 2;
/** Parts below this subtype are the corner and side parts of the base, always lifted. */
const BASE_PART_LIMIT = 4;
/** Part shapes per size variant of the regular table. */
const REGULAR_PARTS = 144;
/** Tile offsets of the four tiles of a part (native figureTiles) and of the tile the ramp link looks at, by view turn and shape. */
const FIGURE_TILES = Object.freeze([0, 1, MAP_SIDE, MAP_SIDE + 1]);
const NEIGHBOURS = Object.freeze([[458, 2, 456], [454, 456, -2], [-458, -2, -456], [-454, -456, 2]]);
/** Bent pyramid heights by layer and size variant (native bentHeights, index layer + size * 6). */
const BENT_HEIGHTS = STYLE_ONE_HEIGHTS;
/** Mastaba parts that carry the decoration picture, by subtype (native mastabaDecor; later entries are zero). */
const MASTABA_DECOR = Object.freeze([0, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1]);
/** First brick-group image of the mastaba decoration, the step between its two variants and the ramp pictures' first index. */
const DECOR_FIRST = 101;
const DECOR_VARIANT_STEP = 6;
const RAMP_FIRST = 109;
/** Ramp picture shifts of the ramp style, by ramp picture (native rampShift). */
const RAMP_SHIFT = Object.freeze([
  [-16, 36], [-20, 18], [-16, 0], [3, 20], [-1, 2], [-5, -15], [-8, 10], [2, 6], [-8, 10], [-8, -10], [-47, 3], [-43, -15],
  [-15, 20], [-11, 2], [-24, 11], [-26, 7], [6, 11], [0, -10],
]);
/** Ramp height from which a part may link to a neighbour, the heights per ramp step and the ramp variant of the plain styles. */
const LINK_RAMP_MINIMUM = 7;
const RAMP_STEPS = 6;
const RAMP_STYLE_THREE_LIMIT = 3;
/** Shape of a part that is a ramp (views 5 and 6 of the plain styles) and the views of the ramp style that do not link. */
const SHAPE_GROUP_ONE = 4;
const SHAPE_GROUP_TWO = 8;
/** Modes of the walker groups drawn by a part (native Walkers mode argument). */
const WalkerGroup = Object.freeze({ beforeBricks: 0, linked: 1, afterRamps: 2 });
/** Walk mode of the walkers that stand between two parts (native work value 3). */
const WALK_MODE_LEG = 3;

/**
 * Ramp picture variant of a plain style ramp height (native RampVariant).
 * @param {number} height ramp height
 * @returns {number} picture variant 0 to 3
 */
function rampVariant(height) {
  switch (height % RAMP_STEPS) {
    case 2: return 1;
    case 4: return 2;
    case 5: return 3;
    default: return 0;
  }
}

/**
 * Key of the state of a part that the native record update would rewrite the ramp link on.
 * @param {Object} part building record
 * @param {number} orientation view orientation
 * @returns {string} key
 */
function linkKey(part, orientation) {
  return [part.pyramidWorkPhase, part.pyramidWorkColumn, part.pyramidWorkRow, part.pyramidRamp1Height, part.pyramidRamp2Height, orientation].join(":");
}

/**
 * Draws the ramps of a part (native Ramps).
 * @param {Object} renderer city renderer
 * @param {Object} style {style, bricks} pyramid style and first brick-group image
 * @param {Object} part building record that owns the ramps
 * @param {number} size size variant of the part being drawn
 * @param {number} x origin x
 * @param {number} y origin y
 * @returns {void}
 */
function drawRamps(renderer, style, part, size, x, y) {
  if (!part.pyramidWorkerImage) return;
  let first = 0;
  let second = 0;
  if (style.style === STYLE_RAMP_SHAPED) {
    if (PYRAMID_PART_SHAPES[size * REGULAR_PARTS + part.subtype] < SHAPE_GROUP_ONE) {
      first = rampVariant(part.pyramidRamp1Height);
      second = rampVariant(part.pyramidRamp2Height);
    } else {
      first = (part.pyramidRamp1Height - 1) % RAMP_STYLE_THREE_LIMIT;
      second = (part.pyramidRamp2Height - 1) % RAMP_STYLE_THREE_LIMIT;
    }
  }
  const ramp = (height, variant, rampX, rampY) => {
    if (!height) return;
    const image = part.pyramidWorkerImage + variant;
    let dx = 0;
    let dy = 0;
    if (style.style === STYLE_RAMP_SHAPED) [dx, dy] = RAMP_SHIFT[image - style.bricks - RAMP_FIRST] ?? [0, 0];
    renderer.drawRuntimeImage(image, rampX + dx + x, rampY + dy + y);
  };
  ramp(part.pyramidRamp1Height, first, part.pyramidWorkerXA, part.pyramidWorkerYA);
  ramp(part.pyramidRamp2Height, second, part.pyramidWorkerXB, part.pyramidWorkerYB);
}

/**
 * Draws the pyramid part on a base tile whole (native PyramidDrawPart).
 * @param {Object} renderer city renderer (buildingIds, images, random, orientation, tileCentre, drawIsometricLayer, drawRuntimeImage)
 * @param {Object} state city state (buildings, walkers, pyramidStyle)
 * @param {number} index grid index of the base tile
 * @param {number} x origin x of the tile's diamond in backing-store pixels
 * @param {number} y origin y of the tile's diamond in backing-store pixels
 * @param {Object} walkerDraw {ctx, baseCache, drawn} the walker draw state of the frame
 * @returns {boolean} true when the tile is a pyramid part and was drawn
 */
export function drawPyramidPart(renderer, state, index, x, y, walkerDraw) {
  const id = renderer.buildingIds?.[index] ?? 0;
  const part = state.buildings?.[id];
  if (!part || part.buildingType !== BuildingType.Pyramid) return false;
  const image = renderer.images[index];
  const style = { style: state.pyramidStyle ?? 0, bricks: renderer.groupRuntimeId(MonumentImageGroup.pyramidBricks) ?? 0 };
  const orientation = renderer.orientation * 2;
  const turn = renderer.orientation;
  const size = part.pyramidSizeVariant;
  const stage = part.pyramidWorkPhase;
  const blocks = part.pyramidWorkColumn;
  const layer = part.pyramidWorkRow;
  const height = style.style === STYLE_BENT ? (BENT_HEIGHTS[layer + size * RAMP_STEPS] ?? 0) : layer * LAYER_HEIGHT;
  const chain = ensureTileChain(state);
  const gridColumn = (state.mapOrigin ?? 0) % MAP_SIDE;
  const gridRow = Math.trunc((state.mapOrigin ?? 0) / MAP_SIDE);
  const shape = PYRAMID_PART_SHAPES[size * REGULAR_PARTS + part.subtype];
  const body = (picture, px, py) => renderer.drawIsometricLayer(picture, px, py, SG3_LAYER.body);
  const top = (picture, px, py) => renderer.drawIsometricLayer(picture, px, py, SG3_LAYER.top);
  const view = {
    buildings: state.buildings, pyramidStyle: style.style, tileHalfWidth: VIEWPORT_HALF_WIDTH, tileHalfHeight: VIEWPORT_HALF_HEIGHT,
    viewOrientation: orientation,
    // The records name tiles relative to the map's first tile; the renderer works in grid columns and rows.
    project: (tileX, tileY) => {
      const centre = renderer.tileCentre(tileX + gridColumn, tileY + gridRow);
      return { x: centre.sx - DIAMOND_LEFT, y: centre.sy - DIAMOND_TOP };
    },
  };
  /** Draws the walkers of one group on the four tiles of a part; returns the last tile visited. */
  const walkers = (owner, originX, originY, group) => {
    let lastTile = 0;
    if (!chain) return lastTile;
    for (const offset of FIGURE_TILES) {
      const tile = owner.gridOffset + offset;
      lastTile = tile;
      for (let walkerId = chain.gridHeads[tile] ?? 0; walkerId > 0;) {
        const walker = state.walkers[walkerId];
        if (!walker) break;
        const work = walker.monumentWalkMode ?? 0;
        if ((group === WalkerGroup.beforeBricks && work === WALK_MODE_LEG) || (group === WalkerGroup.linked && work !== 0)
          || (group === WalkerGroup.afterRamps && work > 0 && work !== WALK_MODE_LEG)) {
          let centre = { sx: originX + DIAMOND_LEFT, sy: originY + DIAMOND_TOP };
          if (!walker.useCrossCountry && work >= 1) {
            const at = pyramidWalkerPixelOffset(view, walker);
            centre = { sx: at.x + DIAMOND_LEFT, sy: at.y + DIAMOND_TOP };
          }
          drawFigure(walkerDraw.ctx, renderer, state, walker, walkerDraw.baseCache, centre);
          walkerDraw.drawn?.add(walker);
        }
        walkerId = walker.nextWalkerIdOnSameTile ?? 0;
      }
    }
    return lastTile;
  };
  let px = x;
  let py = y;
  if (stage < LIFTED_STAGE_LIMIT && (stage || layer || blocks || style.style === STYLE_MASTABA || part.subtype < BASE_PART_LIMIT)) {
    px = VIEWPORT_HALF_WIDTH + 1 + x;
    py = y - VIEWPORT_HALF_HEIGHT - height;
  }
  let deferred = false;
  const ramp1 = part.pyramidRamp1Height;
  if (ramp1 >= LINK_RAMP_MINIMUM && ((style.style !== STYLE_RAMP_SHAPED && ramp1 % RAMP_STEPS === 1)
    || (style.style === STYLE_RAMP_SHAPED && (ramp1 - 1) % RAMP_STEPS < RAMP_STYLE_THREE_LIMIT))) {
    let facing = shape;
    if (shape < SHAPE_GROUP_ONE) {
      facing = shape + turn;
      if (facing > 3) facing -= 4;
    } else if (shape < SHAPE_GROUP_TWO) {
      facing = shape + turn;
      if (facing > 7) facing -= 4;
    }
    const links = style.style === STYLE_RAMP_SHAPED ? facing !== 0 && facing !== 4 && facing !== 7 : facing === 5 || facing === 6;
    if (links) {
      const neighbourId = renderer.buildingIds[part.gridOffset + NEIGHBOURS[turn][facing === 2 ? 0 : 1]] ?? 0;
      const neighbour = state.buildings[neighbourId];
      if (neighbourId && neighbour?.buildingType === BuildingType.Pyramid) {
        neighbour.rampLink = { id, drawX: px, drawY: py, x, y, key: linkKey(neighbour, orientation) };
        deferred = true;
      }
    }
  }
  const link = part.rampLink && part.rampLink.key === linkKey(part, orientation) ? part.rampLink : null;
  let lastTile = 0;
  let walkersDrawn = false;
  if (!deferred && !part.pyramidWorkerImage && !link) {
    lastTile = walkers(part, x, y, WalkerGroup.beforeBricks);
    walkersDrawn = true;
  }
  if (height) {
    if (style.style === STYLE_MASTABA && size > 1 && MASTABA_DECOR[part.subtype] && layer) {
      const decor = style.bricks + DECOR_FIRST + (renderer.random[lastTile] & 1) * DECOR_VARIANT_STEP;
      body(decor, px, py + height);
      top(decor, px, py + height);
    }
    body(image, px, py);
  }
  top(image, px, py);
  if (link) {
    const other = state.buildings[link.id];
    drawRamps(renderer, style, other, size, link.drawX, link.drawY);
    walkers(other, link.x, link.y, WalkerGroup.linked);
  }
  if (deferred) return true;
  drawRamps(renderer, style, part, size, px, py);
  if (!walkersDrawn) walkers(part, x, y, WalkerGroup.beforeBricks);
  walkers(part, x, y, WalkerGroup.afterRamps);
  return true;
}
