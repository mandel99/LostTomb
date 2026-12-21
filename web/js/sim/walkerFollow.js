/**
 * Follow-closely walker behaviour: a follower keeps a fixed number of ticks behind its leader. It copies the leader's
 * animation frame and facing, stands on the leader's tile `delay` ticks of progress later, and on a pyramid it copies the
 * leader's monument travel leg.
 * Original owner: game/walker/FollowAndAttackLive.c (WalkerFollowCloselyLive).
 *
 * Not ported: the diagnostic text the native code writes when a follower leaves a pyramid (OutputDebugString only).
 */
import { advanceMonumentTravel } from "./monumentTravel.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";

/** Row length of the city grid (native 228 cells per row). */
const GRID_SIZE = 228;
/** Ticks of progress on one tile (native 15 progress steps per tile). */
const PROGRESS_PER_TILE = 15;
/** Progress at which a walker steps onto its next tile. */
const PROGRESS_MOVE_TILE = 8;
/** Terrain flag bits (game/map/TerrainFlags.h): water, road and the floor of a monument. */
const TerrainBit = Object.freeze({ water: 4, road: 64, monumentFloor: 2 ** 30 });
/** Ticks a follower keeps its height ramp on a bridge tile (native 18). */
const BRIDGE_HEIGHT_TICKS = 18;

/**
 * Target height of a follower on a bridge piece (native switch of WalkerFollowCloselyLive): piece 0 is flat, pieces
 * 1 and 4 rise to 15, piece 2 to 27, pieces 3, 6, 7, 8, 9 and 10 to 14, pieces 5 and 13 to 30; any other piece uses 36.
 * @param {number} piece bridge piece of the tile (state.grids.tileDirection)
 * @returns {number} target height
 */
function bridgeTargetHeight(piece) {
  switch (piece) {
    case 0: return 0;
    case 1: case 4: return 15;
    case 2: return 27;
    case 3: case 6: case 7: case 8: case 9: case 10: return 14;
    case 5: case 13: return 30;
    default: return 36;
  }
}

/**
 * Wraps a number into the signed byte range (native int8 progressOnTile).
 * @param {number} value integer
 * @returns {number} the value as a signed byte
 */
function toInt8(value) {
  return (value << 24) >> 24;
}

/**
 * Steps a follower onto its leader's tile: detaches it from its old tile, takes the leader's position, attaches it to the
 * new tile and updates its road flag and bridge height ramp.
 * @param {Object} state city state with grids
 * @param {Object} walker follower record
 * @param {Object} leader leader record
 * @param {import("./tileChain.js").TileChain|null} chain tile chain
 * @returns {void}
 */
function stepOntoLeaderTile(state, walker, leader, chain) {
  if (chain) detachFromTile(chain, walker);
  const oldX = walker.x;
  const oldY = walker.y;
  walker.x = leader.x;
  walker.y = leader.y;
  walker.gridOffset = (state.gridStart ?? state.mapOrigin ?? 0) + walker.x + walker.y * GRID_SIZE;
  if (walker.x !== oldX || walker.y !== oldY) {
    walker.previousX = oldX;
    walker.previousY = oldY;
  }
  if (chain) attachToTile(chain, walker);
  const terrain = state.grids?.terrain?.[walker.gridOffset] ?? 0;
  if (!(terrain & (TerrainBit.road | TerrainBit.monumentFloor))) {
    walker.isOnRoad = 0;
    return;
  }
  walker.isOnRoad = 1;
  if (terrain & TerrainBit.water) {
    walker.heightAdjustedTicks = BRIDGE_HEIGHT_TICKS;
    walker.targetHeight = bridgeTargetHeight(state.grids?.tileDirection?.[walker.gridOffset] ?? 0);
  }
}

/**
 * Settles the height of a follower and its ghost flag at the end of a follow step (native tail of
 * WalkerFollowCloselyLive): a walker on a bridge ramp is a ghost while it climbs; otherwise it sinks back to ground.
 * @param {Object} walker follower record
 * @returns {void}
 */
function settleHeight(walker) {
  if (walker.heightAdjustedTicks) {
    walker.heightAdjustedTicks -= 1;
    if (walker.heightAdjustedTicks) {
      walker.isGhost = 1;
      if (walker.currentHeight < walker.targetHeight) walker.currentHeight += 1;
      if (walker.currentHeight > walker.targetHeight) walker.currentHeight -= 1;
      return;
    }
  } else if (walker.currentHeight) {
    walker.currentHeight -= 1;
    return;
  }
  walker.isGhost = 0;
}

/**
 * Makes a walker follow a leader closely (native WalkerFollowCloselyLive).
 * Off a pyramid the follower's progress on its tile is the leader's progress minus `delay` (wrapped by 15); when it
 * reaches 8 it steps onto the leader's tile, and when it reaches 0 it takes the leader's facing. On a pyramid, the
 * follower copies the leader's monument leg: it travels the leg the leader is on, travels the leader's earlier leg, or
 * starts the leader's leg when it has finished its own. The animation frame is always the leader's.
 * @param {Object} state city state with grids, buildings, gridStart and walkers
 * @param {Object} walker follower record
 * @param {Object} leader leader record
 * @param {number} amount monument travel progress per tick
 * @param {number} delay ticks the follower stays behind the leader
 * @returns {void}
 */
export function followClosely(state, walker, leader, amount, delay) {
  const chain = ensureTileChain(state);
  const travel = {
    detach: (record) => { if (chain) detachFromTile(chain, record); },
    attach: (record) => { if (chain) attachToTile(chain, record); },
  };
  let sync = false;
  for (;;) {
    if (walker.x === walker.sourceX && walker.y === walker.sourceY) walker.isGhost = 1;
    if (!walker.monumentWalkMode) break;
    if (leader.monumentWalkMode) {
      if (walker.monumentToBuilding === leader.monumentToBuilding) {
        if (walker.monumentTravelProgress + delay < leader.monumentTravelProgress) {
          advanceMonumentTravel(state, walker, amount, travel);
        }
        walker.animationFrame = leader.animationFrame;
        return;
      }
      if (walker.monumentToBuilding === leader.monumentFromBuilding
        && !advanceMonumentTravel(state, walker, amount, travel)) {
        walker.animationFrame = leader.animationFrame;
        return;
      }
      sync = true;
      break;
    }
    walker.monumentWalkMode = 0;
  }
  if (!sync && leader.monumentWalkMode) {
    walker.progressOnTile = toInt8(walker.progressOnTile + 1);
    if (walker.progressOnTile <= PROGRESS_MOVE_TILE) {
      walker.animationFrame = leader.animationFrame;
      return;
    }
    walker.progressOnTile = 0;
    sync = true;
  }
  if (sync) {
    walker.monumentWalkMode = leader.monumentWalkMode;
    walker.monumentTravelLength = leader.monumentTravelLength;
    const progress = leader.monumentTravelProgress - delay;
    walker.monumentTravelProgress = progress < 0 ? 0 : progress;
    walker.monumentFromBuilding = leader.monumentFromBuilding;
    walker.monumentToBuilding = leader.monumentToBuilding;
    walker.monumentFromPosition = leader.monumentFromPosition;
    walker.monumentToPosition = leader.monumentToPosition;
    walker.direction = leader.direction;
    advanceMonumentTravel(state, walker, 0, travel);
    walker.animationFrame = leader.animationFrame;
    return;
  }
  let phase = leader.progressOnTile - delay;
  if (phase < 0) phase += PROGRESS_PER_TILE;
  walker.progressOnTile = toInt8(phase);
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) stepOntoLeaderTile(state, walker, leader, chain);
  if (walker.progressOnTile === 0) {
    walker.previousDirection = walker.direction;
    walker.direction = leader.direction;
  }
  settleHeight(walker);
  walker.animationFrame = leader.animationFrame;
}
