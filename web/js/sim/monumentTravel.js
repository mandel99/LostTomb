/**
 * Monument worker travel: the per-part movement of walkers on a pyramid (stone masons, bricklayers, laborers and the
 * sled chain that follows a laborer). A walker with a nonzero monumentWalkMode does not take route steps; it moves along
 * the straight line between two parts of the monument, and its tile is derived from that progress.
 * Original owners: game/monuments/PyramidWorkers.c (MonumentWorkerBeginTravel, MonumentWorkerAdvanceTravel,
 * MonumentWorkerSnapToTarget, MonumentProbeNeighbor, MonumentMulDiv) and game/ui/UnitCommandUi.c (UnitTargetDirection).
 *
 * Walker fields used (named as the native record): monumentFromBuilding, monumentToBuilding, monumentFromPosition,
 * monumentToPosition, monumentTravelProgress and monumentTravelLength (16-bit), monumentWalkMode, x, y, gridOffset,
 * destinationX, destinationY, destinationGridOffset, direction, waitTicks.
 *
 * A walker that changes tile leaves the tile chain of its old tile and joins the new one (WalkerDetachFromTile and
 * WalkerAttachToTile on the city chain, tileChain.js); options.detach and options.attach replace them when given. The
 * piece selection, the ramp walk and the stonemason arrival that call these steps are pyramidWorkerSelection.js.
 */
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";
import { PYRAMID_PART_COUNTS, MASTABA_PART_COUNTS } from "./pyramidPlacementData.js";
import { PYRAMID_PART_SHAPES, MASTABA_PART_SHAPES } from "./pyramidShapeData.js";

/** Walker facings (walker/WalkerMotionIds.h WalkerDirection): top, top right, right, bottom right, bottom, bottom left, left, top left. */
const Facing = Object.freeze({ top: 0, right: 2, bottom: 4, left: 6 });

/** Style value of a mastaba (native pyramidStyle 5): it has its own part counts and shape table. */
const MASTABA_STYLE = 5;
/** Parts of a size variant in the shape tables: pyramid 144, mastaba 36 (native index = kind * 144 + part, kind * 36 + part). */
const PYRAMID_SHAPE_STRIDE = 144;
const MASTABA_SHAPE_STRIDE = 36;
/** Travel length unit per tile of distance (native length times fifteen, the progress per tile of a walker). */
const TRAVEL_UNITS_PER_TILE = 15;

/** Walk modes of a monument walker (monumentWalkMode): 0 none, 1 ramp position wait, 2 and 3 the two leg kinds of a part, 4 straight line between parts. */
export const MonumentWalkMode = Object.freeze({ none: 0, rampWait: 1, legSecond: 2, legFirst: 3, betweenParts: 4 });

/**
 * Neighbor grid offsets, four rows of three (native monumentNeighborOffsets, read from the pinned program). A row is
 * picked by the view rotation; a probe takes the first offset that lands on a part of the same monument.
 */
export const MONUMENT_NEIGHBOR_OFFSETS = Object.freeze([458, 2, 456, 454, 456, -2, -458, -2, -456, -454, -456, 2]);

/**
 * Wraps a number to a signed 16-bit value, as the native int16 stores do.
 * @param {number} value any integer
 * @returns {number} the value in -32768..32767
 */
function toInt16(value) {
  return (value << 16) >> 16;
}

/**
 * Scales a value to a percent of a denominator (native ScaleValueToPercent): value times 100 as 32 bits, divided
 * with truncation. A zero denominator gives zero, and a quotient outside 32 bits is the overflow status.
 * @param {number} value numerator
 * @param {number} denominator divisor
 * @returns {{overflow: boolean, value: number}} the percent, or overflow when the quotient does not fit 32 bits
 */
function scaleToPercent(value, denominator) {
  if (denominator === 0) return { overflow: false, value: 0 };
  const quotient = Math.trunc(Math.imul(value, 100) / denominator);
  if (quotient < -2147483648 || quotient > 2147483647) return { overflow: true, value: 0 };
  return { overflow: false, value: quotient };
}

/**
 * Facing from one tile toward another (native UnitTargetDirection): the slope in percent picks the straight facing when
 * the slope is steeper than four to one, otherwise a diagonal. Equal tiles give the top facing.
 * @param {number} x start column
 * @param {number} y start row
 * @param {number} targetX target column
 * @param {number} targetY target row
 * @returns {number} facing 0 to 7
 */
export function unitTargetDirection(x, y, targetX, targetY) {
  const dx = Math.abs(targetX - x);
  const dy = Math.abs(targetY - y);
  let ratio = 100;
  if (dy < dx || dx < dy) {
    const percent = dy < dx ? scaleToPercent(dx, dy) : scaleToPercent(dy, dx);
    if (percent.overflow) return Facing.top;
    ratio = dy < dx ? percent.value : -percent.value;
  }
  if (x === targetX) {
    if (targetY < y) return Facing.top;
    if (y < targetY) return Facing.bottom;
  }
  if (targetX < x) {
    if (y === targetY) return Facing.left;
    if (targetY < y) return ratio > 399 ? Facing.left : (((ratio < -399 ? 1 : 0) - 1) & 7);
    return ratio > 399 ? Facing.left : (ratio > -400 ? 1 : 0) + 4;
  }
  if (targetX > x) {
    if (y === targetY) return Facing.right;
    if (y <= targetY) return ratio > 399 ? Facing.right : (ratio < -399 ? 1 : 0) + 3;
    return ratio > 399 ? Facing.right : (ratio > -400 ? 1 : 0);
  }
  return Facing.top;
}

/**
 * Rotated shape of a part (native shape arithmetic of BeginTravel and AdvanceTravel): shapes 0 to 3 turn within 0 to 3,
 * shapes 4 to 7 turn within 4 to 7 (wrapping by four), by the view rotation.
 * @param {{pyramidStyle?: number, orientation?: number}} state city state with the monument style and view orientation
 * @param {{pyramidSizeVariant: number, subtype: number}} part building record of the part
 * @returns {number} rotated shape 0 to 7
 */
export function rotatedPartShape(state, part) {
  const mastaba = (state.pyramidStyle ?? 0) === MASTABA_STYLE;
  const index = mastaba ? part.pyramidSizeVariant * MASTABA_SHAPE_STRIDE + part.subtype
    : part.pyramidSizeVariant * PYRAMID_SHAPE_STRIDE + part.subtype;
  let shape = (mastaba ? MASTABA_PART_SHAPES : PYRAMID_PART_SHAPES)[index];
  const rotation = Math.floor((state.orientation ?? 0) / 2);
  if (shape < 4) {
    shape += rotation;
    if (shape >= 4) shape -= 4;
  } else if (shape < 8) {
    shape += rotation;
    if (shape >= 8) shape -= 4;
  }
  return shape;
}

/**
 * Starts a leg of travel from the walker's current target part to another part (native MonumentWorkerBeginTravel): the
 * old target becomes the source, the walker's destination is the part's tile, the progress restarts and the length is the
 * straight distance times fifteen. With selectAction the rotated shape of the part picks the walk mode (shapes 0, 1, 4
 * and 7 give mode 3, others mode 2).
 * @param {{buildings: Array<Object>, pyramidStyle?: number, orientation?: number}} state city state
 * @param {Object} walker walker record that travels
 * @param {number} buildingId building id of the part the walker travels to
 * @param {number} position position stored as the walker's target position
 * @param {boolean} selectAction true to choose the walk mode from the part's shape
 * @returns {void}
 */
export function beginMonumentTravel(state, walker, buildingId, position, selectAction) {
  const destination = state.buildings[buildingId];
  const oldSource = walker.monumentFromBuilding ?? 0;
  walker.monumentFromBuilding = walker.monumentToBuilding ?? 0;
  walker.monumentFromPosition = walker.monumentToPosition ?? 0;
  walker.monumentToBuilding = buildingId;
  walker.monumentToPosition = toInt16(position);
  walker.destinationX = destination.x;
  walker.destinationY = destination.y;
  walker.destinationGridOffset = destination.gridOffset;
  const dx = walker.destinationX - walker.x;
  const dy = walker.destinationY - walker.y;
  walker.monumentTravelProgress = 0;
  const length = Math.floor(Math.sqrt((Math.imul(dx, dx) + Math.imul(dy, dy)) | 0));
  walker.monumentTravelLength = toInt16(length * TRAVEL_UNITS_PER_TILE);
  const previous = state.buildings[oldSource];
  walker.direction = unitTargetDirection(previous.x, previous.y, destination.x, destination.y);
  if (!selectAction) return;
  const shape = rotatedPartShape(state, destination);
  walker.monumentWalkMode = (shape === 0 || shape === 1 || shape === 4 || shape === 7)
    ? MonumentWalkMode.legFirst : MonumentWalkMode.legSecond;
}

/**
 * Moves the walker to the tile of the part nearest to a probe of the grid neighbors (native MonumentProbeNeighbor): the
 * first of the three offsets of a row that lands on a part of the same monument (building ids first to last) gives the tile.
 * @param {{buildings: Array<Object>, grids: {buildingIds: ArrayLike<number>}}} state city state
 * @param {number} cell grid index to probe around
 * @param {number} row row of MONUMENT_NEIGHBOR_OFFSETS
 * @param {number} first first building id of the monument
 * @param {number} last last building id of the monument
 * @param {{x: number, y: number}} tile tile that is kept when no probe hits and replaced when one does
 * @returns {void}
 */
function probeNeighbor(state, cell, row, first, last, tile) {
  for (let i = 0; i < 3; i++) {
    const candidate = state.grids.buildingIds[cell + MONUMENT_NEIGHBOR_OFFSETS[row * 3 + i]];
    if (candidate >= first && candidate <= last) {
      tile.x = state.buildings[candidate].x;
      tile.y = state.buildings[candidate].y;
      break;
    }
  }
}

/**
 * Part count of the monument a part belongs to (native pyramidPartCounts and mastabaPartCounts by size variant).
 * @param {{pyramidStyle?: number}} state city state with the monument style
 * @param {number} kind size variant
 * @returns {number} number of parts
 */
function partCountOf(state, kind) {
  return (state.pyramidStyle ?? 0) === MASTABA_STYLE ? MASTABA_PART_COUNTS[kind] : PYRAMID_PART_COUNTS[kind];
}

/**
 * Advances a walker along its leg between two parts and puts it on the matching tile (native MonumentWorkerAdvanceTravel).
 * The progress grows by amount up to the leg length. The facing is the direction from the source to the destination part
 * (top when there is no source). With no source the walker stands at the destination part. In mode 4 the tile is the part
 * under the point of the straight line at the current progress, then the neighbor probe of the view rotation. In the
 * other modes the shape of the source part chooses between the source and the destination part's tile, and shapes 0 and 7
 * probe the source part's neighbors.
 * @param {{buildings: Array<Object>, walkers: Array<Object>, grids: {buildingIds: ArrayLike<number>}, gridStart: number,
 *   pyramidStyle?: number, orientation?: number}} state city state
 * @param {Object} walker walker record that travels
 * @param {number} amount progress added to the leg (signed 16 bits)
 * @param {{currentWalker?: Object, detach?: (walker: Object) => void, attach?: (walker: Object) => void}} [options]
 *   currentWalker is the walker whose facing picks the leg side in the shape rule (native currentWalkerId; defaults to
 *   the travelling walker); detach and attach stand in for the tile chain of the native walker grid
 * @returns {boolean} true when the leg is complete (also when it has no length)
 */
export function advanceMonumentTravel(state, walker, amount, options = {}) {
  if (walker.monumentTravelLength < 1) return true;
  walker.monumentTravelProgress = toInt16(walker.monumentTravelProgress + amount);
  let progress = walker.monumentTravelProgress;
  let length = walker.monumentTravelLength;
  const complete = progress >= length;
  if (complete) walker.monumentTravelProgress = length;
  const from = walker.monumentFromBuilding;
  const to = walker.monumentToBuilding;
  const source = state.buildings[from];
  const destination = state.buildings[to];
  walker.direction = from !== 0 ? unitTargetDirection(source.x, source.y, destination.x, destination.y) : Facing.top;
  const rotation = Math.floor((state.orientation ?? 0) / 2);
  const tile = { x: 0, y: 0 };
  let cell;
  if (from === 0) {
    tile.x = destination.x;
    tile.y = destination.y;
    cell = mapTileGridIndex(tile.x, tile.y, state.gridStart);
  } else if (walker.monumentWalkMode === MonumentWalkMode.betweenParts) {
    const first = from - source.subtype;
    const last = partCountOf(state, source.pyramidSizeVariant) + first - 1;
    progress = walker.monumentTravelProgress;
    length = walker.monumentTravelLength;
    tile.y = source.y + Math.trunc(Math.imul(destination.y - source.y, progress) / length);
    tile.x = source.x + Math.trunc(Math.imul(destination.x - source.x, progress) / length);
    cell = mapTileGridIndex(tile.x, tile.y, state.gridStart);
    const selected = state.buildings[state.grids.buildingIds[cell]];
    tile.x = selected.x;
    tile.y = selected.y;
    cell = selected.gridOffset;
    probeNeighbor(state, cell, rotation, first, last, tile);
    cell = mapTileGridIndex(tile.x, tile.y, state.gridStart);
  } else {
    const shape = rotatedPartShape(state, source);
    const current = options.currentWalker ?? walker;
    let facing = ((current.direction << 24) >> 24) - (state.orientation ?? 0) + 1;
    if (facing < 0) facing += 8;
    const selected = (shape === 1 || shape === 3 || (shape === 5 && facing >= 2 && facing <= 5)) ? destination : source;
    tile.x = selected.x;
    tile.y = selected.y;
    cell = selected.gridOffset;
    if (shape === 0 || shape === 7) {
      const first = from - source.subtype;
      const last = partCountOf(state, source.pyramidSizeVariant) + first - 1;
      probeNeighbor(state, source.gridOffset, (rotation - 2) & 3, first, last, tile);
      cell = mapTileGridIndex(tile.x, tile.y, state.gridStart);
    }
  }
  if (walker.x !== tile.x || walker.y !== tile.y) {
    const steps = tileChainSteps(state, options);
    steps.detach(walker);
    walker.x = tile.x;
    walker.y = tile.y;
    walker.gridOffset = cell;
    steps.attach(walker);
  } else {
    walker.gridOffset = cell;
  }
  return complete;
}

/**
 * Tile chain steps of a monument walker: the hooks of the options when given, else the city chain (native
 * WalkerDetachFromTile and WalkerAttachToTile).
 * @param {Object} state city state with grids and walkers
 * @param {{detach?: (walker: Object) => void, attach?: (walker: Object) => void}} options caller hooks
 * @returns {{detach: (walker: Object) => void, attach: (walker: Object) => void}} the two steps
 */
export function tileChainSteps(state, options = {}) {
  const chain = options.detach && options.attach ? null : ensureTileChain(state);
  return {
    detach: options.detach ?? ((walker) => { if (chain) detachFromTile(chain, walker); }),
    attach: options.attach ?? ((walker) => { if (chain) attachToTile(chain, walker); }),
  };
}

/**
 * Puts a walker on the destination tile of the walker that is being updated and records the position of its target part
 * (native MonumentWorkerSnapToTarget): the position is the part's column plus six times its row, and the wait restarts.
 * @param {{buildings: Array<Object>}} state city state
 * @param {Object} walker walker record that is moved
 * @param {Object} current walker whose destination is used (native currentWalkerId)
 * @param {{detach?: (walker: Object) => void, attach?: (walker: Object) => void}} [options] tile chain hooks
 * @returns {void}
 */
export function snapMonumentWalkerToTarget(state, walker, current, options = {}) {
  const steps = tileChainSteps(state, options);
  steps.detach(walker);
  walker.x = current.destinationX;
  walker.y = current.destinationY;
  walker.gridOffset = current.destinationGridOffset;
  steps.attach(walker);
  const target = state.buildings[walker.monumentToBuilding];
  walker.monumentToPosition = toInt16(target.pyramidWorkColumn + target.pyramidWorkRow * 6);
  walker.waitTicks = 0;
}
