/**
 * Walker images of the guild builders: the carpenter, the bricklayer and the stone mason. Port of the image selection at the
 * end of WalkerCarpenterActionLive, WalkerBricklayerActionLive and WalkerStonemasonActionLive and of the two waiting
 * animations (BricklayerWaitImage, StonemasonWaitImage) of game/walker/CarpenterLive.c. The groups are bound in
 * game/platform/WindowsSimulation.c (the CarpenterLive, BricklayerLive and StonemasonLive records).
 *
 * The image offset is frame * DIRECTION_COUNT plus the facing relative to the city orientation; the host adds the group's
 * first image (walkerImage in walkerImages.js reads imageGroup and imageOffset).
 */
import { WALKER_DIRECTION_COUNT, BuilderImageGroup, MIGRANT_CORPSE_OFFSETS } from "./walkerImages.js";
import { createCrtRandom, crtRandomNext } from "./random.js";
import { CarpenterAction, BricklayerAction, StonemasonAction } from "./pyramidWorkerSelection.js";

/** Action state of a dying walker (WalkerActionIds.h). */
const ACTION_DYING = 4;
/** Ticks the guild's block delay counts before the builder shows the lay animation (guildBuildDelays[0]). */
const BUILD_DELAY = 41;
/** Frames of the bricklayer's carry animation before it wraps (native 9). */
const BRICKLAYER_CARRY_FRAMES = 9;
/** Frames of the stone mason's work animation before it wraps (native 7). */
const STONEMASON_WORK_FRAMES = 7;
/** Frames of the bricklayer's work animation (native waitTicks % 23). */
const BRICKLAYER_WORK_FRAMES = 23;
/** Step multiplier of the waiting animation per walker id (native 13). */
const WAIT_STEP_ID_FACTOR = 13;
/** Length of one phase of the waiting animation: the bricklayer's carry frames, the stone mason's carry frames. */
const WAIT_PHASE_BRICKLAYER = 9;
const WAIT_PHASE_STONEMASON = 12;

/** The builder kinds, with their action states for waiting and working (CarpenterLive.c enums). */
export const BuilderKind = Object.freeze({
  carpenter: Object.freeze({ groups: BuilderImageGroup.carpenter, working: CarpenterAction.working }),
  bricklayer: Object.freeze({ groups: BuilderImageGroup.bricklayer, waiting: BricklayerAction.waiting, working: BricklayerAction.working }),
  stonemason: Object.freeze({ groups: BuilderImageGroup.stonemason, waiting: StonemasonAction.waiting, working: StonemasonAction.working }),
});

/**
 * Image facing of a builder: its direction as a signed byte minus the city orientation, plus the direction count when
 * negative (native direction / imageDirection computation).
 * @param {Object} state city state with orientation
 * @param {Object} walker builder record
 * @returns {number} image facing
 */
function imageFacing(state, walker) {
  const direction = ((walker.direction << 24) >> 24) - (state.orientation ?? 0);
  return direction < 0 ? direction + WALKER_DIRECTION_COUNT : direction;
}

/**
 * The waiting animation of a waiting bricklayer or stone mason (native BricklayerWaitImage, StonemasonWaitImage): carry
 * poses by the wait step; in the third phase the figure sometimes turns by one direction. In the idle step of that phase the
 * image stays unchanged.
 * @param {Object} state city state (the CRT random is created on first use)
 * @param {Object} walker builder record
 * @param {{carry: number}} groups the builder's image groups
 * @param {number} phase length of one phase of the animation
 * @param {number} direction image facing
 * @returns {void}
 */
function waitingImage(state, walker, groups, phase, direction) {
  const step = (walker.waitTicks >> 1) + walker.id * WAIT_STEP_ID_FACTOR;
  const pose = (offset) => {
    walker.imageGroup = groups.carry;
    walker.imageOffset = offset;
  };
  switch (Math.trunc(step / phase) & 3) {
    case 0: pose(((step >> 2) & 1) * WALKER_DIRECTION_COUNT + direction); break;
    case 1: pose((step % phase) * WALKER_DIRECTION_COUNT + direction); break;
    case 2: {
      /* In the idle steps of this phase the native leaves imageId unchanged. */
      if ((step & 7) !== 4) break;
      state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
      switch (crtRandomNext(state.crtRandom) & 3) {
        case 0: walker.direction = (walker.direction + 1) & 7; break;
        case 1: walker.direction = (walker.direction - 1) & 7; break;
        default: break;
      }
      pose(direction);
      break;
    }
    default: pose(direction); break;
  }
}

/**
 * Sets the image of a builder at the end of its tick (native image selection of the three builder actions).
 * @param {Object} state city state with orientation
 * @param {Object} walker builder record (imageGroup, imageOffset, animationFrame and direction may change)
 * @param {{groups: Object, waiting?: number, working: number}} kind BuilderKind entry
 * @param {boolean} started true when the block step began the pyramid phase in this tick (native `started`)
 * @returns {void}
 */
export function refreshBuilderImage(state, walker, kind, started) {
  const groups = kind.groups;
  const direction = imageFacing(state, walker);
  walker.imageDirection = direction;
  const action = walker.actionState;
  if (action === ACTION_DYING) {
    walker.imageGroup = groups.corpse;
    walker.imageOffset = MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2)];
  } else if (kind.waiting !== undefined && action === kind.waiting) {
    waitingImage(state, walker, groups, kind === BuilderKind.bricklayer ? WAIT_PHASE_BRICKLAYER : WAIT_PHASE_STONEMASON, direction);
  } else if (action === kind.working && kind !== BuilderKind.carpenter) {
    if (kind === BuilderKind.bricklayer) {
      if (started && walker.waitTicks < BUILD_DELAY) {
        if (walker.animationFrame >= BRICKLAYER_CARRY_FRAMES) walker.animationFrame = 0;
        walker.imageGroup = groups.carry;
        walker.imageOffset = walker.animationFrame * WALKER_DIRECTION_COUNT + direction;
      } else {
        walker.imageGroup = groups.work;
        walker.imageOffset = (walker.waitTicks % BRICKLAYER_WORK_FRAMES) * WALKER_DIRECTION_COUNT + direction;
      }
    } else if (started && walker.waitTicks < BUILD_DELAY) {
      walker.imageGroup = groups.carry;
      walker.imageOffset = walker.animationFrame * WALKER_DIRECTION_COUNT + direction;
    } else {
      if (walker.animationFrame >= STONEMASON_WORK_FRAMES) walker.animationFrame = 0;
      walker.imageGroup = groups.work;
      walker.imageOffset = walker.animationFrame * WALKER_DIRECTION_COUNT + direction;
    }
  } else if (action === kind.working) {
    walker.imageGroup = groups.work;
    walker.imageOffset = (walker.animationFrame >> 1) * WALKER_DIRECTION_COUNT + direction;
  } else {
    walker.imageGroup = groups.walk;
    walker.imageOffset = walker.animationFrame * WALKER_DIRECTION_COUNT + direction;
  }
}
