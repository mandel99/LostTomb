/**
 * Work-spot animation of the monuments (native game/rendering/MonumentSpotAnimation.c). A work spot is a small
 * state machine that plays one animation sequence of a script, then picks the next sequence from the transition
 * table of the script. The scripts are passed in as data (the scene tables of MonumentSceneData.c are in
 * monumentSceneData.js), so this module holds only the state machine, the draw lookup and the group dispatch.
 *
 * A script is {positions: [{x, y}], images: [{imageGroup, imageOffset, frames, frameStep}],
 * sequences: [{positionFrom, positionTo, images, lastFrame, imageAdd: [4], imageAddReverse: [4]}],
 * transitions: [row] where each row holds five {sequence, reverse} entries (the header, then up to four choices),
 * xOffset, yOffset}. A header with sequence below zero marks the start row.
 */
import { crtRandomNext } from "./random.js";

/** Views (rotations) of every animation position list (native MonumentAnimationViews). */
export const MONUMENT_ANIM_VIEWS = 4;

/** Choices a transition row can hold besides its header (native loops of four choices). */
const CHOICE_LIMIT = 4;

/**
 * Modes of a work spot. Mode `transition` (0, the default play) chooses the next sequence at the end; `once` stops at
 * the last frame, `hold` freezes, `idle` is not animated. The name of mode 0 is internal to the port.
 */
export const MonumentSpotMode = Object.freeze({ transition: 0, once: 1, hold: 2, idle: 3 });

/** Count of work spots of each fixed-size group (native AnimateWorkSpots call counts). */
export const MONUMENT_GROUP_SPOT_COUNTS = Object.freeze({
  sphinx: 22, sunTemple: 13, library: 27, abuSimbel: 56, caesareum: 27, lighthouse: 15,
});

/** Work spots of each royal tomb group and their count (native RoyalTombAnimateWorkSpots). */
const ROYAL_TOMB_GROUPS = 25;
const ROYAL_TOMB_GROUP_SPOTS = 3;

/** Work-spot counts of the obelisk kinds (native ObeliskAnimateWorkSpots). */
const SMALL_OBELISK_SPOTS = 10;
const LARGE_OBELISK_SPOTS = 18;

/**
 * Creates a work spot that is idle and has no sequence.
 * @param {number} script index of the script the spot plays
 * @returns {{script: number, sequence: number, frame: number, workRemaining: number, mode: number, walkerId: number,
 *   walkerAction: number, reverse: number}} the new spot
 */
export function createMonumentSpot(script) {
  return {
    script, sequence: -1, frame: 0, workRemaining: 0, mode: MonumentSpotMode.idle,
    walkerId: 0, walkerAction: 0, reverse: 0,
  };
}

/**
 * Counts the choices of a transition row: entries after the header with a sequence, at most four.
 * @param {Array<{sequence: number}>} row five transition entries (header first)
 * @returns {number} the number of choices
 */
function choiceCountOf(row) {
  let count = 0;
  while (count < CHOICE_LIMIT && row[count + 1] && row[count + 1].sequence >= 0) count++;
  return count;
}

/**
 * Picks one choice of a row with the CRT random generator.
 * @param {Array<{sequence: number, reverse: number}>} row five transition entries (header first)
 * @param {number} count choices of the row, above zero
 * @param {{seed: number}} random CRT random state
 * @returns {{sequence: number, reverse: number}} the chosen entry
 */
function pickChoice(row, count, random) {
  return row[1 + (crtRandomNext(random) % count)];
}

/**
 * Starts a work spot in a mode: it chooses a start sequence from the start row of its script (native
 * MonumentSpotStart) and its first frame, the last one when the sequence plays in reverse. The spot stays without a
 * sequence when the script has no usable start row.
 * @param {Object} spot work spot (see createMonumentSpot)
 * @param {number} mode a MonumentSpotMode value
 * @param {Array<Object>} scripts all monument animation scripts
 * @param {{seed: number}} random CRT random state
 * @returns {void}
 */
export function monumentSpotStart(spot, mode, scripts, random) {
  spot.mode = mode;
  if (spot.script < 0 || spot.script >= scripts.length) return;
  const script = scripts[spot.script];
  spot.sequence = -1;
  const transitions = script.transitions ?? [];
  if (transitions.length <= 0) return;
  const row = transitions.find((candidate) => candidate[0].sequence < 0);
  if (!row) return;
  const count = choiceCountOf(row);
  if (count === 0) return;
  const choice = pickChoice(row, count, random);
  spot.sequence = choice.sequence;
  spot.reverse = choice.reverse;
  if (spot.sequence < 0 || spot.sequence >= script.sequences.length) {
    spot.sequence = -1;
    return;
  }
  spot.frame = spot.reverse !== 0 ? script.sequences[spot.sequence].lastFrame : 0;
}

/**
 * Moves a work spot by one frame and, at the end of its sequence, chooses the next one (native MonumentSpotAnimate).
 * A spot tied to a walker stops and goes idle when the walker's action differs from the one it was bound to.
 * @param {Object} spot work spot (see createMonumentSpot)
 * @param {Array<Object>} scripts all monument animation scripts
 * @param {Array<{actionState: number}>} walkers walker records indexed by walker id
 * @param {{seed: number}} random CRT random state
 * @returns {void}
 */
export function monumentSpotAnimate(spot, scripts, walkers, random) {
  if (spot.walkerId !== 0 && walkers[spot.walkerId]?.actionState !== spot.walkerAction) {
    spot.walkerId = 0;
    spot.walkerAction = 0;
    spot.mode = MonumentSpotMode.idle;
    return;
  }
  if (spot.mode === MonumentSpotMode.hold || spot.mode === MonumentSpotMode.idle) return;
  if (spot.script < 0 || spot.script >= scripts.length) return;
  const script = scripts[spot.script];
  if (spot.sequence < 0 || spot.sequence >= script.sequences.length) return;
  const sequence = script.sequences[spot.sequence];
  spot.frame += spot.reverse !== 0 ? -1 : 1;
  if (spot.frame >= 0 && spot.frame <= sequence.lastFrame) return;

  if (spot.mode === MonumentSpotMode.once) {
    spot.frame = spot.frame > sequence.lastFrame ? sequence.lastFrame : 0;
    return;
  }
  const row = (script.transitions ?? []).find((candidate) =>
    candidate[0].sequence === spot.sequence && candidate[0].reverse === spot.reverse);
  if (!row) {
    monumentSpotStart(spot, MonumentSpotMode.idle, scripts, random);
    return;
  }
  const count = choiceCountOf(row);
  if (count === 0) {
    monumentSpotStart(spot, MonumentSpotMode.idle, scripts, random);
    return;
  }
  const choice = pickChoice(row, count, random);
  spot.sequence = choice.sequence;
  spot.reverse = choice.reverse;
  if (spot.sequence < 0 || spot.sequence >= script.sequences.length) {
    monumentSpotStart(spot, MonumentSpotMode.idle, scripts, random);
    return;
  }
  spot.frame = spot.reverse !== 0 ? script.sequences[spot.sequence].lastFrame : 0;
}

/**
 * Integer division that keeps the 32-bit wrap of the native difference product, truncating toward zero.
 * @param {number} difference change of the coordinate over the sequence
 * @param {number} frame current frame
 * @param {number} lastFrame last frame of the sequence (above zero)
 * @returns {number} the scaled change
 */
function scaledDifference(difference, frame, lastFrame) {
  return Math.trunc(Math.imul(difference, frame) / lastFrame);
}

/**
 * Draw position and image of a work spot in one view (native GetDrawInfoForView). Returns zeros when the spot is idle
 * or its references are out of range, as the native does.
 * @param {Object} context draw context {scripts, groups: [{firstImage}], images: [{spriteOffsetX, spriteOffsetY}]}
 * @param {Object} spot work spot
 * @param {number} view view index 0 to MONUMENT_ANIM_VIEWS - 1
 * @returns {{x: number, y: number, image: number}} the position in pixels and the sprite image index
 */
export function monumentSpotDrawInfo(context, spot, view) {
  const empty = { x: 0, y: 0, image: 0 };
  if (spot.mode === MonumentSpotMode.idle || spot.script < 0 || spot.script >= context.scripts.length) return empty;
  const script = context.scripts[spot.script];
  if (spot.sequence < 0 || spot.sequence >= script.sequences.length) return empty;
  const sequence = script.sequences[spot.sequence];
  const imageAdd = spot.reverse !== 0 ? sequence.imageAddReverse[view] : sequence.imageAdd[view];
  if (imageAdd < 0 || sequence.images < 0 || sequence.images >= script.images.length) return empty;
  // The position table holds four entries, one per view, for every position.
  const positionCount = script.positions.length / MONUMENT_ANIM_VIEWS;
  if (sequence.positionFrom < 0 || sequence.positionFrom >= positionCount ||
      sequence.positionTo < 0 || sequence.positionTo >= positionCount) return empty;
  if (spot.frame < 0 || spot.frame > sequence.lastFrame) return empty;

  const images = script.images[sequence.images];
  const from = script.positions[sequence.positionFrom * MONUMENT_ANIM_VIEWS + view];
  const to = script.positions[sequence.positionTo * MONUMENT_ANIM_VIEWS + view];
  const image = (spot.frame % images.frames) * images.frameStep +
    context.groups[images.imageGroup].firstImage + images.imageOffset + imageAdd;
  const known = context.images.length <= image ? 0 : image;
  const x = scaledDifference(to.x - from.x, spot.frame, sequence.lastFrame) + script.xOffset + from.x -
    context.images[known].spriteOffsetX;
  const y = scaledDifference(to.y - from.y, spot.frame, sequence.lastFrame) + script.yOffset + from.y -
    context.images[known].spriteOffsetY;
  return { x: x | 0, y: y | 0, image };
}

/**
 * Draw info of a work spot for the map orientation (native MonumentSpotGetDrawInfo, view = orientation / 2).
 * @param {Object} context draw context (see monumentSpotDrawInfo) with mapOrientation
 * @param {Object} spot work spot
 * @returns {{x: number, y: number, image: number}} the draw info
 */
export function monumentSpotDrawInfoForOrientation(context, spot) {
  return monumentSpotDrawInfo(context, spot, Math.trunc(context.mapOrientation / 2));
}

/**
 * Animates every spot of a group list (native AnimateWorkSpots).
 * @param {Array<{spot: Object}>} bindings work-spot bindings
 * @param {number} count number of bindings to animate
 * @param {Array<Object>} scripts monument animation scripts
 * @param {Array<Object>} walkers walker records
 * @param {{seed: number}} random CRT random state
 * @returns {void}
 */
function animateSpots(bindings, count, scripts, walkers, random) {
  const limit = Math.min(count, bindings.length);
  for (let index = 0; index < limit; index++) {
    monumentSpotAnimate(bindings[index].spot, scripts, walkers, random);
  }
}

/**
 * Animates the obelisk work spots of the first unfinished obelisk (native ObeliskAnimateWorkSpots). Nothing happens
 * when no obelisk is unfinished.
 * @param {Object} obelisks {findIncomplete: () => building id, buildingTypeOf: (id) => type, small, large: bindings,
 *   smallType: type value of the small obelisk}
 * @param {Array<Object>} scripts monument animation scripts
 * @param {Array<Object>} walkers walker records
 * @param {{seed: number}} random CRT random state
 * @returns {void}
 */
function animateObelisks(obelisks, scripts, walkers, random) {
  const id = obelisks.findIncomplete();
  if (!id) return;
  const isSmall = obelisks.buildingTypeOf(id) === obelisks.smallType;
  const bindings = isSmall ? obelisks.small : obelisks.large;
  animateSpots(bindings, isSmall ? SMALL_OBELISK_SPOTS : LARGE_OBELISK_SPOTS, scripts, walkers, random);
}

/**
 * Animates every monument work spot once (native MonumentAnimateAll), in the native group order.
 * @param {{sphinx: Array, sunTemple: Array, library: Array, abuSimbel: Array, caesareum: Array, lighthouse: Array,
 *   royalTomb: Array<Array>, obelisks: Object}} registry work-spot bindings of each monument group
 * @param {Array<Object>} scripts monument animation scripts
 * @param {Array<Object>} walkers walker records
 * @param {{seed: number}} random CRT random state
 * @returns {void}
 */
export function animateMonumentGroups(registry, scripts, walkers, random) {
  const counts = MONUMENT_GROUP_SPOT_COUNTS;
  animateSpots(registry.sphinx ?? [], counts.sphinx, scripts, walkers, random);
  if (registry.obelisks) animateObelisks(registry.obelisks, scripts, walkers, random);
  animateSpots(registry.sunTemple ?? [], counts.sunTemple, scripts, walkers, random);
  animateSpots(registry.caesareum ?? [], counts.caesareum, scripts, walkers, random);
  for (let group = 0; group < ROYAL_TOMB_GROUPS; group++) {
    animateSpots(registry.royalTomb?.[group] ?? [], ROYAL_TOMB_GROUP_SPOTS, scripts, walkers, random);
  }
  animateSpots(registry.library ?? [], counts.library, scripts, walkers, random);
  animateSpots(registry.abuSimbel ?? [], counts.abuSimbel, scripts, walkers, random);
  animateSpots(registry.lighthouse ?? [], counts.lighthouse, scripts, walkers, random);
}
