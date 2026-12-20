/**
 * Scene tables of the monument animation (generated from game/rendering/MonumentSceneData.c by a scratch script;
 * do not edit by hand). Scripts hold the animation positions, image records, sequences and transition rows of each
 * monument spot; the spot tables hold the initial spot states and the bindings (spot index and work remaining) of
 * each monument group. Library positions have two variants that the library group chooses by orientation.
 */

/** Number of animation scripts of the scene tables (native MonumentAnimationScriptCount). */
export const MONUMENT_ANIM_SCRIPT_COUNT = 253;

/**
 * Builds one transition entry of a transition row.
 * @param {number} sequence sequence index, below zero for an empty entry
 * @param {number} reverse 1 to play the sequence backwards, 0 forwards
 * @returns {{sequence: number, reverse: number}} the frozen entry
 */
function entry(sequence, reverse) {
  return Object.freeze({ sequence, reverse });
}

/** Native positions0 table of MonumentSceneData.c (positions). */
const POSITIONS_0 = Object.freeze([
  Object.freeze({ x: -403, y: -207 }),
  Object.freeze({ x: 403, y: -207 }),
  Object.freeze({ x: -403, y: -207 }),
  Object.freeze({ x: 403, y: -207 }),
  Object.freeze({ x: -403, y: -299 }),
  Object.freeze({ x: 403, y: -299 }),
  Object.freeze({ x: -403, y: -299 }),
  Object.freeze({ x: 403, y: -299 }),
  Object.freeze({ x: -388, y: -310 }),
  Object.freeze({ x: 388, y: -310 }),
  Object.freeze({ x: -388, y: -310 }),
  Object.freeze({ x: 388, y: -310 }),
  Object.freeze({ x: -386, y: -337 }),
  Object.freeze({ x: 386, y: -337 }),
  Object.freeze({ x: -386, y: -337 }),
  Object.freeze({ x: 386, y: -337 }),
  Object.freeze({ x: -363, y: -352 }),
  Object.freeze({ x: 363, y: -352 }),
  Object.freeze({ x: -363, y: -352 }),
  Object.freeze({ x: 363, y: -352 }),
  Object.freeze({ x: -342, y: -338 }),
  Object.freeze({ x: 342, y: -338 }),
  Object.freeze({ x: -342, y: -338 }),
  Object.freeze({ x: 342, y: -338 }),
  Object.freeze({ x: -349, y: -227 }),
  Object.freeze({ x: 349, y: -227 }),
  Object.freeze({ x: -349, y: -227 }),
  Object.freeze({ x: 349, y: -227 }),
  Object.freeze({ x: -258, y: -142 }),
  Object.freeze({ x: 258, y: -142 }),
  Object.freeze({ x: -258, y: -142 }),
  Object.freeze({ x: 258, y: -142 }),
  Object.freeze({ x: -238, y: -133 }),
  Object.freeze({ x: 238, y: -133 }),
  Object.freeze({ x: -238, y: -133 }),
  Object.freeze({ x: 238, y: -133 }),
  Object.freeze({ x: -221, y: -144 }),
  Object.freeze({ x: 221, y: -144 }),
  Object.freeze({ x: -221, y: -144 }),
  Object.freeze({ x: 221, y: -144 }),
  Object.freeze({ x: -197, y: -169 }),
  Object.freeze({ x: 197, y: -169 }),
  Object.freeze({ x: -197, y: -169 }),
  Object.freeze({ x: 197, y: -169 }),
  Object.freeze({ x: -175, y: -191 }),
  Object.freeze({ x: 175, y: -191 }),
  Object.freeze({ x: -175, y: -191 }),
  Object.freeze({ x: 175, y: -191 }),
  Object.freeze({ x: -250, y: -138 }),
  Object.freeze({ x: 250, y: -138 }),
  Object.freeze({ x: -250, y: -138 }),
  Object.freeze({ x: 250, y: -138 }),
  Object.freeze({ x: -249, y: -228 }),
  Object.freeze({ x: 249, y: -228 }),
  Object.freeze({ x: -249, y: -228 }),
  Object.freeze({ x: 249, y: -228 }),
  Object.freeze({ x: -237, y: -235 }),
  Object.freeze({ x: 237, y: -235 }),
  Object.freeze({ x: -237, y: -235 }),
  Object.freeze({ x: 237, y: -235 }),
  Object.freeze({ x: -230, y: -250 }),
  Object.freeze({ x: 230, y: -250 }),
  Object.freeze({ x: -230, y: -250 }),
  Object.freeze({ x: 230, y: -250 }),
  Object.freeze({ x: -213, y: -266 }),
  Object.freeze({ x: 213, y: -266 }),
  Object.freeze({ x: -213, y: -266 }),
  Object.freeze({ x: 213, y: -266 }),
  Object.freeze({ x: -213, y: -277 }),
  Object.freeze({ x: 213, y: -277 }),
  Object.freeze({ x: -213, y: -277 }),
  Object.freeze({ x: 213, y: -277 }),
  Object.freeze({ x: -204, y: -300 }),
  Object.freeze({ x: 204, y: -300 }),
  Object.freeze({ x: -204, y: -300 }),
  Object.freeze({ x: 204, y: -300 }),
  Object.freeze({ x: -175, y: -283 }),
  Object.freeze({ x: 175, y: -283 }),
  Object.freeze({ x: -175, y: -283 }),
  Object.freeze({ x: 175, y: -283 }),
  Object.freeze({ x: -81, y: -96 }),
  Object.freeze({ x: 81, y: -96 }),
  Object.freeze({ x: -81, y: -96 }),
  Object.freeze({ x: 81, y: -96 }),
  Object.freeze({ x: -57, y: -90 }),
  Object.freeze({ x: 57, y: -90 }),
]);

/** Native images1 table of MonumentSceneData.c (images). */
const IMAGES_1 = Object.freeze([
  Object.freeze({ imageGroup: 184, imageOffset: 0, frames: 12, frameStep: 8 }),
  Object.freeze({ imageGroup: 186, imageOffset: 0, frames: 7, frameStep: 8 }),
  Object.freeze({ imageGroup: 187, imageOffset: 0, frames: 7, frameStep: 8 }),
  Object.freeze({ imageGroup: 185, imageOffset: 0, frames: 8, frameStep: 1 }),
  Object.freeze({ imageGroup: 185, imageOffset: 7, frames: 1, frameStep: 1 }),
  Object.freeze({ imageGroup: 184, imageOffset: 10, frames: 1, frameStep: 1 }),
  Object.freeze({ imageGroup: 188, imageOffset: 0, frames: 12, frameStep: 2 }),
  Object.freeze({ imageGroup: 189, imageOffset: 0, frames: 12, frameStep: 8 }),
  Object.freeze({ imageGroup: 191, imageOffset: 0, frames: 7, frameStep: 8 }),
  Object.freeze({ imageGroup: 190, imageOffset: 0, frames: 8, frameStep: 1 }),
  Object.freeze({ imageGroup: 190, imageOffset: 7, frames: 1, frameStep: 1 }),
  Object.freeze({ imageGroup: 194, imageOffset: 0, frames: 12, frameStep: 8 }),
  Object.freeze({ imageGroup: 192, imageOffset: 0, frames: 7, frameStep: 8 }),
  Object.freeze({ imageGroup: 193, imageOffset: 0, frames: 12, frameStep: 2 }),
  Object.freeze({ imageGroup: 694, imageOffset: 0, frames: 12, frameStep: 8 }),
  Object.freeze({ imageGroup: 697, imageOffset: 0, frames: 12, frameStep: 8 }),
  Object.freeze({ imageGroup: 696, imageOffset: 0, frames: 12, frameStep: 8 }),
  Object.freeze({ imageGroup: 695, imageOffset: 0, frames: 7, frameStep: 1 }),
  Object.freeze({ imageGroup: 695, imageOffset: 7, frames: 1, frameStep: 1 }),
  Object.freeze({ imageGroup: 694, imageOffset: 10, frames: 1, frameStep: 1 }),
]);

/** Native sequences2 table of MonumentSceneData.c (sequences). */
const SEQUENCES_2 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 1, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions3 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_3 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences4 table of MonumentSceneData.c (sequences). */
const SEQUENCES_4 = Object.freeze([
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 9, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions5 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_5 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences6 table of MonumentSceneData.c (sequences). */
const SEQUENCES_6 = Object.freeze([
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 21, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 22, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions7 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_7 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences8 table of MonumentSceneData.c (sequences). */
const SEQUENCES_8 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 5, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 6, images: 9, lastFrame: 8, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 200, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions9 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_9 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(5, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(3, 1), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(1, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(0, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(5, 1), entry(6, 0), entry(5, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences10 table of MonumentSceneData.c (sequences). */
const SEQUENCES_10 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 15, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 16, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 8, lastFrame: 200, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 11, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions11 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_11 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 1), entry(5, 1), entry(6, 1), entry(6, 1)]),
  Object.freeze([entry(6, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(4, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(3, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(1, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(0, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences12 table of MonumentSceneData.c (sequences). */
const SEQUENCES_12 = Object.freeze([
  Object.freeze({ positionFrom: 23, positionTo: 24, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 25, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 26, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 24, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 11, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions13 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_13 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(5, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(1, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 1), entry(5, 0), entry(3, 1), entry(3, 1)]),
  Object.freeze([entry(5, 0), entry(0, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences14 table of MonumentSceneData.c (sequences). */
const SEQUENCES_14 = Object.freeze([
  Object.freeze({ positionFrom: 37, positionTo: 37, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 36, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 35, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 38, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 39, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 39, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 40, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 37, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 39, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions15 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_15 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(11, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 1), entry(3, 0), entry(12, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 1), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 1), entry(9, 0), entry(12, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(9, 1), entry(11, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 1), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 1), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences16 table of MonumentSceneData.c (sequences). */
const SEQUENCES_16 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 15, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 16, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 27, images: 7, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 28, images: 7, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 29, images: 7, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 7, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 8, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 8, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 29, images: 8, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 8, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 8, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions17 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_17 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(7, 1), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 1), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(8, 1), entry(9, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(9, 1), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 1), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(10, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences18 table of MonumentSceneData.c (sequences). */
const SEQUENCES_18 = Object.freeze([
  Object.freeze({ positionFrom: 41, positionTo: 41, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 42, images: 7, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 41, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 44, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 7, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 46, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 46, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 44, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions19 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_19 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(6, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences20 table of MonumentSceneData.c (sequences). */
const SEQUENCES_20 = Object.freeze([
  Object.freeze({ positionFrom: 52, positionTo: 52, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 51, images: 7, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 51, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 50, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 49, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 49, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 48, images: 7, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 47, images: 7, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 47, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 53, images: 7, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 54, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 54, images: 8, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 52, images: 7, lastFrame: 70, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 50, images: 9, lastFrame: 8, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 50, images: 10, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions21 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_21 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(8, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(6, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 1), entry(4, 1), entry(15, 0), entry(4, 1), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences22 table of MonumentSceneData.c (sequences). */
const SEQUENCES_22 = Object.freeze([
  Object.freeze({ positionFrom: 56, positionTo: 56, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 57, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 59, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 59, positionTo: 59, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 59, positionTo: 60, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 61, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 60, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 62, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 63, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 63, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 64, images: 9, lastFrame: 8, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 64, images: 10, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 58, images: 9, lastFrame: 8, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 10, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 57, images: 9, lastFrame: 8, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 10, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions23 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_23 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(19, 0), entry(9, 0), entry(9, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(19, 0), entry(10, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(17, 0), entry(12, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(17, 0), entry(13, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(15, 0), entry(14, 0), entry(14, 0)]),
  Object.freeze([entry(14, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences24 table of MonumentSceneData.c (sequences). */
const SEQUENCES_24 = Object.freeze([
  Object.freeze({ positionFrom: 41, positionTo: 41, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 41, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 42, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 55, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 55, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 46, images: 7, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 46, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 43, images: 7, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions25 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_25 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences26 table of MonumentSceneData.c (sequences). */
const SEQUENCES_26 = Object.freeze([
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 66, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 66, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 67, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 67, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 68, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 68, positionTo: 68, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 68, positionTo: 69, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 70, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions27 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_27 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences28 table of MonumentSceneData.c (sequences). */
const SEQUENCES_28 = Object.freeze([
  Object.freeze({ positionFrom: 71, positionTo: 72, images: 0, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 72, positionTo: 73, images: 0, lastFrame: 10, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 73, images: 2, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 73, images: 1, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 74, images: 0, lastFrame: 10, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 74, images: 1, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 74, images: 2, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 72, images: 0, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 78, images: 2, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 78, images: 1, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 75, images: 0, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 75, positionTo: 76, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 77, images: 0, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 77, images: 1, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 77, images: 2, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions29 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_29 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences30 table of MonumentSceneData.c (sequences). */
const SEQUENCES_30 = Object.freeze([
  Object.freeze({ positionFrom: 79, positionTo: 79, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 79, positionTo: 80, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 80, positionTo: 80, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 80, positionTo: 81, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 81, positionTo: 82, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 82, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 83, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 84, images: 7, lastFrame: 10, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 84, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions31 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_31 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native positions32 table of MonumentSceneData.c (positions). */
const POSITIONS_32 = Object.freeze([
  Object.freeze({ x: -26, y: -40 }),
  Object.freeze({ x: -26, y: -40 }),
  Object.freeze({ x: -26, y: -40 }),
  Object.freeze({ x: -26, y: -40 }),
  Object.freeze({ x: -16, y: -23 }),
  Object.freeze({ x: -16, y: -23 }),
  Object.freeze({ x: -16, y: -23 }),
  Object.freeze({ x: -16, y: -23 }),
  Object.freeze({ x: -7, y: -29 }),
  Object.freeze({ x: -7, y: -29 }),
  Object.freeze({ x: -7, y: -29 }),
  Object.freeze({ x: -7, y: -29 }),
  Object.freeze({ x: -39, y: -40 }),
  Object.freeze({ x: -39, y: -40 }),
  Object.freeze({ x: -39, y: -40 }),
  Object.freeze({ x: -39, y: -40 }),
  Object.freeze({ x: 39, y: -42 }),
  Object.freeze({ x: 39, y: -42 }),
  Object.freeze({ x: 39, y: -42 }),
  Object.freeze({ x: 39, y: -42 }),
  Object.freeze({ x: 48, y: -26 }),
  Object.freeze({ x: 48, y: -26 }),
  Object.freeze({ x: 48, y: -26 }),
  Object.freeze({ x: 48, y: -26 }),
]);

/** Native sequences33 table of MonumentSceneData.c (sequences). */
const SEQUENCES_33 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 2, positionTo: 0, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 1, positionTo: 0, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions34 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_34 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native sequences35 table of MonumentSceneData.c (sequences). */
const SEQUENCES_35 = Object.freeze([
  Object.freeze({ positionFrom: 5, positionTo: 7, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 7, positionTo: 4, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 6, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 6, positionTo: 5, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 7, positionTo: 6, images: 0, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions36 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_36 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native sequences37 table of MonumentSceneData.c (sequences). */
const SEQUENCES_37 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 10, positionTo: 8, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 11, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 9, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 1, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 2, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 1, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 3, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 9, images: 6, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions38 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_38 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences39 table of MonumentSceneData.c (sequences). */
const SEQUENCES_39 = Object.freeze([
  Object.freeze({ positionFrom: 13, positionTo: 15, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 5, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 7, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 5, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 6, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 13, images: 6, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions40 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_40 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences41 table of MonumentSceneData.c (sequences). */
const SEQUENCES_41 = Object.freeze([
  Object.freeze({ positionFrom: 21, positionTo: 23, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 23, positionTo: 20, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 20, positionTo: 22, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 21, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 20, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 23, positionTo: 22, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 23, positionTo: 20, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 23, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 21, positionTo: 5, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 7, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 4, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 6, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 21, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions42 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_42 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences43 table of MonumentSceneData.c (sequences). */
const SEQUENCES_43 = Object.freeze([
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 16, positionTo: 19, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 17, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 16, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 1, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 2, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 0, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 3, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 17, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions44 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_44 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences45 table of MonumentSceneData.c (sequences). */
const SEQUENCES_45 = Object.freeze([
  Object.freeze({ positionFrom: 13, positionTo: 15, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 15, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 5, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 7, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 4, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 6, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 13, images: 13, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions46 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_46 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences47 table of MonumentSceneData.c (sequences). */
const SEQUENCES_47 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 10, positionTo: 8, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 9, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 8, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 10, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 1, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 2, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 0, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 3, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 9, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions48 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_48 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences49 table of MonumentSceneData.c (sequences). */
const SEQUENCES_49 = Object.freeze([
  Object.freeze({ positionFrom: 5, positionTo: 7, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 7, positionTo: 4, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 6, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 5, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 7, positionTo: 6, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions50 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_50 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native sequences51 table of MonumentSceneData.c (sequences). */
const SEQUENCES_51 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 2, positionTo: 0, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 3, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 1, positionTo: 0, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions52 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_52 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native positions53 table of MonumentSceneData.c (positions). */
const POSITIONS_53 = Object.freeze([
  Object.freeze({ x: -45, y: -68 }),
  Object.freeze({ x: -45, y: -68 }),
  Object.freeze({ x: -45, y: -68 }),
  Object.freeze({ x: -45, y: -68 }),
  Object.freeze({ x: -36, y: -49 }),
  Object.freeze({ x: -36, y: -49 }),
  Object.freeze({ x: -36, y: -49 }),
  Object.freeze({ x: -36, y: -49 }),
  Object.freeze({ x: -25, y: -58 }),
  Object.freeze({ x: -25, y: -58 }),
  Object.freeze({ x: -25, y: -58 }),
  Object.freeze({ x: -25, y: -58 }),
  Object.freeze({ x: -69, y: -56 }),
  Object.freeze({ x: -69, y: -56 }),
  Object.freeze({ x: -69, y: -56 }),
  Object.freeze({ x: -69, y: -56 }),
  Object.freeze({ x: 28, y: -69 }),
  Object.freeze({ x: 28, y: -69 }),
  Object.freeze({ x: 28, y: -69 }),
  Object.freeze({ x: 28, y: -69 }),
  Object.freeze({ x: 37, y: -50 }),
  Object.freeze({ x: 37, y: -50 }),
  Object.freeze({ x: 37, y: -50 }),
  Object.freeze({ x: 37, y: -50 }),
  Object.freeze({ x: 48, y: -59 }),
  Object.freeze({ x: 48, y: -59 }),
  Object.freeze({ x: 48, y: -59 }),
  Object.freeze({ x: 48, y: -59 }),
  Object.freeze({ x: 4, y: -57 }),
  Object.freeze({ x: 4, y: -57 }),
  Object.freeze({ x: 4, y: -57 }),
  Object.freeze({ x: 4, y: -57 }),
  Object.freeze({ x: -45, y: -126 }),
  Object.freeze({ x: -45, y: -126 }),
  Object.freeze({ x: -45, y: -126 }),
  Object.freeze({ x: -45, y: -126 }),
  Object.freeze({ x: -36, y: -107 }),
  Object.freeze({ x: -36, y: -107 }),
  Object.freeze({ x: -36, y: -107 }),
  Object.freeze({ x: -36, y: -107 }),
]);

/** Native sequences54 table of MonumentSceneData.c (sequences). */
const SEQUENCES_54 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 2, positionTo: 0, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 1, positionTo: 0, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions55 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_55 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native sequences56 table of MonumentSceneData.c (sequences). */
const SEQUENCES_56 = Object.freeze([
  Object.freeze({ positionFrom: 5, positionTo: 7, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 7, positionTo: 4, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 6, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 6, positionTo: 5, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 7, positionTo: 6, images: 0, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions57 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_57 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native sequences58 table of MonumentSceneData.c (sequences). */
const SEQUENCES_58 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 10, positionTo: 8, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 11, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 9, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 1, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 2, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 1, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 3, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 9, images: 6, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions59 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_59 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences60 table of MonumentSceneData.c (sequences). */
const SEQUENCES_60 = Object.freeze([
  Object.freeze({ positionFrom: 13, positionTo: 15, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 5, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 7, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 5, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 6, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 13, images: 6, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions61 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_61 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences62 table of MonumentSceneData.c (sequences). */
const SEQUENCES_62 = Object.freeze([
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 16, positionTo: 19, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 17, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 16, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 1, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 2, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 1, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 3, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 17, images: 6, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions63 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_63 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences64 table of MonumentSceneData.c (sequences). */
const SEQUENCES_64 = Object.freeze([
  Object.freeze({ positionFrom: 21, positionTo: 23, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 23, positionTo: 20, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 20, positionTo: 22, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 21, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 20, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 23, positionTo: 22, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 21, positionTo: 5, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 7, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 5, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 6, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 21, images: 6, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions65 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_65 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences66 table of MonumentSceneData.c (sequences). */
const SEQUENCES_66 = Object.freeze([
  Object.freeze({ positionFrom: 25, positionTo: 26, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 26, positionTo: 24, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 24, positionTo: 27, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 25, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 25, positionTo: 24, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 27, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 1, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 2, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 1, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 3, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 25, images: 6, lastFrame: 90, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions67 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_67 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences68 table of MonumentSceneData.c (sequences). */
const SEQUENCES_68 = Object.freeze([
  Object.freeze({ positionFrom: 29, positionTo: 31, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 31, positionTo: 28, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 28, positionTo: 30, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 30, positionTo: 29, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 28, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 31, positionTo: 30, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 29, positionTo: 29, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 29, positionTo: 29, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 29, positionTo: 5, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 7, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 5, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 6, images: 3, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 4, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 29, images: 6, lastFrame: 90, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions69 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_69 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(11, 0), entry(7, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(6, 0), entry(10, 0), entry(4, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(9, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(12, 0), entry(1, 1), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(13, 0), entry(2, 1), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(14, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(7, 0), entry(0, 1), entry(15, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(1, 1), entry(16, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(5, 1), entry(2, 1), entry(17, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1)]),
  Object.freeze([entry(0, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences70 table of MonumentSceneData.c (sequences). */
const SEQUENCES_70 = Object.freeze([
  Object.freeze({ positionFrom: 37, positionTo: 39, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 39, positionTo: 36, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 36, positionTo: 38, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 38, positionTo: 37, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 36, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 39, positionTo: 38, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 39, positionTo: 39, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 39, positionTo: 36, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 36, positionTo: 39, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 39, positionTo: 39, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 37, positionTo: 5, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 7, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 4, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 6, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 37, images: 13, lastFrame: 120, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions71 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_71 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences72 table of MonumentSceneData.c (sequences). */
const SEQUENCES_72 = Object.freeze([
  Object.freeze({ positionFrom: 33, positionTo: 34, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 34, positionTo: 32, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 32, positionTo: 35, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 33, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 34, positionTo: 35, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 34, positionTo: 34, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 34, positionTo: 32, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 34, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 34, positionTo: 34, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 1, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 34, positionTo: 2, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 0, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 3, images: 9, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 33, images: 13, lastFrame: 120, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions73 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_73 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences74 table of MonumentSceneData.c (sequences). */
const SEQUENCES_74 = Object.freeze([
  Object.freeze({ positionFrom: 29, positionTo: 31, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 31, positionTo: 28, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 28, positionTo: 30, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 30, positionTo: 29, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 28, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 31, positionTo: 30, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 31, positionTo: 28, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 28, positionTo: 31, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 29, positionTo: 5, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 7, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 4, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 6, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 29, images: 13, lastFrame: 90, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions75 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_75 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences76 table of MonumentSceneData.c (sequences). */
const SEQUENCES_76 = Object.freeze([
  Object.freeze({ positionFrom: 25, positionTo: 26, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 26, positionTo: 24, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 24, positionTo: 27, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 25, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 25, positionTo: 24, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 26, positionTo: 27, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 24, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 26, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 1, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 2, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 0, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 3, images: 9, lastFrame: 35, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 25, images: 13, lastFrame: 90, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions77 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_77 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences78 table of MonumentSceneData.c (sequences). */
const SEQUENCES_78 = Object.freeze([
  Object.freeze({ positionFrom: 21, positionTo: 23, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 23, positionTo: 20, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 20, positionTo: 22, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 21, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 20, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 23, positionTo: 22, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 23, positionTo: 20, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 23, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 21, positionTo: 5, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 7, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 4, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 6, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 21, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions79 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_79 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences80 table of MonumentSceneData.c (sequences). */
const SEQUENCES_80 = Object.freeze([
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 16, positionTo: 19, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 17, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 16, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 1, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 2, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 0, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 3, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 17, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions81 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_81 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences82 table of MonumentSceneData.c (sequences). */
const SEQUENCES_82 = Object.freeze([
  Object.freeze({ positionFrom: 13, positionTo: 15, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 8, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 15, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 5, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 7, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 4, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 6, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 13, images: 13, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions83 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_83 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences84 table of MonumentSceneData.c (sequences). */
const SEQUENCES_84 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 10, positionTo: 8, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 9, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 8, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 8, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 10, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 1, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 2, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 0, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 3, images: 9, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 10, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 9, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions85 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_85 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(6, 0), entry(7, 0), entry(9, 1), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(9, 0), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(4, 0), entry(0, 0), entry(12, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 1), entry(7, 1), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(9, 1), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(9, 0), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(7, 1), entry(1, 1), entry(11, 0)]),
  Object.freeze([entry(9, 0), entry(6, 0), entry(7, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(10, 0), entry(6, 0), entry(7, 0), entry(6, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(8, 0), entry(9, 0), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(9, 0), entry(7, 1), entry(11, 0)]),
  Object.freeze([entry(5, 1), entry(6, 0), entry(7, 0), entry(9, 1), entry(10, 0)]),
  Object.freeze([entry(7, 1), entry(6, 0), entry(9, 1), entry(6, 0), entry(10, 0)]),
  Object.freeze([entry(9, 1), entry(8, 0), entry(7, 1), entry(8, 0), entry(11, 0)]),
]);

/** Native sequences86 table of MonumentSceneData.c (sequences). */
const SEQUENCES_86 = Object.freeze([
  Object.freeze({ positionFrom: 5, positionTo: 7, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 7, positionTo: 4, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 6, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 5, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 7, positionTo: 6, images: 7, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions87 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_87 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native sequences88 table of MonumentSceneData.c (sequences). */
const SEQUENCES_88 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 2, positionTo: 0, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 3, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 1, positionTo: 0, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 7, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions89 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_89 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(0, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(1, 0), entry(11, 0), entry(7, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(2, 0), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(3, 0), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(0, 0), entry(10, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(1, 1), entry(12, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(2, 1), entry(13, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(4, 0), entry(3, 1), entry(10, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(5, 0), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(2, 0), entry(4, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(5, 1), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(3, 1), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(1, 0), entry(5, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(2, 0), entry(4, 1), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(3, 0), entry(2, 1), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 1), entry(8, 0), entry(12, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 1), entry(9, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 1), entry(6, 0), entry(10, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 1), entry(7, 0), entry(11, 0), entry(7, 0), entry(-1, 0)]),
]);

/** Native positions90 table of MonumentSceneData.c (positions). */
const POSITIONS_90 = Object.freeze([
  Object.freeze({ x: -88, y: -44 }),
  Object.freeze({ x: -88, y: -44 }),
  Object.freeze({ x: -88, y: -44 }),
  Object.freeze({ x: -88, y: -44 }),
  Object.freeze({ x: -67, y: -34 }),
  Object.freeze({ x: -67, y: -34 }),
  Object.freeze({ x: -67, y: -34 }),
  Object.freeze({ x: -67, y: -34 }),
  Object.freeze({ x: -85, y: -107 }),
  Object.freeze({ x: -85, y: -107 }),
  Object.freeze({ x: -85, y: -107 }),
  Object.freeze({ x: -85, y: -107 }),
  Object.freeze({ x: -41, y: -113 }),
  Object.freeze({ x: -41, y: -113 }),
  Object.freeze({ x: -41, y: -113 }),
  Object.freeze({ x: -41, y: -113 }),
  Object.freeze({ x: -61, y: -123 }),
  Object.freeze({ x: -61, y: -123 }),
  Object.freeze({ x: -61, y: -123 }),
  Object.freeze({ x: -61, y: -123 }),
  Object.freeze({ x: -69, y: -101 }),
  Object.freeze({ x: -69, y: -101 }),
  Object.freeze({ x: -69, y: -101 }),
  Object.freeze({ x: -69, y: -101 }),
  Object.freeze({ x: -62, y: -175 }),
  Object.freeze({ x: -62, y: -175 }),
]);

/** Native sequences91 table of MonumentSceneData.c (sequences). */
const SEQUENCES_91 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 0, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 0, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 3, images: 6, lastFrame: 40, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 0, positionTo: 4, images: 6, lastFrame: 40, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 0, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions92 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_92 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(0, 0), entry(2, 0), entry(8, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(9, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(9, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(8, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(3, 0), entry(9, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(0, 0), entry(2, 0), entry(8, 0), entry(6, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(0, 0), entry(2, 0), entry(4, 0)]),
  Object.freeze([entry(7, 0), entry(9, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(8, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(12, 0), entry(8, 1), entry(12, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(12, 1), entry(9, 1), entry(12, 1), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(11, 0), entry(11, 0), entry(9, 1), entry(14, 0)]),
  Object.freeze([entry(13, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(1, 0), entry(0, 0), entry(3, 0), entry(2, 0)]),
  Object.freeze([entry(16, 0), entry(2, 0), entry(3, 0), entry(0, 0), entry(1, 0)]),
  Object.freeze([entry(8, 1), entry(0, 0), entry(6, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(9, 1), entry(1, 0), entry(7, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(12, 1), entry(10, 0), entry(10, 0), entry(8, 1), entry(13, 0)]),
]);

/** Native sequences93 table of MonumentSceneData.c (sequences). */
const SEQUENCES_93 = Object.freeze([
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 11, positionTo: 10, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 11, positionTo: 10, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 12, images: 6, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 14, images: 6, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 0, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 12, positionTo: 10, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 11, images: 3, lastFrame: 15, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions94 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_94 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(0, 0), entry(2, 0), entry(8, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(9, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(9, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(8, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(3, 0), entry(9, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(0, 0), entry(2, 0), entry(8, 0), entry(6, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(0, 0), entry(2, 0), entry(4, 0)]),
  Object.freeze([entry(7, 0), entry(9, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(8, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(12, 0), entry(8, 1), entry(12, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(12, 1), entry(9, 1), entry(12, 1), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(11, 0), entry(11, 0), entry(9, 1), entry(14, 0)]),
  Object.freeze([entry(13, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(1, 0), entry(0, 0), entry(3, 0), entry(2, 0)]),
  Object.freeze([entry(16, 0), entry(2, 0), entry(3, 0), entry(0, 0), entry(1, 0)]),
  Object.freeze([entry(8, 1), entry(0, 0), entry(6, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(9, 1), entry(1, 0), entry(7, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(12, 1), entry(10, 0), entry(10, 0), entry(8, 1), entry(13, 0)]),
]);

/** Native sequences95 table of MonumentSceneData.c (sequences). */
const SEQUENCES_95 = Object.freeze([
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 2, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 2, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 2, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 7, images: 6, lastFrame: 40, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 6, lastFrame: 40, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 6, positionTo: 7, images: 6, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 7, positionTo: 1, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 0, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 3, images: 6, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions96 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_96 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(0, 0), entry(2, 0), entry(8, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(9, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(9, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(8, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(3, 0), entry(9, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(0, 0), entry(2, 0), entry(8, 0), entry(6, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(0, 0), entry(2, 0), entry(4, 0)]),
  Object.freeze([entry(7, 0), entry(9, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(8, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(12, 0), entry(8, 1), entry(12, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(12, 1), entry(9, 1), entry(12, 1), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(11, 0), entry(11, 0), entry(9, 1), entry(14, 0)]),
  Object.freeze([entry(13, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(0, 0), entry(2, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(0, 0), entry(6, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(9, 1), entry(1, 0), entry(7, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(12, 1), entry(10, 0), entry(10, 0), entry(8, 1), entry(13, 0)]),
]);

/** Native sequences97 table of MonumentSceneData.c (sequences). */
const SEQUENCES_97 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 2, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 16, images: 6, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 18, images: 6, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 6, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 10, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 11, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 12, images: 6, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions98 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_98 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(0, 0), entry(2, 0), entry(8, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(9, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(9, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(0, 0), entry(8, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(3, 0), entry(9, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(0, 0), entry(2, 0), entry(8, 0), entry(6, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(0, 0), entry(2, 0), entry(4, 0)]),
  Object.freeze([entry(7, 0), entry(9, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(8, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(12, 0), entry(8, 1), entry(12, 0), entry(13, 0)]),
  Object.freeze([entry(11, 0), entry(12, 1), entry(9, 1), entry(12, 1), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(11, 0), entry(11, 0), entry(9, 1), entry(14, 0)]),
  Object.freeze([entry(13, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(0, 0), entry(2, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(0, 0), entry(6, 0), entry(4, 0), entry(2, 0)]),
  Object.freeze([entry(9, 1), entry(1, 0), entry(7, 0), entry(5, 0), entry(3, 0)]),
  Object.freeze([entry(12, 1), entry(10, 0), entry(10, 0), entry(8, 1), entry(13, 0)]),
]);

/** Native sequences99 table of MonumentSceneData.c (sequences). */
const SEQUENCES_99 = Object.freeze([
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 18, positionTo: 16, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 10, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 16, images: 13, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions100 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_100 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(2, 0), entry(4, 0), entry(6, 0), entry(8, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(5, 0), entry(7, 0), entry(9, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(7, 0), entry(9, 0), entry(11, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(6, 0), entry(8, 0), entry(10, 0)]),
  Object.freeze([entry(4, 0), entry(6, 0), entry(8, 0), entry(10, 0), entry(12, 0)]),
  Object.freeze([entry(5, 0), entry(7, 0), entry(9, 0), entry(11, 0), entry(1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(10, 0), entry(0, 0), entry(2, 0)]),
  Object.freeze([entry(8, 0), entry(11, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(0, 0), entry(2, 0), entry(4, 0)]),
  Object.freeze([entry(10, 0), entry(12, 0), entry(2, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(11, 0), entry(0, 0), entry(3, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(0, 0), entry(2, 0), entry(4, 0), entry(6, 0)]),
]);

/** Native sequences101 table of MonumentSceneData.c (sequences). */
const SEQUENCES_101 = Object.freeze([
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 18, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 18, positionTo: 17, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 19, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 16, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 19, positionTo: 18, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 19, positionTo: 10, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 11, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 16, images: 6, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions102 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_102 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(12, 0), entry(6, 0), entry(9, 1)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(13, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(1, 0), entry(11, 0), entry(8, 1)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(2, 0), entry(12, 0), entry(15, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(3, 0), entry(13, 0), entry(14, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(0, 0), entry(10, 0), entry(9, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(9, 0), entry(0, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(5, 0), entry(8, 1), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(6, 0), entry(9, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(7, 0), entry(8, 0), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(0, 0), entry(4, 0), entry(9, 0), entry(7, 1)]),
  Object.freeze([entry(7, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences103 table of MonumentSceneData.c (sequences). */
const SEQUENCES_103 = Object.freeze([
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 7, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 1, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 7, images: 13, lastFrame: 40, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions104 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_104 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(2, 0), entry(4, 0), entry(6, 0), entry(8, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(5, 0), entry(7, 0), entry(9, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(7, 0), entry(9, 0), entry(11, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(6, 0), entry(8, 0), entry(10, 0)]),
  Object.freeze([entry(4, 0), entry(6, 0), entry(8, 0), entry(10, 0), entry(12, 0)]),
  Object.freeze([entry(5, 0), entry(7, 0), entry(9, 0), entry(11, 0), entry(1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(10, 0), entry(0, 0), entry(2, 0)]),
  Object.freeze([entry(8, 0), entry(11, 0), entry(1, 0), entry(3, 0), entry(5, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(0, 0), entry(2, 0), entry(4, 0)]),
  Object.freeze([entry(10, 0), entry(12, 0), entry(2, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(11, 0), entry(0, 0), entry(3, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(0, 0), entry(2, 0), entry(4, 0), entry(6, 0)]),
]);

/** Native sequences105 table of MonumentSceneData.c (sequences). */
const SEQUENCES_105 = Object.freeze([
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 6, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 9, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 9, positionTo: 7, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 7, positionTo: 6, images: 0, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 1, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 0, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 7, images: 6, lastFrame: 40, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions106 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_106 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(12, 0), entry(6, 0), entry(9, 1)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(13, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(1, 0), entry(11, 0), entry(8, 1)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(2, 0), entry(12, 0), entry(15, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(3, 0), entry(13, 0), entry(14, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(0, 0), entry(10, 0), entry(9, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(9, 0), entry(0, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(5, 0), entry(8, 1), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(6, 0), entry(9, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(7, 0), entry(8, 0), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(0, 0), entry(4, 0), entry(9, 0), entry(7, 1)]),
  Object.freeze([entry(7, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences107 table of MonumentSceneData.c (sequences). */
const SEQUENCES_107 = Object.freeze([
  Object.freeze({ positionFrom: 3, positionTo: 24, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 23, images: 8, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 24, images: 12, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 23, images: 12, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 24, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 3, positionTo: 23, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 21, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 20, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 3, images: 13, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions108 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_108 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(2, 1), entry(4, 1), entry(9, 0), entry(12, 0)]),
  Object.freeze([entry(1, 0), entry(3, 1), entry(5, 1), entry(11, 0), entry(14, 0)]),
  Object.freeze([entry(2, 0), entry(4, 1), entry(0, 1), entry(6, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(5, 1), entry(1, 1), entry(8, 0), entry(17, 0)]),
  Object.freeze([entry(4, 0), entry(0, 1), entry(2, 1), entry(6, 0), entry(9, 0)]),
  Object.freeze([entry(5, 0), entry(1, 1), entry(3, 1), entry(8, 0), entry(11, 0)]),
  Object.freeze([entry(6, 0), entry(2, 1), entry(4, 1), entry(9, 0), entry(12, 0)]),
  Object.freeze([entry(7, 0), entry(2, 0), entry(3, 0), entry(10, 0), entry(13, 0)]),
  Object.freeze([entry(8, 0), entry(3, 1), entry(5, 1), entry(11, 0), entry(14, 0)]),
  Object.freeze([entry(9, 0), entry(4, 1), entry(0, 1), entry(6, 0), entry(12, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(5, 0), entry(7, 0), entry(16, 0)]),
  Object.freeze([entry(11, 0), entry(5, 1), entry(1, 1), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(0, 1), entry(2, 1), entry(6, 0), entry(9, 0)]),
  Object.freeze([entry(13, 0), entry(0, 1), entry(1, 0), entry(7, 0), entry(10, 0)]),
  Object.freeze([entry(14, 0), entry(1, 1), entry(3, 1), entry(8, 0), entry(11, 0)]),
  Object.freeze([entry(15, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(19, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(22, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(22, 0), entry(0, 0), entry(2, 0), entry(4, 0), entry(6, 0)]),
  Object.freeze([entry(0, 1), entry(7, 0), entry(10, 0), entry(13, 0), entry(1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(10, 0), entry(13, 0), entry(0, 0)]),
  Object.freeze([entry(2, 1), entry(10, 0), entry(7, 0), entry(13, 0), entry(3, 0)]),
  Object.freeze([entry(3, 1), entry(10, 0), entry(7, 0), entry(13, 0), entry(2, 0)]),
  Object.freeze([entry(4, 1), entry(5, 0), entry(1, 0), entry(3, 0), entry(7, 0)]),
  Object.freeze([entry(5, 1), entry(4, 0), entry(2, 0), entry(4, 0), entry(7, 0)]),
]);

/** Native sequences109 table of MonumentSceneData.c (sequences). */
const SEQUENCES_109 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 1, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 13, positionTo: 15, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 15, positionTo: 12, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([5, 5, 5, 5]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 5, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 15, positionTo: 10, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 11, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 12, images: 6, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions110 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_110 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(12, 0), entry(6, 0), entry(9, 1)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(13, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(1, 0), entry(11, 0), entry(8, 1)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(2, 0), entry(12, 0), entry(15, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(3, 0), entry(13, 0), entry(14, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(0, 0), entry(10, 0), entry(9, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(9, 0), entry(0, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(5, 0), entry(8, 1), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(6, 0), entry(9, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(7, 0), entry(8, 0), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(0, 0), entry(4, 0), entry(9, 0), entry(7, 1)]),
  Object.freeze([entry(7, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences111 table of MonumentSceneData.c (sequences). */
const SEQUENCES_111 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 24, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 25, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 24, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 25, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 24, images: 7, lastFrame: 30, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 25, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 24, positionTo: 21, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 10, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 22, images: 9, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 10, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 3, images: 13, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 24, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions112 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_112 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(2, 1), entry(4, 1), entry(9, 0), entry(12, 0)]),
  Object.freeze([entry(1, 0), entry(3, 1), entry(5, 1), entry(11, 0), entry(14, 0)]),
  Object.freeze([entry(2, 0), entry(4, 1), entry(0, 1), entry(6, 0), entry(15, 0)]),
  Object.freeze([entry(3, 0), entry(5, 1), entry(1, 1), entry(8, 0), entry(17, 0)]),
  Object.freeze([entry(4, 0), entry(0, 1), entry(2, 1), entry(6, 0), entry(9, 0)]),
  Object.freeze([entry(5, 0), entry(1, 1), entry(3, 1), entry(8, 0), entry(11, 0)]),
  Object.freeze([entry(6, 0), entry(2, 1), entry(4, 1), entry(9, 0), entry(12, 0)]),
  Object.freeze([entry(7, 0), entry(2, 0), entry(3, 0), entry(10, 0), entry(13, 0)]),
  Object.freeze([entry(8, 0), entry(3, 1), entry(5, 1), entry(11, 0), entry(14, 0)]),
  Object.freeze([entry(9, 0), entry(4, 1), entry(0, 1), entry(6, 0), entry(12, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(5, 0), entry(7, 0), entry(16, 0)]),
  Object.freeze([entry(11, 0), entry(5, 1), entry(1, 1), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(12, 0), entry(0, 1), entry(2, 1), entry(6, 0), entry(9, 0)]),
  Object.freeze([entry(13, 0), entry(0, 1), entry(1, 0), entry(7, 0), entry(10, 0)]),
  Object.freeze([entry(14, 0), entry(1, 1), entry(3, 1), entry(8, 0), entry(11, 0)]),
  Object.freeze([entry(15, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(19, 1), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(20, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(20, 0), entry(21, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(21, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(0, 1), entry(7, 0), entry(10, 0), entry(13, 0), entry(1, 0)]),
  Object.freeze([entry(1, 1), entry(7, 0), entry(10, 0), entry(13, 0), entry(0, 0)]),
  Object.freeze([entry(2, 1), entry(10, 0), entry(7, 0), entry(13, 0), entry(3, 0)]),
  Object.freeze([entry(3, 1), entry(10, 0), entry(7, 0), entry(13, 0), entry(2, 0)]),
  Object.freeze([entry(4, 1), entry(5, 0), entry(1, 0), entry(3, 0), entry(7, 0)]),
  Object.freeze([entry(5, 1), entry(4, 0), entry(2, 0), entry(4, 0), entry(7, 0)]),
]);

/** Native sequences113 table of MonumentSceneData.c (sequences). */
const SEQUENCES_113 = Object.freeze([
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 1, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 4, positionTo: 2, images: 0, lastFrame: 20, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 5, images: 0, lastFrame: 20, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 3, images: 0, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 0, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 3, positionTo: 2, images: 0, lastFrame: 20, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 5, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 1, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 0, images: 3, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 4, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 7, images: 6, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
]);

/** Native transitions114 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_114 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(10, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(11, 0), entry(5, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(12, 0), entry(6, 0), entry(9, 1)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(13, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(1, 0), entry(11, 0), entry(8, 1)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(2, 0), entry(12, 0), entry(15, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(3, 0), entry(13, 0), entry(14, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(0, 0), entry(10, 0), entry(9, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(9, 0), entry(0, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(5, 0), entry(8, 1), entry(1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(6, 0), entry(9, 1), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(7, 0), entry(8, 0), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(0, 0), entry(4, 0), entry(9, 0), entry(7, 1)]),
  Object.freeze([entry(7, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 1), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 1), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences115 table of MonumentSceneData.c (sequences). */
const SEQUENCES_115 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 21, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 20, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 21, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 20, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 21, images: 7, lastFrame: 40, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 1, positionTo: 20, images: 7, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 11, lastFrame: 20, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 21, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 22, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 21, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 22, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 21, images: 7, lastFrame: 40, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 22, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([4, 4, 4, 4]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 8, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 12, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 11, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions116 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_116 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(0, 0), entry(2, 1), entry(4, 1), entry(15, 1), entry(12, 0)]),
  Object.freeze([entry(1, 0), entry(3, 1), entry(5, 1), entry(8, 0), entry(14, 0)]),
  Object.freeze([entry(2, 0), entry(4, 1), entry(6, 1), entry(17, 1), entry(6, 0)]),
  Object.freeze([entry(3, 0), entry(5, 1), entry(1, 1), entry(11, 0), entry(8, 0)]),
  Object.freeze([entry(4, 0), entry(6, 0), entry(2, 1), entry(19, 1), entry(9, 0)]),
  Object.freeze([entry(5, 0), entry(1, 1), entry(3, 1), entry(14, 0), entry(11, 0)]),
  Object.freeze([entry(6, 0), entry(15, 1), entry(0, 1), entry(19, 0), entry(12, 0)]),
  Object.freeze([entry(7, 0), entry(2, 0), entry(3, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(8, 0), entry(1, 1), entry(3, 1), entry(5, 1), entry(14, 0)]),
  Object.freeze([entry(9, 0), entry(17, 1), entry(2, 1), entry(12, 0), entry(6, 1)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(5, 0), entry(0, 0), entry(1, 0)]),
  Object.freeze([entry(11, 0), entry(2, 0), entry(3, 0), entry(4, 0), entry(8, 0)]),
  Object.freeze([entry(12, 0), entry(19, 1), entry(4, 1), entry(6, 0), entry(9, 0)]),
  Object.freeze([entry(13, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(3, 0)]),
  Object.freeze([entry(14, 0), entry(2, 0), entry(3, 0), entry(4, 0), entry(11, 0)]),
  Object.freeze([entry(15, 0), entry(17, 1), entry(19, 1), entry(0, 1), entry(12, 0)]),
  Object.freeze([entry(16, 0), entry(18, 1), entry(20, 1), entry(22, 0), entry(26, 0)]),
  Object.freeze([entry(17, 0), entry(19, 1), entry(15, 1), entry(2, 1), entry(6, 0)]),
  Object.freeze([entry(18, 0), entry(20, 1), entry(16, 1), entry(24, 0), entry(22, 0)]),
  Object.freeze([entry(19, 0), entry(15, 1), entry(17, 1), entry(4, 1), entry(9, 0)]),
  Object.freeze([entry(20, 0), entry(16, 1), entry(18, 1), entry(26, 0), entry(24, 0)]),
  Object.freeze([entry(21, 0), entry(17, 0), entry(18, 0), entry(19, 0), entry(20, 0)]),
  Object.freeze([entry(22, 0), entry(16, 1), entry(18, 1), entry(20, 1), entry(26, 0)]),
  Object.freeze([entry(23, 0), entry(19, 0), entry(20, 0), entry(15, 0), entry(16, 0)]),
  Object.freeze([entry(24, 0), entry(16, 1), entry(18, 1), entry(20, 1), entry(22, 0)]),
  Object.freeze([entry(25, 0), entry(15, 0), entry(16, 0), entry(17, 0), entry(18, 0)]),
  Object.freeze([entry(26, 0), entry(16, 1), entry(718, 1), entry(20, 1), entry(24, 0)]),
  Object.freeze([entry(0, 1), entry(1, 0), entry(3, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(1, 1), entry(0, 0), entry(2, 0), entry(4, 0), entry(7, 0)]),
  Object.freeze([entry(2, 1), entry(3, 1), entry(5, 0), entry(1, 0), entry(10, 0)]),
  Object.freeze([entry(3, 1), entry(2, 1), entry(4, 0), entry(0, 0), entry(10, 0)]),
  Object.freeze([entry(4, 1), entry(5, 0), entry(1, 0), entry(3, 0), entry(13, 0)]),
  Object.freeze([entry(5, 1), entry(4, 0), entry(0, 0), entry(2, 0), entry(13, 0)]),
  Object.freeze([entry(15, 1), entry(16, 0), entry(18, 0), entry(20, 0), entry(22, 0)]),
  Object.freeze([entry(16, 1), entry(15, 0), entry(17, 0), entry(19, 0), entry(22, 0)]),
  Object.freeze([entry(17, 1), entry(18, 0), entry(20, 0), entry(16, 0), entry(23, 0)]),
  Object.freeze([entry(18, 1), entry(17, 0), entry(19, 0), entry(15, 0), entry(23, 0)]),
  Object.freeze([entry(19, 1), entry(20, 0), entry(16, 0), entry(18, 0), entry(25, 0)]),
  Object.freeze([entry(20, 1), entry(19, 0), entry(15, 0), entry(17, 0), entry(25, 0)]),
]);

/** Native positions117A table of MonumentSceneData.c (positions). */
const POSITIONS_117A = Object.freeze([
  Object.freeze({ x: -95, y: -230 }),
  Object.freeze({ x: 296, y: -248 }),
  Object.freeze({ x: -177, y: -223 }),
  Object.freeze({ x: 383, y: -242 }),
  Object.freeze({ x: -91, y: -272 }),
  Object.freeze({ x: 212, y: -250 }),
  Object.freeze({ x: -173, y: -265 }),
  Object.freeze({ x: 299, y: -244 }),
  Object.freeze({ x: -29, y: -318 }),
  Object.freeze({ x: 120, y: -281 }),
  Object.freeze({ x: -111, y: -311 }),
  Object.freeze({ x: 207, y: -275 }),
  Object.freeze({ x: 8, y: -262 }),
  Object.freeze({ x: 232, y: -299 }),
  Object.freeze({ x: -74, y: -255 }),
  Object.freeze({ x: 319, y: -293 }),
  Object.freeze({ x: 25, y: -290 }),
  Object.freeze({ x: 176, y: -308 }),
  Object.freeze({ x: -57, y: -283 }),
  Object.freeze({ x: 263, y: -302 }),
  Object.freeze({ x: -61, y: -305 }),
  Object.freeze({ x: 146, y: -265 }),
  Object.freeze({ x: -143, y: -298 }),
  Object.freeze({ x: 233, y: -259 }),
  Object.freeze({ x: 62, y: -378 }),
  Object.freeze({ x: 0, y: -326 }),
  Object.freeze({ x: -20, y: -371 }),
  Object.freeze({ x: 87, y: -320 }),
  Object.freeze({ x: 101, y: -306 }),
  Object.freeze({ x: 144, y: -345 }),
  Object.freeze({ x: 19, y: -299 }),
  Object.freeze({ x: 231, y: -339 }),
  Object.freeze({ x: 133, y: -404 }),
  Object.freeze({ x: -52, y: -361 }),
  Object.freeze({ x: 51, y: -397 }),
  Object.freeze({ x: 35, y: -355 }),
  Object.freeze({ x: 225, y: -368 }),
  Object.freeze({ x: 20, y: -407 }),
  Object.freeze({ x: 143, y: -361 }),
  Object.freeze({ x: 107, y: -401 }),
  Object.freeze({ x: -7, y: -359 }),
  Object.freeze({ x: 38, y: -292 }),
  Object.freeze({ x: -89, y: -352 }),
  Object.freeze({ x: 125, y: -286 }),
  Object.freeze({ x: 71, y: -284 }),
  Object.freeze({ x: 188, y: -330 }),
  Object.freeze({ x: -11, y: -277 }),
  Object.freeze({ x: 275, y: -324 }),
  Object.freeze({ x: 41, y: -395 }),
  Object.freeze({ x: -34, y: -316 }),
  Object.freeze({ x: -41, y: -388 }),
  Object.freeze({ x: 53, y: -310 }),
  Object.freeze({ x: -6, y: -323 }),
  Object.freeze({ x: 110, y: -292 }),
  Object.freeze({ x: -88, y: -316 }),
  Object.freeze({ x: 197, y: -286 }),
  Object.freeze({ x: 230, y: -438 }),
  Object.freeze({ x: -120, y: -410 }),
  Object.freeze({ x: 148, y: -431 }),
  Object.freeze({ x: -33, y: -404 }),
  Object.freeze({ x: 276, y: -386 }),
  Object.freeze({ x: -16, y: -433 }),
  Object.freeze({ x: 194, y: -379 }),
  Object.freeze({ x: 71, y: -427 }),
  Object.freeze({ x: 307, y: -454 }),
  Object.freeze({ x: -152, y: -448 }),
  Object.freeze({ x: 225, y: -447 }),
  Object.freeze({ x: -65, y: -442 }),
  Object.freeze({ x: 260, y: -425 }),
  Object.freeze({ x: -94, y: -425 }),
  Object.freeze({ x: 178, y: -418 }),
  Object.freeze({ x: -7, y: -419 }),
  Object.freeze({ x: 250, y: -395 }),
  Object.freeze({ x: -34, y: -420 }),
  Object.freeze({ x: 168, y: -388 }),
  Object.freeze({ x: 53, y: -414 }),
  Object.freeze({ x: 316, y: -402 }),
  Object.freeze({ x: -48, y: -453 }),
  Object.freeze({ x: 234, y: -395 }),
  Object.freeze({ x: 39, y: -447 }),
  Object.freeze({ x: 270, y: -383 }),
  Object.freeze({ x: -10, y: -430 }),
  Object.freeze({ x: 188, y: -376 }),
  Object.freeze({ x: 77, y: -424 }),
  Object.freeze({ x: 270, y: -462 }),
  Object.freeze({ x: -168, y: -430 }),
  Object.freeze({ x: 188, y: -455 }),
  Object.freeze({ x: -81, y: -424 }),
  Object.freeze({ x: -106, y: -294 }),
  Object.freeze({ x: 168, y: -242 }),
  Object.freeze({ x: -188, y: -287 }),
  Object.freeze({ x: 255, y: -236 }),
  Object.freeze({ x: 14, y: -266 }),
  Object.freeze({ x: 224, y: -302 }),
  Object.freeze({ x: -68, y: -259 }),
  Object.freeze({ x: 311, y: -296 }),
  Object.freeze({ x: -1, y: -297 }),
  Object.freeze({ x: 162, y: -295 }),
  Object.freeze({ x: -83, y: -290 }),
  Object.freeze({ x: 249, y: -289 }),
  Object.freeze({ x: -4, y: -330 }),
  Object.freeze({ x: 96, y: -293 }),
  Object.freeze({ x: -86, y: -323 }),
  Object.freeze({ x: 183, y: -287 }),
  Object.freeze({ x: -20, y: -320 }),
  Object.freeze({ x: 116, y: -285 }),
  Object.freeze({ x: -102, y: -313 }),
  Object.freeze({ x: 203, y: -279 }),
  Object.freeze({ x: -35, y: -228 }),
  Object.freeze({ x: 300, y: -278 }),
  Object.freeze({ x: -117, y: -221 }),
  Object.freeze({ x: 387, y: -272 }),
  Object.freeze({ x: -37, y: -291 }),
  Object.freeze({ x: 174, y: -277 }),
  Object.freeze({ x: -119, y: -284 }),
  Object.freeze({ x: 261, y: -271 }),
  Object.freeze({ x: 11, y: -393 }),
  Object.freeze({ x: -30, y: -301 }),
  Object.freeze({ x: -71, y: -386 }),
  Object.freeze({ x: 57, y: -295 }),
  Object.freeze({ x: 30, y: -354 }),
  Object.freeze({ x: 48, y: -310 }),
  Object.freeze({ x: -52, y: -347 }),
  Object.freeze({ x: 135, y: -304 }),
  Object.freeze({ x: 119, y: -383 }),
  Object.freeze({ x: -10, y: -354 }),
  Object.freeze({ x: 37, y: -376 }),
  Object.freeze({ x: 77, y: -348 }),
  Object.freeze({ x: 119, y: -454 }),
  Object.freeze({ x: -152, y: -354 }),
  Object.freeze({ x: 37, y: -447 }),
  Object.freeze({ x: -65, y: -348 }),
  Object.freeze({ x: 122, y: -319 }),
  Object.freeze({ x: 118, y: -356 }),
  Object.freeze({ x: 40, y: -312 }),
  Object.freeze({ x: 205, y: -350 }),
  Object.freeze({ x: 162, y: -350 }),
  Object.freeze({ x: 56, y: -376 }),
  Object.freeze({ x: 80, y: -343 }),
  Object.freeze({ x: 143, y: -370 }),
  Object.freeze({ x: 174, y: -396 }),
  Object.freeze({ x: -36, y: -382 }),
  Object.freeze({ x: 92, y: -389 }),
  Object.freeze({ x: 51, y: -376 }),
  Object.freeze({ x: 243, y: -399 }),
  Object.freeze({ x: -42, y: -416 }),
  Object.freeze({ x: 161, y: -392 }),
  Object.freeze({ x: 45, y: -410 }),
  Object.freeze({ x: 253, y: -399 }),
  Object.freeze({ x: -42, y: -421 }),
  Object.freeze({ x: 171, y: -392 }),
  Object.freeze({ x: 45, y: -415 }),
  Object.freeze({ x: 269, y: -336 }),
  Object.freeze({ x: 84, y: -429 }),
  Object.freeze({ x: 187, y: -329 }),
  Object.freeze({ x: 171, y: -423 }),
  Object.freeze({ x: 112, y: -268 }),
  Object.freeze({ x: 220, y: -351 }),
  Object.freeze({ x: 30, y: -261 }),
  Object.freeze({ x: 307, y: -345 }),
  Object.freeze({ x: 342, y: -401 }),
  Object.freeze({ x: -46, y: -466 }),
  Object.freeze({ x: 260, y: -394 }),
  Object.freeze({ x: 41, y: -460 }),
  Object.freeze({ x: 346, y: -445 }),
  Object.freeze({ x: -134, y: -468 }),
  Object.freeze({ x: 264, y: -438 }),
  Object.freeze({ x: -47, y: -462 }),
  Object.freeze({ x: 289, y: -471 }),
  Object.freeze({ x: -186, y: -439 }),
  Object.freeze({ x: 207, y: -464 }),
  Object.freeze({ x: -99, y: -433 }),
  Object.freeze({ x: 254, y: -487 }),
  Object.freeze({ x: -218, y: -422 }),
  Object.freeze({ x: 172, y: -480 }),
  Object.freeze({ x: -131, y: -416 }),
  Object.freeze({ x: 209, y: -450 }),
  Object.freeze({ x: -144, y: -399 }),
  Object.freeze({ x: 127, y: -443 }),
  Object.freeze({ x: -57, y: -393 }),
  Object.freeze({ x: 391, y: -420 }),
  Object.freeze({ x: -84, y: -490 }),
  Object.freeze({ x: 309, y: -413 }),
  Object.freeze({ x: 3, y: -484 }),
  Object.freeze({ x: -58, y: -225 }),
  Object.freeze({ x: 306, y: -266 }),
  Object.freeze({ x: -140, y: -218 }),
  Object.freeze({ x: 393, y: -260 }),
  Object.freeze({ x: -47, y: -284 }),
  Object.freeze({ x: 188, y: -272 }),
  Object.freeze({ x: -129, y: -277 }),
  Object.freeze({ x: 275, y: -266 }),
  Object.freeze({ x: -22, y: -288 }),
  Object.freeze({ x: 180, y: -284 }),
  Object.freeze({ x: -104, y: -281 }),
  Object.freeze({ x: 267, y: -278 }),
  Object.freeze({ x: 3, y: -299 }),
  Object.freeze({ x: 158, y: -297 }),
  Object.freeze({ x: -79, y: -292 }),
  Object.freeze({ x: 245, y: -291 }),
  Object.freeze({ x: -23, y: -305 }),
  Object.freeze({ x: 146, y: -284 }),
  Object.freeze({ x: -105, y: -298 }),
  Object.freeze({ x: 233, y: -278 }),
  Object.freeze({ x: 125, y: -267 }),
  Object.freeze({ x: 222, y: -357 }),
  Object.freeze({ x: 43, y: -260 }),
  Object.freeze({ x: 309, y: -351 }),
  Object.freeze({ x: 123, y: -330 }),
  Object.freeze({ x: 96, y: -356 }),
  Object.freeze({ x: 41, y: -323 }),
  Object.freeze({ x: 183, y: -350 }),
  Object.freeze({ x: 169, y: -336 }),
  Object.freeze({ x: 84, y: -379 }),
  Object.freeze({ x: 87, y: -329 }),
  Object.freeze({ x: 171, y: -373 }),
  Object.freeze({ x: 211, y: -351 }),
  Object.freeze({ x: 54, y: -400 }),
  Object.freeze({ x: 129, y: -344 }),
  Object.freeze({ x: 141, y: -394 }),
  Object.freeze({ x: -38, y: -356 }),
  Object.freeze({ x: 44, y: -276 }),
  Object.freeze({ x: -120, y: -349 }),
  Object.freeze({ x: 131, y: -270 }),
  Object.freeze({ x: -30, y: -408 }),
  Object.freeze({ x: -60, y: -280 }),
  Object.freeze({ x: -112, y: -401 }),
  Object.freeze({ x: 27, y: -274 }),
  Object.freeze({ x: 274, y: -364 }),
  Object.freeze({ x: 28, y: -432 }),
  Object.freeze({ x: 192, y: -357 }),
  Object.freeze({ x: 115, y: -426 }),
  Object.freeze({ x: 270, y: -427 }),
  Object.freeze({ x: -98, y: -430 }),
  Object.freeze({ x: 188, y: -420 }),
  Object.freeze({ x: -11, y: -424 }),
  Object.freeze({ x: 308, y: -385 }),
  Object.freeze({ x: -14, y: -449 }),
  Object.freeze({ x: 226, y: -378 }),
  Object.freeze({ x: 73, y: -443 }),
  Object.freeze({ x: 305, y: -446 }),
  Object.freeze({ x: -136, y: -447 }),
  Object.freeze({ x: 223, y: -439 }),
  Object.freeze({ x: -49, y: -441 }),
  Object.freeze({ x: 396, y: -431 }),
  Object.freeze({ x: -106, y: -493 }),
  Object.freeze({ x: 314, y: -424 }),
  Object.freeze({ x: -19, y: -487 }),
  Object.freeze({ x: 310, y: -481 }),
  Object.freeze({ x: -206, y: -450 }),
  Object.freeze({ x: 228, y: -474 }),
  Object.freeze({ x: -119, y: -444 }),
  Object.freeze({ x: 256, y: -496 }),
  Object.freeze({ x: -236, y: -423 }),
  Object.freeze({ x: 174, y: -489 }),
  Object.freeze({ x: -149, y: -417 }),
  Object.freeze({ x: 149, y: -437 }),
  Object.freeze({ x: -118, y: -369 }),
  Object.freeze({ x: 67, y: -430 }),
  Object.freeze({ x: -31, y: -363 }),
  Object.freeze({ x: 167, y: -479 }),
  Object.freeze({ x: -202, y: -378 }),
  Object.freeze({ x: 85, y: -472 }),
  Object.freeze({ x: -115, y: -372 }),
  Object.freeze({ x: 191, y: -281 }),
  Object.freeze({ x: 194, y: -390 }),
  Object.freeze({ x: 109, y: -274 }),
  Object.freeze({ x: 281, y: -384 }),
  Object.freeze({ x: 225, y: -264 }),
  Object.freeze({ x: 228, y: -407 }),
  Object.freeze({ x: 143, y: -257 }),
  Object.freeze({ x: 315, y: -401 }),
  Object.freeze({ x: 435, y: -373 }),
  Object.freeze({ x: 10, y: -512 }),
  Object.freeze({ x: 353, y: -366 }),
  Object.freeze({ x: 97, y: -506 }),
  Object.freeze({ x: 372, y: -409 }),
  Object.freeze({ x: -62, y: -481 }),
  Object.freeze({ x: 290, y: -402 }),
  Object.freeze({ x: 25, y: -475 }),
  Object.freeze({ x: 405, y: -440 }),
  Object.freeze({ x: -124, y: -497 }),
  Object.freeze({ x: 323, y: -433 }),
  Object.freeze({ x: -37, y: -491 }),
  Object.freeze({ x: 267, y: -512 }),
  Object.freeze({ x: -268, y: -428 }),
  Object.freeze({ x: 185, y: -505 }),
  Object.freeze({ x: -181, y: -422 }),
  Object.freeze({ x: 224, y: -482 }),
  Object.freeze({ x: -208, y: -407 }),
  Object.freeze({ x: 142, y: -475 }),
  Object.freeze({ x: -121, y: -401 }),
  Object.freeze({ x: 180, y: -507 }),
  Object.freeze({ x: -258, y: -385 }),
  Object.freeze({ x: 98, y: -500 }),
  Object.freeze({ x: -171, y: -379 }),
  Object.freeze({ x: -41, y: -407 }),
  Object.freeze({ x: -58, y: -275 }),
  Object.freeze({ x: -123, y: -400 }),
  Object.freeze({ x: 29, y: -269 }),
  Object.freeze({ x: -12, y: -388 }),
  Object.freeze({ x: -20, y: -289 }),
  Object.freeze({ x: -94, y: -381 }),
  Object.freeze({ x: 67, y: -283 }),
  Object.freeze({ x: -14, y: -247 }),
  Object.freeze({ x: 262, y: -288 }),
  Object.freeze({ x: -96, y: -240 }),
  Object.freeze({ x: 349, y: -282 }),
  Object.freeze({ x: -23, y: -319 }),
  Object.freeze({ x: 118, y: -284 }),
  Object.freeze({ x: -105, y: -312 }),
  Object.freeze({ x: 205, y: -278 }),
  Object.freeze({ x: 62, y: -362 }),
  Object.freeze({ x: 32, y: -326 }),
  Object.freeze({ x: -20, y: -355 }),
  Object.freeze({ x: 119, y: -320 }),
  Object.freeze({ x: 43, y: -395 }),
  Object.freeze({ x: -34, y: -317 }),
  Object.freeze({ x: -39, y: -388 }),
  Object.freeze({ x: 53, y: -311 }),
  Object.freeze({ x: 100, y: -381 }),
  Object.freeze({ x: -6, y: -345 }),
  Object.freeze({ x: 18, y: -374 }),
  Object.freeze({ x: 81, y: -339 }),
  Object.freeze({ x: 183, y: -390 }),
  Object.freeze({ x: -24, y: -386 }),
  Object.freeze({ x: 101, y: -383 }),
  Object.freeze({ x: 63, y: -380 }),
  Object.freeze({ x: 232, y: -420 }),
  Object.freeze({ x: -84, y: -411 }),
  Object.freeze({ x: 150, y: -413 }),
  Object.freeze({ x: 3, y: -405 }),
  Object.freeze({ x: 188, y: -476 }),
  Object.freeze({ x: -196, y: -389 }),
  Object.freeze({ x: 106, y: -469 }),
  Object.freeze({ x: -109, y: -383 }),
  Object.freeze({ x: 139, y: -452 }),
  Object.freeze({ x: -148, y: -364 }),
  Object.freeze({ x: 57, y: -445 }),
  Object.freeze({ x: -61, y: -358 }),
  Object.freeze({ x: 86, y: -452 }),
  Object.freeze({ x: -148, y: -338 }),
  Object.freeze({ x: 4, y: -445 }),
  Object.freeze({ x: -61, y: -332 }),
  Object.freeze({ x: 256, y: -448 }),
  Object.freeze({ x: -140, y: -423 }),
  Object.freeze({ x: 174, y: -441 }),
  Object.freeze({ x: -53, y: -417 }),
  Object.freeze({ x: 352, y: -500 }),
  Object.freeze({ x: -244, y: -471 }),
  Object.freeze({ x: 270, y: -493 }),
  Object.freeze({ x: -157, y: -465 }),
  Object.freeze({ x: 319, y: -528 }),
  Object.freeze({ x: -300, y: -454 }),
  Object.freeze({ x: 237, y: -521 }),
  Object.freeze({ x: -213, y: -448 }),
  Object.freeze({ x: -132, y: -280 }),
  Object.freeze({ x: 196, y: -229 }),
  Object.freeze({ x: -214, y: -273 }),
  Object.freeze({ x: 283, y: -223 }),
  Object.freeze({ x: 175, y: -285 }),
  Object.freeze({ x: 186, y: -382 }),
  Object.freeze({ x: 93, y: -278 }),
  Object.freeze({ x: 273, y: -376 }),
  Object.freeze({ x: 188, y: -327 }),
  Object.freeze({ x: 102, y: -389 }),
  Object.freeze({ x: 106, y: -320 }),
  Object.freeze({ x: 189, y: -383 }),
  Object.freeze({ x: 238, y: -303 }),
  Object.freeze({ x: 150, y: -414 }),
  Object.freeze({ x: 156, y: -296 }),
  Object.freeze({ x: 237, y: -408 }),
  Object.freeze({ x: 447, y: -414 }),
  Object.freeze({ x: -72, y: -518 }),
  Object.freeze({ x: 365, y: -407 }),
  Object.freeze({ x: 15, y: -512 }),
  Object.freeze({ x: 355, y: -446 }),
  Object.freeze({ x: -136, y: -472 }),
  Object.freeze({ x: 273, y: -439 }),
  Object.freeze({ x: -49, y: -466 }),
  Object.freeze({ x: 374, y: -464 }),
  Object.freeze({ x: -172, y: -482 }),
  Object.freeze({ x: 292, y: -457 }),
  Object.freeze({ x: -85, y: -476 }),
  Object.freeze({ x: 260, y: -516 }),
  Object.freeze({ x: -276, y: -425 }),
  Object.freeze({ x: 178, y: -509 }),
  Object.freeze({ x: -189, y: -419 }),
  Object.freeze({ x: 183, y: -554 }),
  Object.freeze({ x: -352, y: -386 }),
  Object.freeze({ x: 101, y: -547 }),
  Object.freeze({ x: -265, y: -380 }),
  Object.freeze({ x: -40, y: -446 }),
  Object.freeze({ x: -136, y: -275 }),
  Object.freeze({ x: -122, y: -439 }),
  Object.freeze({ x: -49, y: -269 }),
  Object.freeze({ x: 10, y: -426 }),
  Object.freeze({ x: -96, y: -300 }),
  Object.freeze({ x: -72, y: -419 }),
  Object.freeze({ x: -9, y: -294 }),
  Object.freeze({ x: -156, y: -281 }),
  Object.freeze({ x: 194, y: -217 }),
  Object.freeze({ x: -238, y: -274 }),
  Object.freeze({ x: 281, y: -211 }),
  Object.freeze({ x: -153, y: -345 }),
  Object.freeze({ x: 66, y: -219 }),
  Object.freeze({ x: -235, y: -338 }),
  Object.freeze({ x: 153, y: -213 }),
  Object.freeze({ x: -7, y: -207 }),
  Object.freeze({ x: 342, y: -292 }),
  Object.freeze({ x: -89, y: -200 }),
  Object.freeze({ x: 429, y: -286 }),
  Object.freeze({ x: 111, y: -208 }),
  Object.freeze({ x: 340, y: -350 }),
  Object.freeze({ x: 29, y: -201 }),
  Object.freeze({ x: 427, y: -344 }),
  Object.freeze({ x: -18, y: -221 }),
  Object.freeze({ x: 314, y: -286 }),
  Object.freeze({ x: -100, y: -214 }),
  Object.freeze({ x: 401, y: -280 }),
  Object.freeze({ x: -198, y: -274 }),
  Object.freeze({ x: 208, y: -196 }),
  Object.freeze({ x: -280, y: -267 }),
  Object.freeze({ x: 295, y: -190 }),
  Object.freeze({ x: 222, y: -284 }),
  Object.freeze({ x: 188, y: -406 }),
  Object.freeze({ x: 140, y: -277 }),
  Object.freeze({ x: 275, y: -400 }),
  Object.freeze({ x: -54, y: -350 }),
  Object.freeze({ x: 56, y: -268 }),
  Object.freeze({ x: -136, y: -343 }),
  Object.freeze({ x: 143, y: -262 }),
  Object.freeze({ x: -238, y: -329 }),
  Object.freeze({ x: 98, y: -176 }),
  Object.freeze({ x: -320, y: -322 }),
  Object.freeze({ x: 185, y: -170 }),
  Object.freeze({ x: 62, y: -174 }),
  Object.freeze({ x: 408, y: -326 }),
  Object.freeze({ x: -20, y: -167 }),
  Object.freeze({ x: 495, y: -320 }),
  Object.freeze({ x: 474, y: -387 }),
  Object.freeze({ x: -18, y: -532 }),
  Object.freeze({ x: 392, y: -380 }),
  Object.freeze({ x: 69, y: -526 }),
]);

/** Native positions117B table of MonumentSceneData.c (positions). */
const POSITIONS_117B = Object.freeze([
  Object.freeze({ x: -95, y: -230 }),
  Object.freeze({ x: 296, y: -248 }),
  Object.freeze({ x: -177, y: -223 }),
  Object.freeze({ x: 383, y: -242 }),
  Object.freeze({ x: -91, y: -272 }),
  Object.freeze({ x: 212, y: -250 }),
  Object.freeze({ x: -173, y: -265 }),
  Object.freeze({ x: 299, y: -244 }),
  Object.freeze({ x: -29, y: -318 }),
  Object.freeze({ x: 120, y: -281 }),
  Object.freeze({ x: -111, y: -311 }),
  Object.freeze({ x: 207, y: -275 }),
  Object.freeze({ x: 8, y: -262 }),
  Object.freeze({ x: 232, y: -299 }),
  Object.freeze({ x: -74, y: -255 }),
  Object.freeze({ x: 319, y: -293 }),
  Object.freeze({ x: 25, y: -290 }),
  Object.freeze({ x: 176, y: -308 }),
  Object.freeze({ x: -57, y: -283 }),
  Object.freeze({ x: 263, y: -302 }),
  Object.freeze({ x: -61, y: -305 }),
  Object.freeze({ x: 146, y: -265 }),
  Object.freeze({ x: -143, y: -298 }),
  Object.freeze({ x: 233, y: -259 }),
  Object.freeze({ x: 62, y: -378 }),
  Object.freeze({ x: 0, y: -326 }),
  Object.freeze({ x: -20, y: -371 }),
  Object.freeze({ x: 87, y: -320 }),
  Object.freeze({ x: 101, y: -306 }),
  Object.freeze({ x: 144, y: -345 }),
  Object.freeze({ x: 19, y: -299 }),
  Object.freeze({ x: 231, y: -339 }),
  Object.freeze({ x: 133, y: -404 }),
  Object.freeze({ x: -52, y: -361 }),
  Object.freeze({ x: 51, y: -397 }),
  Object.freeze({ x: 35, y: -355 }),
  Object.freeze({ x: 225, y: -368 }),
  Object.freeze({ x: 20, y: -407 }),
  Object.freeze({ x: 143, y: -361 }),
  Object.freeze({ x: 107, y: -401 }),
  Object.freeze({ x: -7, y: -359 }),
  Object.freeze({ x: 38, y: -292 }),
  Object.freeze({ x: -89, y: -352 }),
  Object.freeze({ x: 125, y: -286 }),
  Object.freeze({ x: 71, y: -284 }),
  Object.freeze({ x: 188, y: -330 }),
  Object.freeze({ x: -11, y: -277 }),
  Object.freeze({ x: 275, y: -324 }),
  Object.freeze({ x: 41, y: -395 }),
  Object.freeze({ x: -34, y: -316 }),
  Object.freeze({ x: -41, y: -388 }),
  Object.freeze({ x: 53, y: -310 }),
  Object.freeze({ x: -6, y: -323 }),
  Object.freeze({ x: 110, y: -292 }),
  Object.freeze({ x: -88, y: -316 }),
  Object.freeze({ x: 197, y: -286 }),
  Object.freeze({ x: 230, y: -438 }),
  Object.freeze({ x: -120, y: -410 }),
  Object.freeze({ x: 148, y: -431 }),
  Object.freeze({ x: -33, y: -404 }),
  Object.freeze({ x: 276, y: -386 }),
  Object.freeze({ x: -16, y: -433 }),
  Object.freeze({ x: 194, y: -379 }),
  Object.freeze({ x: 71, y: -427 }),
  Object.freeze({ x: 307, y: -454 }),
  Object.freeze({ x: -152, y: -448 }),
  Object.freeze({ x: 225, y: -447 }),
  Object.freeze({ x: -65, y: -442 }),
  Object.freeze({ x: 260, y: -425 }),
  Object.freeze({ x: -94, y: -425 }),
  Object.freeze({ x: 178, y: -418 }),
  Object.freeze({ x: -7, y: -419 }),
  Object.freeze({ x: 250, y: -395 }),
  Object.freeze({ x: 26, y: -450 }),
  Object.freeze({ x: 168, y: -388 }),
  Object.freeze({ x: 113, y: -444 }),
  Object.freeze({ x: 316, y: -402 }),
  Object.freeze({ x: -48, y: -453 }),
  Object.freeze({ x: 234, y: -395 }),
  Object.freeze({ x: 39, y: -447 }),
  Object.freeze({ x: 270, y: -383 }),
  Object.freeze({ x: 50, y: -460 }),
  Object.freeze({ x: 188, y: -376 }),
  Object.freeze({ x: 137, y: -454 }),
  Object.freeze({ x: 270, y: -462 }),
  Object.freeze({ x: -168, y: -430 }),
  Object.freeze({ x: 188, y: -455 }),
  Object.freeze({ x: -81, y: -424 }),
  Object.freeze({ x: -106, y: -294 }),
  Object.freeze({ x: 168, y: -242 }),
  Object.freeze({ x: -188, y: -287 }),
  Object.freeze({ x: 255, y: -236 }),
  Object.freeze({ x: 14, y: -266 }),
  Object.freeze({ x: 224, y: -302 }),
  Object.freeze({ x: -68, y: -259 }),
  Object.freeze({ x: 311, y: -296 }),
  Object.freeze({ x: -1, y: -297 }),
  Object.freeze({ x: 162, y: -295 }),
  Object.freeze({ x: -83, y: -290 }),
  Object.freeze({ x: 249, y: -289 }),
  Object.freeze({ x: -4, y: -330 }),
  Object.freeze({ x: 96, y: -293 }),
  Object.freeze({ x: -86, y: -323 }),
  Object.freeze({ x: 183, y: -287 }),
  Object.freeze({ x: -20, y: -320 }),
  Object.freeze({ x: 116, y: -285 }),
  Object.freeze({ x: -102, y: -313 }),
  Object.freeze({ x: 203, y: -279 }),
  Object.freeze({ x: -35, y: -228 }),
  Object.freeze({ x: 300, y: -278 }),
  Object.freeze({ x: -117, y: -221 }),
  Object.freeze({ x: 387, y: -272 }),
  Object.freeze({ x: -37, y: -291 }),
  Object.freeze({ x: 174, y: -277 }),
  Object.freeze({ x: -119, y: -284 }),
  Object.freeze({ x: 261, y: -271 }),
  Object.freeze({ x: 11, y: -393 }),
  Object.freeze({ x: -30, y: -301 }),
  Object.freeze({ x: -71, y: -386 }),
  Object.freeze({ x: 57, y: -295 }),
  Object.freeze({ x: 30, y: -354 }),
  Object.freeze({ x: 48, y: -310 }),
  Object.freeze({ x: -52, y: -347 }),
  Object.freeze({ x: 135, y: -304 }),
  Object.freeze({ x: 119, y: -383 }),
  Object.freeze({ x: -10, y: -354 }),
  Object.freeze({ x: 37, y: -376 }),
  Object.freeze({ x: 77, y: -348 }),
  Object.freeze({ x: 119, y: -454 }),
  Object.freeze({ x: -10, y: -425 }),
  Object.freeze({ x: 37, y: -447 }),
  Object.freeze({ x: 77, y: -419 }),
  Object.freeze({ x: 122, y: -319 }),
  Object.freeze({ x: 118, y: -356 }),
  Object.freeze({ x: 40, y: -312 }),
  Object.freeze({ x: 205, y: -350 }),
  Object.freeze({ x: 162, y: -350 }),
  Object.freeze({ x: 56, y: -376 }),
  Object.freeze({ x: 80, y: -343 }),
  Object.freeze({ x: 143, y: -370 }),
  Object.freeze({ x: 174, y: -396 }),
  Object.freeze({ x: 56, y: -428 }),
  Object.freeze({ x: 92, y: -389 }),
  Object.freeze({ x: 143, y: -422 }),
  Object.freeze({ x: 243, y: -399 }),
  Object.freeze({ x: -42, y: -416 }),
  Object.freeze({ x: 161, y: -392 }),
  Object.freeze({ x: 45, y: -410 }),
  Object.freeze({ x: 253, y: -399 }),
  Object.freeze({ x: -42, y: -421 }),
  Object.freeze({ x: 171, y: -392 }),
  Object.freeze({ x: 45, y: -415 }),
  Object.freeze({ x: 269, y: -336 }),
  Object.freeze({ x: 84, y: -429 }),
  Object.freeze({ x: 187, y: -329 }),
  Object.freeze({ x: 171, y: -423 }),
  Object.freeze({ x: 112, y: -268 }),
  Object.freeze({ x: 220, y: -351 }),
  Object.freeze({ x: 30, y: -261 }),
  Object.freeze({ x: 307, y: -345 }),
  Object.freeze({ x: 342, y: -401 }),
  Object.freeze({ x: -46, y: -466 }),
  Object.freeze({ x: 260, y: -394 }),
  Object.freeze({ x: 41, y: -460 }),
  Object.freeze({ x: 346, y: -445 }),
  Object.freeze({ x: -134, y: -468 }),
  Object.freeze({ x: 264, y: -438 }),
  Object.freeze({ x: -47, y: -462 }),
  Object.freeze({ x: 289, y: -471 }),
  Object.freeze({ x: -186, y: -439 }),
  Object.freeze({ x: 207, y: -464 }),
  Object.freeze({ x: -99, y: -433 }),
  Object.freeze({ x: 254, y: -487 }),
  Object.freeze({ x: -218, y: -422 }),
  Object.freeze({ x: 172, y: -480 }),
  Object.freeze({ x: -131, y: -416 }),
  Object.freeze({ x: 209, y: -450 }),
  Object.freeze({ x: -144, y: -399 }),
  Object.freeze({ x: 127, y: -443 }),
  Object.freeze({ x: -57, y: -393 }),
  Object.freeze({ x: 391, y: -420 }),
  Object.freeze({ x: -84, y: -490 }),
  Object.freeze({ x: 309, y: -413 }),
  Object.freeze({ x: 3, y: -484 }),
  Object.freeze({ x: -58, y: -225 }),
  Object.freeze({ x: 306, y: -266 }),
  Object.freeze({ x: -140, y: -218 }),
  Object.freeze({ x: 393, y: -260 }),
  Object.freeze({ x: -47, y: -284 }),
  Object.freeze({ x: 306, y: -331 }),
  Object.freeze({ x: -129, y: -277 }),
  Object.freeze({ x: 393, y: -325 }),
  Object.freeze({ x: -22, y: -288 }),
  Object.freeze({ x: 298, y: -343 }),
  Object.freeze({ x: -104, y: -281 }),
  Object.freeze({ x: 385, y: -337 }),
  Object.freeze({ x: 3, y: -299 }),
  Object.freeze({ x: 276, y: -356 }),
  Object.freeze({ x: -79, y: -292 }),
  Object.freeze({ x: 363, y: -350 }),
  Object.freeze({ x: -23, y: -305 }),
  Object.freeze({ x: 264, y: -343 }),
  Object.freeze({ x: -105, y: -298 }),
  Object.freeze({ x: 351, y: -337 }),
  Object.freeze({ x: 125, y: -267 }),
  Object.freeze({ x: 222, y: -357 }),
  Object.freeze({ x: 43, y: -260 }),
  Object.freeze({ x: 309, y: -351 }),
  Object.freeze({ x: 123, y: -330 }),
  Object.freeze({ x: 226, y: -421 }),
  Object.freeze({ x: 41, y: -323 }),
  Object.freeze({ x: 313, y: -415 }),
  Object.freeze({ x: 139, y: -336 }),
  Object.freeze({ x: 214, y: -429 }),
  Object.freeze({ x: 57, y: -329 }),
  Object.freeze({ x: 301, y: -423 }),
  Object.freeze({ x: 181, y: -351 }),
  Object.freeze({ x: 184, y: -450 }),
  Object.freeze({ x: 99, y: -344 }),
  Object.freeze({ x: 271, y: -444 }),
  Object.freeze({ x: -8, y: -356 }),
  Object.freeze({ x: 44, y: -291 }),
  Object.freeze({ x: -90, y: -349 }),
  Object.freeze({ x: 131, y: -285 }),
  Object.freeze({ x: -16, y: -408 }),
  Object.freeze({ x: 70, y: -352 }),
  Object.freeze({ x: -98, y: -401 }),
  Object.freeze({ x: 157, y: -346 }),
  Object.freeze({ x: 274, y: -364 }),
  Object.freeze({ x: 28, y: -432 }),
  Object.freeze({ x: 192, y: -357 }),
  Object.freeze({ x: 115, y: -426 }),
  Object.freeze({ x: 270, y: -427 }),
  Object.freeze({ x: 32, y: -495 }),
  Object.freeze({ x: 188, y: -420 }),
  Object.freeze({ x: 119, y: -489 }),
  Object.freeze({ x: 308, y: -385 }),
  Object.freeze({ x: -14, y: -449 }),
  Object.freeze({ x: 226, y: -378 }),
  Object.freeze({ x: 73, y: -443 }),
  Object.freeze({ x: 305, y: -446 }),
  Object.freeze({ x: -6, y: -512 }),
  Object.freeze({ x: 223, y: -439 }),
  Object.freeze({ x: 81, y: -506 }),
  Object.freeze({ x: 396, y: -431 }),
  Object.freeze({ x: -106, y: -493 }),
  Object.freeze({ x: 314, y: -424 }),
  Object.freeze({ x: -19, y: -487 }),
  Object.freeze({ x: 310, y: -481 }),
  Object.freeze({ x: -206, y: -450 }),
  Object.freeze({ x: 228, y: -474 }),
  Object.freeze({ x: -119, y: -444 }),
  Object.freeze({ x: 256, y: -496 }),
  Object.freeze({ x: -236, y: -423 }),
  Object.freeze({ x: 174, y: -489 }),
  Object.freeze({ x: -149, y: -417 }),
  Object.freeze({ x: 149, y: -437 }),
  Object.freeze({ x: -118, y: -369 }),
  Object.freeze({ x: 67, y: -430 }),
  Object.freeze({ x: -31, y: -363 }),
  Object.freeze({ x: 167, y: -479 }),
  Object.freeze({ x: -72, y: -443 }),
  Object.freeze({ x: 85, y: -472 }),
  Object.freeze({ x: 15, y: -437 }),
  Object.freeze({ x: 191, y: -281 }),
  Object.freeze({ x: 194, y: -390 }),
  Object.freeze({ x: 109, y: -274 }),
  Object.freeze({ x: 281, y: -384 }),
  Object.freeze({ x: 225, y: -264 }),
  Object.freeze({ x: 228, y: -407 }),
  Object.freeze({ x: 143, y: -257 }),
  Object.freeze({ x: 315, y: -401 }),
  Object.freeze({ x: 435, y: -373 }),
  Object.freeze({ x: 10, y: -512 }),
  Object.freeze({ x: 353, y: -366 }),
  Object.freeze({ x: 97, y: -506 }),
  Object.freeze({ x: 372, y: -409 }),
  Object.freeze({ x: -62, y: -481 }),
  Object.freeze({ x: 290, y: -402 }),
  Object.freeze({ x: 25, y: -475 }),
  Object.freeze({ x: 405, y: -440 }),
  Object.freeze({ x: -124, y: -497 }),
  Object.freeze({ x: 323, y: -433 }),
  Object.freeze({ x: -37, y: -491 }),
  Object.freeze({ x: 267, y: -512 }),
  Object.freeze({ x: -268, y: -428 }),
  Object.freeze({ x: 185, y: -505 }),
  Object.freeze({ x: -181, y: -422 }),
  Object.freeze({ x: 224, y: -482 }),
  Object.freeze({ x: -208, y: -407 }),
  Object.freeze({ x: 142, y: -475 }),
  Object.freeze({ x: -121, y: -401 }),
  Object.freeze({ x: 180, y: -507 }),
  Object.freeze({ x: -258, y: -385 }),
  Object.freeze({ x: 98, y: -500 }),
  Object.freeze({ x: -171, y: -379 }),
  Object.freeze({ x: -41, y: -407 }),
  Object.freeze({ x: -58, y: -275 }),
  Object.freeze({ x: -123, y: -400 }),
  Object.freeze({ x: 29, y: -269 }),
  Object.freeze({ x: -12, y: -388 }),
  Object.freeze({ x: -20, y: -289 }),
  Object.freeze({ x: -94, y: -381 }),
  Object.freeze({ x: 67, y: -283 }),
  Object.freeze({ x: -14, y: -247 }),
  Object.freeze({ x: 262, y: -288 }),
  Object.freeze({ x: -96, y: -240 }),
  Object.freeze({ x: 349, y: -282 }),
  Object.freeze({ x: -23, y: -319 }),
  Object.freeze({ x: 268, y: -359 }),
  Object.freeze({ x: -105, y: -312 }),
  Object.freeze({ x: 355, y: -353 }),
  Object.freeze({ x: 62, y: -362 }),
  Object.freeze({ x: 182, y: -401 }),
  Object.freeze({ x: -20, y: -355 }),
  Object.freeze({ x: 269, y: -395 }),
  Object.freeze({ x: 43, y: -395 }),
  Object.freeze({ x: 156, y: -412 }),
  Object.freeze({ x: -39, y: -388 }),
  Object.freeze({ x: 243, y: -406 }),
  Object.freeze({ x: 100, y: -381 }),
  Object.freeze({ x: 184, y: -440 }),
  Object.freeze({ x: 18, y: -374 }),
  Object.freeze({ x: 271, y: -434 }),
  Object.freeze({ x: 183, y: -390 }),
  Object.freeze({ x: 166, y: -481 }),
  Object.freeze({ x: 101, y: -383 }),
  Object.freeze({ x: 253, y: -475 }),
  Object.freeze({ x: 232, y: -420 }),
  Object.freeze({ x: 106, y: -506 }),
  Object.freeze({ x: 150, y: -413 }),
  Object.freeze({ x: 193, y: -500 }),
  Object.freeze({ x: 188, y: -476 }),
  Object.freeze({ x: 74, y: -524 }),
  Object.freeze({ x: 106, y: -469 }),
  Object.freeze({ x: 161, y: -518 }),
  Object.freeze({ x: 139, y: -452 }),
  Object.freeze({ x: 122, y: -499 }),
  Object.freeze({ x: 57, y: -445 }),
  Object.freeze({ x: 209, y: -493 }),
  Object.freeze({ x: 86, y: -452 }),
  Object.freeze({ x: 122, y: -473 }),
  Object.freeze({ x: 4, y: -445 }),
  Object.freeze({ x: 209, y: -467 }),
  Object.freeze({ x: 256, y: -448 }),
  Object.freeze({ x: 10, y: -498 }),
  Object.freeze({ x: 174, y: -441 }),
  Object.freeze({ x: 97, y: -492 }),
  Object.freeze({ x: 352, y: -500 }),
  Object.freeze({ x: -94, y: -546 }),
  Object.freeze({ x: 270, y: -493 }),
  Object.freeze({ x: -7, y: -540 }),
  Object.freeze({ x: 319, y: -528 }),
  Object.freeze({ x: -90, y: -559 }),
  Object.freeze({ x: 237, y: -521 }),
  Object.freeze({ x: -3, y: -553 }),
  Object.freeze({ x: -132, y: -280 }),
  Object.freeze({ x: 196, y: -229 }),
  Object.freeze({ x: -214, y: -273 }),
  Object.freeze({ x: 283, y: -223 }),
  Object.freeze({ x: 175, y: -285 }),
  Object.freeze({ x: 186, y: -382 }),
  Object.freeze({ x: 93, y: -278 }),
  Object.freeze({ x: 273, y: -376 }),
  Object.freeze({ x: 188, y: -327 }),
  Object.freeze({ x: 186, y: -431 }),
  Object.freeze({ x: 106, y: -320 }),
  Object.freeze({ x: 273, y: -425 }),
  Object.freeze({ x: 238, y: -303 }),
  Object.freeze({ x: 234, y: -456 }),
  Object.freeze({ x: 156, y: -296 }),
  Object.freeze({ x: 321, y: -450 }),
  Object.freeze({ x: 447, y: -414 }),
  Object.freeze({ x: 12, y: -560 }),
  Object.freeze({ x: 365, y: -407 }),
  Object.freeze({ x: 99, y: -554 }),
  Object.freeze({ x: 355, y: -446 }),
  Object.freeze({ x: -52, y: -514 }),
  Object.freeze({ x: 273, y: -439 }),
  Object.freeze({ x: 35, y: -508 }),
  Object.freeze({ x: 374, y: -464 }),
  Object.freeze({ x: -88, y: -524 }),
  Object.freeze({ x: 292, y: -457 }),
  Object.freeze({ x: -1, y: -518 }),
  Object.freeze({ x: 260, y: -516 }),
  Object.freeze({ x: -276, y: -425 }),
  Object.freeze({ x: 178, y: -509 }),
  Object.freeze({ x: -189, y: -419 }),
  Object.freeze({ x: 183, y: -554 }),
  Object.freeze({ x: -352, y: -386 }),
  Object.freeze({ x: 101, y: -547 }),
  Object.freeze({ x: -265, y: -380 }),
  Object.freeze({ x: -40, y: -446 }),
  Object.freeze({ x: -136, y: -275 }),
  Object.freeze({ x: -122, y: -439 }),
  Object.freeze({ x: -49, y: -269 }),
  Object.freeze({ x: 10, y: -426 }),
  Object.freeze({ x: -96, y: -300 }),
  Object.freeze({ x: -72, y: -419 }),
  Object.freeze({ x: -9, y: -294 }),
  Object.freeze({ x: -156, y: -281 }),
  Object.freeze({ x: 194, y: -217 }),
  Object.freeze({ x: -238, y: -274 }),
  Object.freeze({ x: 281, y: -211 }),
  Object.freeze({ x: -153, y: -345 }),
  Object.freeze({ x: 66, y: -219 }),
  Object.freeze({ x: -235, y: -338 }),
  Object.freeze({ x: 153, y: -213 }),
  Object.freeze({ x: -7, y: -207 }),
  Object.freeze({ x: 342, y: -292 }),
  Object.freeze({ x: -89, y: -200 }),
  Object.freeze({ x: 429, y: -286 }),
  Object.freeze({ x: 111, y: -208 }),
  Object.freeze({ x: 340, y: -350 }),
  Object.freeze({ x: 29, y: -201 }),
  Object.freeze({ x: 427, y: -344 }),
  Object.freeze({ x: -18, y: -221 }),
  Object.freeze({ x: 314, y: -286 }),
  Object.freeze({ x: -100, y: -214 }),
  Object.freeze({ x: 401, y: -280 }),
  Object.freeze({ x: -198, y: -274 }),
  Object.freeze({ x: 208, y: -196 }),
  Object.freeze({ x: -280, y: -267 }),
  Object.freeze({ x: 295, y: -190 }),
  Object.freeze({ x: 222, y: -284 }),
  Object.freeze({ x: 188, y: -406 }),
  Object.freeze({ x: 140, y: -277 }),
  Object.freeze({ x: 275, y: -400 }),
  Object.freeze({ x: -54, y: -350 }),
  Object.freeze({ x: 56, y: -268 }),
  Object.freeze({ x: -136, y: -343 }),
  Object.freeze({ x: 143, y: -262 }),
  Object.freeze({ x: -238, y: -329 }),
  Object.freeze({ x: 98, y: -176 }),
  Object.freeze({ x: -320, y: -322 }),
  Object.freeze({ x: 185, y: -170 }),
  Object.freeze({ x: 62, y: -174 }),
  Object.freeze({ x: 408, y: -326 }),
  Object.freeze({ x: -20, y: -167 }),
  Object.freeze({ x: 495, y: -320 }),
  Object.freeze({ x: 474, y: -387 }),
  Object.freeze({ x: -18, y: -532 }),
  Object.freeze({ x: 392, y: -380 }),
  Object.freeze({ x: 69, y: -526 }),
]);

/** Native sequences118 table of MonumentSceneData.c (sequences). */
const SEQUENCES_118 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 8, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 8, lastFrame: 80, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 8, lastFrame: 80, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions119 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_119 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences120 table of MonumentSceneData.c (sequences). */
const SEQUENCES_120 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 7, images: 7, lastFrame: 75, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 8, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 6, images: 8, lastFrame: 90, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 9, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 6, images: 8, lastFrame: 70, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 9, images: 8, lastFrame: 150, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 7, images: 8, lastFrame: 150, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 8, lastFrame: 75, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 8, lastFrame: 75, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 8, lastFrame: 50, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 8, lastFrame: 50, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions121 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_121 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(4, 0), entry(5, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(11, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(9, 0), entry(9, 0), entry(9, 0), entry(3, 0)]),
  Object.freeze([entry(5, 0), entry(12, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(8, 0), entry(12, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(10, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences122 table of MonumentSceneData.c (sequences). */
const SEQUENCES_122 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 15, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 15, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 16, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 16, images: 8, lastFrame: 60, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 14, images: 8, lastFrame: 60, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 15, images: 8, lastFrame: 70, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 8, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 15, images: 8, lastFrame: 60, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 8, lastFrame: 60, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 16, images: 8, lastFrame: 100, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions123 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_123 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(11, 0), entry(11, 0), entry(7, 0), entry(6, 0)]),
  Object.freeze([entry(4, 0), entry(11, 0), entry(11, 0), entry(6, 0), entry(11, 0)]),
  Object.freeze([entry(5, 0), entry(12, 0), entry(12, 0), entry(7, 0), entry(9, 0)]),
  Object.freeze([entry(6, 0), entry(13, 0), entry(4, 0), entry(5, 0), entry(13, 0)]),
  Object.freeze([entry(7, 0), entry(12, 0), entry(12, 0), entry(8, 0), entry(9, 0)]),
  Object.freeze([entry(8, 0), entry(10, 0), entry(10, 0), entry(4, 0), entry(13, 0)]),
  Object.freeze([entry(9, 0), entry(11, 0), entry(11, 0), entry(6, 0), entry(11, 0)]),
  Object.freeze([entry(10, 0), entry(13, 0), entry(13, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(11, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(8, 0), entry(9, 0), entry(12, 0), entry(-1, 0)]),
]);

/** Native sequences124 table of MonumentSceneData.c (sequences). */
const SEQUENCES_124 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 3, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 5, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 5, images: 7, lastFrame: 30, imageAdd: Object.freeze([5, 2, 5, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 4, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 2, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 3, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 12, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 12, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 12, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 5, images: 12, lastFrame: 100, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 5, images: 12, lastFrame: 75, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 12, lastFrame: 75, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 2, images: 12, lastFrame: 75, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 1, images: 12, lastFrame: 75, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 2, images: 12, lastFrame: 75, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions125 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_125 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(2, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(10, 0), entry(15, 0), entry(4, 0), entry(10, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(12, 0), entry(17, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(14, 0), entry(19, 0), entry(20, 0), entry(20, 0)]),
  Object.freeze([entry(5, 0), entry(19, 0), entry(14, 0), entry(20, 0), entry(20, 0)]),
  Object.freeze([entry(6, 0), entry(13, 0), entry(18, 0), entry(8, 0), entry(9, 0)]),
  Object.freeze([entry(7, 0), entry(18, 0), entry(13, 0), entry(9, 0), entry(8, 0)]),
  Object.freeze([entry(8, 0), entry(16, 0), entry(11, 0), entry(5, 0), entry(6, 0)]),
  Object.freeze([entry(9, 0), entry(12, 0), entry(12, 0), entry(17, 0), entry(7, 0)]),
  Object.freeze([entry(10, 0), entry(4, 0), entry(15, 0), entry(15, 0), entry(15, 0)]),
  Object.freeze([entry(11, 0), entry(5, 0), entry(6, 0), entry(16, 0), entry(6, 0)]),
  Object.freeze([entry(12, 0), entry(7, 0), entry(17, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(8, 0), entry(18, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(19, 0), entry(20, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(14, 0), entry(19, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(19, 0), entry(14, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(8, 0), entry(13, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(5, 0), entry(11, 0), entry(6, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(4, 0), entry(10, 0), entry(4, 0), entry(15, 0)]),
  Object.freeze([entry(20, 0), entry(16, 0), entry(11, 0), entry(6, 0), entry(6, 0)]),
]);

/** Native sequences126 table of MonumentSceneData.c (sequences). */
const SEQUENCES_126 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 10, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 0, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 3, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 1, lastFrame: 70, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 2, lastFrame: 80, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 0, lastFrame: 30, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 2, images: 0, lastFrame: 40, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 1, lastFrame: 60, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 2, lastFrame: 60, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions127 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_127 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences128 table of MonumentSceneData.c (sequences). */
const SEQUENCES_128 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 9, images: 12, lastFrame: 100, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 8, lastFrame: 140, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 12, images: 12, lastFrame: 110, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 10, images: 12, lastFrame: 100, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 13, images: 8, lastFrame: 130, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 11, images: 12, lastFrame: 140, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions129 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_129 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences130 table of MonumentSceneData.c (sequences). */
const SEQUENCES_130 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 10, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 0, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 0, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 9, images: 0, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 0, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 1, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 2, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 1, lastFrame: 50, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 2, lastFrame: 50, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions131 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_131 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences132 table of MonumentSceneData.c (sequences). */
const SEQUENCES_132 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 19, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 16, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 14, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 21, images: 12, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 13, lastFrame: 50, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 17, images: 13, lastFrame: 50, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 16, images: 12, lastFrame: 80, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 21, images: 8, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 16, images: 12, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 14, images: 8, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 20, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 18, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions133 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_133 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(11, 0), entry(4, 0), entry(11, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(11, 0), entry(11, 0), entry(4, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(11, 0), entry(11, 0), entry(11, 0), entry(4, 0)]),
  Object.freeze([entry(13, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(15, 0), entry(9, 0), entry(9, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences134 table of MonumentSceneData.c (sequences). */
const SEQUENCES_134 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 10, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 0, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 0, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 19, images: 0, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 1, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 2, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions135 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_135 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences136 table of MonumentSceneData.c (sequences). */
const SEQUENCES_136 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 105, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 105, positionTo: 22, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 12, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 105, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 105, positionTo: 0, images: 7, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 23, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 8, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 12, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 28, images: 7, lastFrame: 40, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 8, lastFrame: 80, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 12, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions137 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_137 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences138 table of MonumentSceneData.c (sequences). */
const SEQUENCES_138 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 10, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 27, images: 0, lastFrame: 30, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 1, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 2, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions139 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_139 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences140 table of MonumentSceneData.c (sequences). */
const SEQUENCES_140 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 105, images: 7, lastFrame: 40, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 105, positionTo: 29, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 29, images: 12, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 12, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 33, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 12, lastFrame: 100, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 31, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 32, images: 13, lastFrame: 50, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 12, lastFrame: 80, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 31, images: 13, lastFrame: 50, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 34, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 34, positionTo: 35, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 12, lastFrame: 150, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions141 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_141 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences142 table of MonumentSceneData.c (sequences). */
const SEQUENCES_142 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 10, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 105, images: 0, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 105, positionTo: 107, images: 0, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 107, positionTo: 107, images: 1, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 107, positionTo: 107, images: 2, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 107, positionTo: 105, images: 0, lastFrame: 80, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 105, positionTo: 27, images: 0, lastFrame: 80, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 39, images: 0, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 39, images: 1, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 39, images: 2, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions143 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_143 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences144 table of MonumentSceneData.c (sequences). */
const SEQUENCES_144 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 40, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 45, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 41, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 41, images: 12, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 42, images: 7, lastFrame: 60, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 12, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 7, lastFrame: 40, imageAdd: Object.freeze([5, 3, 5, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 12, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 44, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 12, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions145 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_145 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences146 table of MonumentSceneData.c (sequences). */
const SEQUENCES_146 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 0, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 0, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 40, images: 0, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 1, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 45, images: 0, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 41, images: 0, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 42, images: 0, lastFrame: 60, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 0, lastFrame: 40, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 44, images: 0, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 1, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 2, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions147 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_147 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences148 table of MonumentSceneData.c (sequences). */
const SEQUENCES_148 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 46, images: 7, lastFrame: 30, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 47, images: 13, lastFrame: 50, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 48, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 49, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 47, images: 7, lastFrame: 30, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 50, images: 8, lastFrame: 100, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 50, images: 12, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 50, images: 8, lastFrame: 60, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions149 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_149 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences150 table of MonumentSceneData.c (sequences). */
const SEQUENCES_150 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 60, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 51, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 52, images: 13, lastFrame: 80, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 53, images: 8, lastFrame: 80, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 54, images: 8, lastFrame: 80, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 53, images: 12, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 52, images: 12, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 51, images: 13, lastFrame: 80, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 104, images: 7, lastFrame: 80, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 0, images: 7, lastFrame: 60, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 105, images: 7, lastFrame: 60, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 105, positionTo: 55, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 56, images: 13, lastFrame: 80, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 56, images: 8, lastFrame: 80, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 56, images: 12, lastFrame: 80, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions151 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_151 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences152 table of MonumentSceneData.c (sequences). */
const SEQUENCES_152 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 106, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 57, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 57, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 59, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 59, positionTo: 60, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 59, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 59, positionTo: 61, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 62, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 12, lastFrame: 60, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 63, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 63, images: 12, lastFrame: 40, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 64, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 65, images: 13, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 12, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions153 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_153 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(17, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(17, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(18, 0), entry(19, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(19, 0), entry(18, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences154 table of MonumentSceneData.c (sequences). */
const SEQUENCES_154 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 66, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 66, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 67, images: 8, lastFrame: 60, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 68, images: 8, lastFrame: 200, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 68, positionTo: 69, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions155 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_155 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences156 table of MonumentSceneData.c (sequences). */
const SEQUENCES_156 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 89, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 89, images: 8, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 89, images: 12, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 76, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 76, images: 8, lastFrame: 90, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 76, images: 12, lastFrame: 90, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 77, images: 13, lastFrame: 70, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 8, lastFrame: 90, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 77, images: 8, lastFrame: 90, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions157 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_157 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences158 table of MonumentSceneData.c (sequences). */
const SEQUENCES_158 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 76, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 77, images: 13, lastFrame: 70, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 79, images: 7, lastFrame: 30, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 79, positionTo: 80, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 80, positionTo: 81, images: 8, lastFrame: 80, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 81, positionTo: 82, images: 8, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 83, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 84, images: 8, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 8, lastFrame: 80, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions159 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_159 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences160 table of MonumentSceneData.c (sequences). */
const SEQUENCES_160 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 76, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 77, images: 13, lastFrame: 70, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 80, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 80, positionTo: 81, images: 7, lastFrame: 40, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 81, positionTo: 82, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 86, images: 7, lastFrame: 40, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 86, positionTo: 87, images: 8, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 7, lastFrame: 40, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 72, images: 8, lastFrame: 80, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions161 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_161 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences162 table of MonumentSceneData.c (sequences). */
const SEQUENCES_162 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 104, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 104, positionTo: 90, images: 7, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 91, images: 13, lastFrame: 50, imageAdd: Object.freeze([1, 0, 1, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 91, positionTo: 92, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 92, positionTo: 93, images: 8, lastFrame: 130, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 94, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 95, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 95, positionTo: 95, images: 8, lastFrame: 80, imageAdd: Object.freeze([4, 2, 4, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions163 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_163 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences164 table of MonumentSceneData.c (sequences). */
const SEQUENCES_164 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 100, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 4, 6, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 101, images: 8, lastFrame: 90, imageAdd: Object.freeze([7, 5, 7, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 100, images: 7, lastFrame: 50, imageAdd: Object.freeze([3, 1, 3, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 0, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 0, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 102, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 103, images: 8, lastFrame: 90, imageAdd: Object.freeze([1, 7, 1, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions165 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_165 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native positions166 table of MonumentSceneData.c (positions). */
const POSITIONS_166 = Object.freeze([
  Object.freeze({ x: -213, y: -84 }),
  Object.freeze({ x: 97, y: -234 }),
  Object.freeze({ x: -213, y: -394 }),
  Object.freeze({ x: -523, y: -234 }),
  Object.freeze({ x: 53, y: -265 }),
  Object.freeze({ x: 363, y: -415 }),
  Object.freeze({ x: 53, y: -575 }),
  Object.freeze({ x: -257, y: -415 }),
  Object.freeze({ x: -19, y: -253 }),
  Object.freeze({ x: 291, y: -403 }),
  Object.freeze({ x: -19, y: -563 }),
  Object.freeze({ x: -329, y: -403 }),
  Object.freeze({ x: 68, y: -227 }),
  Object.freeze({ x: 378, y: -377 }),
  Object.freeze({ x: 68, y: -537 }),
  Object.freeze({ x: -242, y: -377 }),
  Object.freeze({ x: 45, y: -239 }),
  Object.freeze({ x: 355, y: -389 }),
  Object.freeze({ x: 45, y: -549 }),
  Object.freeze({ x: -265, y: -389 }),
  Object.freeze({ x: -9, y: -265 }),
  Object.freeze({ x: 301, y: -415 }),
  Object.freeze({ x: -9, y: -575 }),
  Object.freeze({ x: -319, y: -415 }),
  Object.freeze({ x: 92, y: -243 }),
  Object.freeze({ x: 402, y: -393 }),
  Object.freeze({ x: 92, y: -553 }),
  Object.freeze({ x: -218, y: -393 }),
  Object.freeze({ x: 80, y: -280 }),
  Object.freeze({ x: 390, y: -430 }),
  Object.freeze({ x: 80, y: -590 }),
  Object.freeze({ x: -230, y: -430 }),
  Object.freeze({ x: 29, y: -289 }),
  Object.freeze({ x: 339, y: -439 }),
  Object.freeze({ x: 29, y: -599 }),
  Object.freeze({ x: -281, y: -439 }),
  Object.freeze({ x: 35, y: -312 }),
  Object.freeze({ x: 345, y: -462 }),
  Object.freeze({ x: 35, y: -622 }),
  Object.freeze({ x: -275, y: -462 }),
  Object.freeze({ x: 28, y: -210 }),
  Object.freeze({ x: 338, y: -360 }),
  Object.freeze({ x: 28, y: -520 }),
  Object.freeze({ x: -282, y: -360 }),
  Object.freeze({ x: -61, y: -240 }),
  Object.freeze({ x: 249, y: -390 }),
  Object.freeze({ x: -61, y: -550 }),
  Object.freeze({ x: -371, y: -390 }),
  Object.freeze({ x: 95, y: -222 }),
  Object.freeze({ x: 405, y: -372 }),
  Object.freeze({ x: 95, y: -532 }),
  Object.freeze({ x: -215, y: -372 }),
  Object.freeze({ x: 90, y: -285 }),
  Object.freeze({ x: 400, y: -435 }),
  Object.freeze({ x: 90, y: -595 }),
  Object.freeze({ x: -220, y: -435 }),
  Object.freeze({ x: 16, y: -219 }),
  Object.freeze({ x: 326, y: -369 }),
  Object.freeze({ x: 16, y: -529 }),
  Object.freeze({ x: -294, y: -369 }),
  Object.freeze({ x: 32, y: -277 }),
  Object.freeze({ x: 342, y: -427 }),
  Object.freeze({ x: 32, y: -587 }),
  Object.freeze({ x: -278, y: -427 }),
  Object.freeze({ x: 6, y: -285 }),
  Object.freeze({ x: 316, y: -435 }),
]);

/** Native sequences167 table of MonumentSceneData.c (sequences). */
const SEQUENCES_167 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 200, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 0, positionTo: 2, images: 7, lastFrame: 160, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 0, positionTo: 3, images: 7, lastFrame: 160, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 30, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 1, positionTo: 3, images: 7, lastFrame: 25, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 1, images: 7, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 7, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 3, positionTo: 1, images: 7, lastFrame: 25, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 3, positionTo: 2, images: 7, lastFrame: 30, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 1, 2, 3]) }),
]);

/** Native transitions168 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_168 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0)]),
]);

/** Native sequences169 table of MonumentSceneData.c (sequences). */
const SEQUENCES_169 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 4, images: 7, lastFrame: 150, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 4, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 5, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 5, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 12, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions170 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_170 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(1, 0), entry(2, 0), entry(4, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(1, 0), entry(2, 0), entry(3, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(8, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(7, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences171 table of MonumentSceneData.c (sequences). */
const SEQUENCES_171 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 6, images: 7, lastFrame: 160, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 7, images: 13, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 7, lastFrame: 30, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 9, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 9, images: 7, lastFrame: 25, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 8, images: 7, lastFrame: 25, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 8, lastFrame: 50, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 8, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions172 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_172 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(4, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(5, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences173 table of MonumentSceneData.c (sequences). */
const SEQUENCES_173 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 10, images: 7, lastFrame: 140, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 11, images: 7, lastFrame: 140, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 10, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 8, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions174 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_174 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(5, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences175 table of MonumentSceneData.c (sequences). */
const SEQUENCES_175 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 12, images: 7, lastFrame: 140, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 13, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 12, images: 13, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 14, positionTo: 15, images: 13, lastFrame: 25, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 13, lastFrame: 25, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 14, images: 7, lastFrame: 30, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 17, images: 7, lastFrame: 90, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 18, images: 7, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 7, lastFrame: 25, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 8, lastFrame: 50, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 16, images: 7, lastFrame: 10, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 15, images: 7, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions176 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_176 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(14, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(15, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(13, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(13, 0), entry(16, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(14, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(15, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(16, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences177 table of MonumentSceneData.c (sequences). */
const SEQUENCES_177 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 20, images: 7, lastFrame: 200, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 21, images: 7, lastFrame: 80, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 22, images: 7, lastFrame: 80, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions178 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_178 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences179 table of MonumentSceneData.c (sequences). */
const SEQUENCES_179 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 23, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 24, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 25, images: 7, lastFrame: 50, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 23, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 25, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 23, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 24, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions180 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_180 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences181 table of MonumentSceneData.c (sequences). */
const SEQUENCES_181 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 26, images: 7, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 27, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 28, images: 7, lastFrame: 40, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 26, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 28, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 26, images: 7, lastFrame: 40, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 27, images: 7, lastFrame: 30, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions182 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_182 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences183 table of MonumentSceneData.c (sequences). */
const SEQUENCES_183 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 32, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 8, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions184 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_184 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences185 table of MonumentSceneData.c (sequences). */
const SEQUENCES_185 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 20, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 21, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 22, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 25, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 8, lastFrame: 50, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 24, images: 7, lastFrame: 50, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 8, lastFrame: 50, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions186 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_186 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences187 table of MonumentSceneData.c (sequences). */
const SEQUENCES_187 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 55, images: 7, lastFrame: 55, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 55, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 56, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 56, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 57, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 7, lastFrame: 40, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions188 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_188 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences189 table of MonumentSceneData.c (sequences). */
const SEQUENCES_189 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 40, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 41, images: 13, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 41, positionTo: 42, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 44, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions190 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_190 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences191 table of MonumentSceneData.c (sequences). */
const SEQUENCES_191 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 7, lastFrame: 110, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 12, lastFrame: 50, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 7, lastFrame: 110, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 45, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 12, lastFrame: 50, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions192 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_192 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences193 table of MonumentSceneData.c (sequences). */
const SEQUENCES_193 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 7, lastFrame: 110, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 46, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 46, images: 12, lastFrame: 75, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 30, images: 7, lastFrame: 60, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 7, lastFrame: 110, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 47, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 47, images: 12, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions194 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_194 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences195 table of MonumentSceneData.c (sequences). */
const SEQUENCES_195 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 48, images: 7, lastFrame: 35, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 49, images: 7, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 50, images: 7, lastFrame: 40, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 48, images: 7, lastFrame: 60, imageAdd: Object.freeze([5, 5, 5, 5]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 50, images: 7, lastFrame: 40, imageAdd: Object.freeze([4, 4, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 48, images: 7, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 49, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 49, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 50, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions196 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_196 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences197 table of MonumentSceneData.c (sequences). */
const SEQUENCES_197 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 7, lastFrame: 110, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 51, images: 7, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 51, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 29, images: 7, lastFrame: 40, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 52, images: 7, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 52, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions198 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_198 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences199 table of MonumentSceneData.c (sequences). */
const SEQUENCES_199 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 53, images: 7, lastFrame: 30, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 54, images: 7, lastFrame: 40, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 54, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 54, images: 12, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 54, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 54, images: 12, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions200 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_200 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences201 table of MonumentSceneData.c (sequences). */
const SEQUENCES_201 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 59, images: 0, lastFrame: 200, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 59, positionTo: 59, images: 1, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 59, positionTo: 59, images: 2, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions202 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_202 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences203 table of MonumentSceneData.c (sequences). */
const SEQUENCES_203 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 60, images: 0, lastFrame: 180, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 1, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 2, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions204 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_204 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences205 table of MonumentSceneData.c (sequences). */
const SEQUENCES_205 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 61, images: 0, lastFrame: 160, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 1, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 2, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions206 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_206 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences207 table of MonumentSceneData.c (sequences). */
const SEQUENCES_207 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 62, images: 0, lastFrame: 140, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 1, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 2, lastFrame: 25, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions208 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_208 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences209 table of MonumentSceneData.c (sequences). */
const SEQUENCES_209 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 63, images: 0, lastFrame: 140, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 63, images: 1, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 63, images: 2, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions210 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_210 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences211 table of MonumentSceneData.c (sequences). */
const SEQUENCES_211 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 0, lastFrame: 100, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 0, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 64, images: 0, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 64, images: 1, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 64, images: 2, lastFrame: 25, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions212 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_212 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences213 table of MonumentSceneData.c (sequences). */
const SEQUENCES_213 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 65, images: 0, lastFrame: 100, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 1, lastFrame: 25, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 2, lastFrame: 25, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions214 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_214 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native positions215 table of MonumentSceneData.c (positions). */
const POSITIONS_215 = Object.freeze([
  Object.freeze({ x: -118, y: -50 }),
  Object.freeze({ x: -118, y: -50 }),
  Object.freeze({ x: -118, y: -50 }),
  Object.freeze({ x: -118, y: -50 }),
  Object.freeze({ x: -12, y: -15 }),
  Object.freeze({ x: -12, y: -15 }),
  Object.freeze({ x: -12, y: -15 }),
  Object.freeze({ x: -12, y: -15 }),
  Object.freeze({ x: 150, y: -90 }),
  Object.freeze({ x: 150, y: -90 }),
  Object.freeze({ x: 150, y: -90 }),
  Object.freeze({ x: 150, y: -90 }),
  Object.freeze({ x: 67, y: -119 }),
  Object.freeze({ x: 67, y: -119 }),
  Object.freeze({ x: 67, y: -119 }),
  Object.freeze({ x: 67, y: -119 }),
  Object.freeze({ x: 23, y: -150 }),
  Object.freeze({ x: 23, y: -150 }),
  Object.freeze({ x: 23, y: -150 }),
  Object.freeze({ x: 23, y: -150 }),
  Object.freeze({ x: -161, y: -94 }),
  Object.freeze({ x: -161, y: -94 }),
  Object.freeze({ x: -161, y: -94 }),
  Object.freeze({ x: -161, y: -94 }),
  Object.freeze({ x: -95, y: -127 }),
  Object.freeze({ x: -95, y: -127 }),
  Object.freeze({ x: -95, y: -127 }),
  Object.freeze({ x: -95, y: -127 }),
  Object.freeze({ x: -9, y: -175 }),
  Object.freeze({ x: -9, y: -175 }),
  Object.freeze({ x: -9, y: -175 }),
  Object.freeze({ x: -9, y: -175 }),
  Object.freeze({ x: 50, y: -147 }),
  Object.freeze({ x: 50, y: -147 }),
  Object.freeze({ x: 50, y: -147 }),
  Object.freeze({ x: 50, y: -147 }),
  Object.freeze({ x: -55, y: -128 }),
  Object.freeze({ x: -55, y: -128 }),
  Object.freeze({ x: -55, y: -128 }),
  Object.freeze({ x: -55, y: -128 }),
  Object.freeze({ x: 0, y: -149 }),
]);

/** Native sequences216 table of MonumentSceneData.c (sequences). */
const SEQUENCES_216 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 60, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 90, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 3, images: 7, lastFrame: 40, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions217 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_217 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences218 table of MonumentSceneData.c (sequences). */
const SEQUENCES_218 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 5, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 5, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 5, positionTo: 6, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 7, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions219 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_219 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences220 table of MonumentSceneData.c (sequences). */
const SEQUENCES_220 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 9, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 9, positionTo: 9, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 25, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 12, images: 7, lastFrame: 30, imageAdd: Object.freeze([3, 3, 3, 3]), imageAddReverse: Object.freeze([3, 3, 3, 3]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions221 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_221 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences222 table of MonumentSceneData.c (sequences). */
const SEQUENCES_222 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 14, images: 7, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 14, positionTo: 15, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 16, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 7, lastFrame: 20, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([7, 7, 7, 7]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions223 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_223 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(4, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(4, 0), entry(5, 0), entry(7, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(4, 0), entry(5, 0), entry(6, 0)]),
  Object.freeze([entry(7, 0), entry(7, 0), entry(4, 0), entry(5, 0), entry(6, 0)]),
  Object.freeze([entry(8, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences224 table of MonumentSceneData.c (sequences). */
const SEQUENCES_224 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 7, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 20, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 21, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 21, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 21, positionTo: 22, images: 13, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions225 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_225 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences226 table of MonumentSceneData.c (sequences). */
const SEQUENCES_226 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 7, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 23, images: 13, lastFrame: 100, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 24, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions227 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_227 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(3, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences228 table of MonumentSceneData.c (sequences). */
const SEQUENCES_228 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 7, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 25, images: 13, lastFrame: 120, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions229 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_229 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(0, 0), entry(-1, 1), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences230 table of MonumentSceneData.c (sequences). */
const SEQUENCES_230 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 7, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 26, images: 13, lastFrame: 130, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions231 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_231 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(0, 0), entry(-1, 1), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences232 table of MonumentSceneData.c (sequences). */
const SEQUENCES_232 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 7, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 27, images: 13, lastFrame: 100, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 28, images: 7, lastFrame: 30, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 45, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions233 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_233 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(6, 0), entry(-1, 1), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(-1, 1), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences234 table of MonumentSceneData.c (sequences). */
const SEQUENCES_234 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 29, images: 0, lastFrame: 50, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 29, positionTo: 29, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 29, positionTo: 29, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions235 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_235 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences236 table of MonumentSceneData.c (sequences). */
const SEQUENCES_236 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 14, images: 0, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 14, positionTo: 15, images: 0, lastFrame: 40, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 30, images: 0, lastFrame: 20, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 6, lastFrame: 50, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions237 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_237 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences238 table of MonumentSceneData.c (sequences). */
const SEQUENCES_238 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 0, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 32, images: 6, lastFrame: 60, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 0, lastFrame: 30, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 2, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 1, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 2, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 1, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
]);

/** Native transitions239 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_239 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 0), entry(7, 0), entry(4, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(6, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(6, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(7, 0), entry(4, 0), entry(5, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(8, 0), entry(3, 0), entry(6, 0), entry(7, 0), entry(8, 0)]),
]);

/** Native sequences240 table of MonumentSceneData.c (sequences). */
const SEQUENCES_240 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 0, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 34, images: 6, lastFrame: 110, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 34, positionTo: 35, images: 0, lastFrame: 30, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 1, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 2, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 1, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 2, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 1, lastFrame: 50, imageAdd: Object.freeze([2, 2, 2, 2]), imageAddReverse: Object.freeze([2, 2, 2, 2]) }),
]);

/** Native transitions241 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_241 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(5, 0), entry(7, 0), entry(4, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(6, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(6, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(7, 0), entry(4, 0), entry(5, 0), entry(7, 0), entry(8, 0)]),
  Object.freeze([entry(8, 0), entry(3, 0), entry(6, 0), entry(7, 0), entry(8, 0)]),
]);

/** Native sequences242 table of MonumentSceneData.c (sequences). */
const SEQUENCES_242 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 0, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 25, images: 6, lastFrame: 110, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 25, positionTo: 36, images: 0, lastFrame: 20, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 2, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 1, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([6, 6, 6, 6]) }),
]);

/** Native transitions243 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_243 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences244 table of MonumentSceneData.c (sequences). */
const SEQUENCES_244 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 18, images: 0, lastFrame: 10, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 19, positionTo: 37, images: 6, lastFrame: 100, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 37, positionTo: 37, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 38, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 39, images: 6, lastFrame: 50, imageAdd: Object.freeze([1, 1, 1, 1]), imageAddReverse: Object.freeze([1, 1, 1, 1]) }),
  Object.freeze({ positionFrom: 39, positionTo: 39, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 40, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 2, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions245 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_245 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native positions246 table of MonumentSceneData.c (positions). */
const POSITIONS_246 = Object.freeze([
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 23, y: 32 }),
  Object.freeze({ x: 50, y: 11 }),
  Object.freeze({ x: 98, y: 23 }),
  Object.freeze({ x: 70, y: 48 }),
  Object.freeze({ x: 50, y: 21 }),
  Object.freeze({ x: 66, y: 13 }),
  Object.freeze({ x: 81, y: 34 }),
  Object.freeze({ x: 44, y: 36 }),
  Object.freeze({ x: 10, y: 30 }),
  Object.freeze({ x: 58, y: 8 }),
  Object.freeze({ x: 93, y: 24 }),
  Object.freeze({ x: 79, y: 45 }),
  Object.freeze({ x: 42, y: 14 }),
  Object.freeze({ x: 81, y: 16 }),
  Object.freeze({ x: 68, y: 34 }),
  Object.freeze({ x: 45, y: 29 }),
  Object.freeze({ x: 100, y: 63 }),
  Object.freeze({ x: 20, y: 34 }),
  Object.freeze({ x: 81, y: -1 }),
  Object.freeze({ x: 160, y: 25 }),
  Object.freeze({ x: 38, y: 30 }),
  Object.freeze({ x: 77, y: 6 }),
  Object.freeze({ x: 131, y: 24 }),
  Object.freeze({ x: 111, y: 50 }),
  Object.freeze({ x: 104, y: 56 }),
  Object.freeze({ x: 11, y: 29 }),
  Object.freeze({ x: 92, y: -4 }),
  Object.freeze({ x: 145, y: 23 }),
  Object.freeze({ x: 53, y: 31 }),
  Object.freeze({ x: 65, y: 1 }),
  Object.freeze({ x: 129, y: 12 }),
  Object.freeze({ x: 111, y: 43 }),
  Object.freeze({ x: 129, y: 48 }),
  Object.freeze({ x: 34, y: 33 }),
  Object.freeze({ x: 129, y: 48 }),
  Object.freeze({ x: 129, y: 48 }),
  Object.freeze({ x: 88, y: 58 }),
  Object.freeze({ x: 89, y: 60 }),
  Object.freeze({ x: 88, y: 58 }),
  Object.freeze({ x: 88, y: 58 }),
  Object.freeze({ x: 31, y: 32 }),
  Object.freeze({ x: 141, y: 37 }),
  Object.freeze({ x: 31, y: 32 }),
  Object.freeze({ x: 31, y: 32 }),
  Object.freeze({ x: 90, y: 62 }),
  Object.freeze({ x: 90, y: 62 }),
  Object.freeze({ x: 90, y: 62 }),
  Object.freeze({ x: 90, y: 62 }),
  Object.freeze({ x: 166, y: 29 }),
  Object.freeze({ x: 10, y: 28 }),
  Object.freeze({ x: 166, y: 29 }),
  Object.freeze({ x: 166, y: 29 }),
  Object.freeze({ x: 139, y: 15 }),
  Object.freeze({ x: 39, y: 17 }),
  Object.freeze({ x: 139, y: 15 }),
  Object.freeze({ x: 139, y: 15 }),
  Object.freeze({ x: 55, y: 48 }),
  Object.freeze({ x: 49, y: 13 }),
  Object.freeze({ x: 126, y: 12 }),
  Object.freeze({ x: 132, y: 46 }),
  Object.freeze({ x: 115, y: 12 }),
  Object.freeze({ x: 157, y: 34 }),
  Object.freeze({ x: 21, y: 35 }),
  Object.freeze({ x: 71, y: 6 }),
  Object.freeze({ x: 79, y: 24 }),
  Object.freeze({ x: 137, y: 24 }),
  Object.freeze({ x: 43, y: 22 }),
  Object.freeze({ x: 105, y: 16 }),
  Object.freeze({ x: 66, y: 8 }),
  Object.freeze({ x: 131, y: 11 }),
  Object.freeze({ x: 51, y: 15 }),
  Object.freeze({ x: 119, y: 8 }),
  Object.freeze({ x: 37, y: 16 }),
  Object.freeze({ x: 83, y: 3 }),
  Object.freeze({ x: 85, y: 5 }),
  Object.freeze({ x: 145, y: 19 }),
  Object.freeze({ x: 85, y: -9 }),
  Object.freeze({ x: 161, y: 28 }),
  Object.freeze({ x: 17, y: 29 }),
  Object.freeze({ x: 93, y: 6 }),
  Object.freeze({ x: 55, y: 51 }),
  Object.freeze({ x: 56, y: 6 }),
  Object.freeze({ x: 126, y: 5 }),
  Object.freeze({ x: 126, y: 45 }),
  Object.freeze({ x: 90, y: 19 }),
  Object.freeze({ x: 92, y: 22 }),
  Object.freeze({ x: 77, y: 14 }),
  Object.freeze({ x: 59, y: 28 }),
  Object.freeze({ x: 133, y: 42 }),
  Object.freeze({ x: 133, y: 38 }),
  Object.freeze({ x: 40, y: 34 }),
  Object.freeze({ x: 100, y: 8 }),
  Object.freeze({ x: 11, y: 29 }),
  Object.freeze({ x: 85, y: -11 }),
  Object.freeze({ x: 89, y: -17 }),
  Object.freeze({ x: 162, y: 22 }),
  Object.freeze({ x: 44, y: 19 }),
  Object.freeze({ x: 99, y: -10 }),
  Object.freeze({ x: 70, y: -9 }),
]);

/** Native sequences247 table of MonumentSceneData.c (sequences). */
const SEQUENCES_247 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 7, lastFrame: 20, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions248 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_248 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences249 table of MonumentSceneData.c (sequences). */
const SEQUENCES_249 = Object.freeze([
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 15, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 16, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 3, images: 15, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 3, images: 16, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
]);

/** Native transitions250 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_250 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(2, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
]);

/** Native sequences251 table of MonumentSceneData.c (sequences). */
const SEQUENCES_251 = Object.freeze([
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 3, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 4, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 15, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 3, positionTo: 4, images: 16, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 3, images: 15, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 4, positionTo: 3, images: 16, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
]);

/** Native transitions252 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_252 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(2, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
]);

/** Native sequences253 table of MonumentSceneData.c (sequences). */
const SEQUENCES_253 = Object.freeze([
  Object.freeze({ positionFrom: 5, positionTo: 6, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 2, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 2, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 6, positionTo: 6, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 2, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions254 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_254 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences255 table of MonumentSceneData.c (sequences). */
const SEQUENCES_255 = Object.freeze([
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 15, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 16, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 15, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 16, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
]);

/** Native transitions256 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_256 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(2, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
]);

/** Native sequences257 table of MonumentSceneData.c (sequences). */
const SEQUENCES_257 = Object.freeze([
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 7, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 15, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 7, positionTo: 8, images: 16, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 15, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
  Object.freeze({ positionFrom: 8, positionTo: 7, images: 16, lastFrame: 120, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([6, 0, 2, 4]) }),
]);

/** Native transitions258 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_258 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(2, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(6, 0), entry(7, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(4, 0), entry(5, 0)]),
]);

/** Native sequences259 table of MonumentSceneData.c (sequences). */
const SEQUENCES_259 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 2, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 12, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 8, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 12, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions260 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_260 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences261 table of MonumentSceneData.c (sequences). */
const SEQUENCES_261 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 15, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 16, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 14, lastFrame: 30, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions262 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_262 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences263 table of MonumentSceneData.c (sequences). */
const SEQUENCES_263 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 15, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 16, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 14, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions264 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_264 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences265 table of MonumentSceneData.c (sequences). */
const SEQUENCES_265 = Object.freeze([
  Object.freeze({ positionFrom: 15, positionTo: 16, images: 7, lastFrame: 60, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 16, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 17, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 17, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 16, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 17, positionTo: 16, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions266 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_266 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences267 table of MonumentSceneData.c (sequences). */
const SEQUENCES_267 = Object.freeze([
  Object.freeze({ positionFrom: 15, positionTo: 18, images: 14, lastFrame: 40, imageAdd: Object.freeze([7, 2, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 18, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 18, positionTo: 19, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 18, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 18, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions268 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_268 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences269 table of MonumentSceneData.c (sequences). */
const SEQUENCES_269 = Object.freeze([
  Object.freeze({ positionFrom: 15, positionTo: 20, images: 14, lastFrame: 60, imageAdd: Object.freeze([7, 2, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 20, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 19, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 19, images: 15, lastFrame: 75, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 19, images: 16, lastFrame: 75, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 20, images: 15, lastFrame: 75, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 19, positionTo: 20, images: 16, lastFrame: 75, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions270 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_270 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences271 table of MonumentSceneData.c (sequences). */
const SEQUENCES_271 = Object.freeze([
  Object.freeze({ positionFrom: 21, positionTo: 22, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 22, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 23, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 23, images: 8, lastFrame: 60, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 22, positionTo: 23, images: 12, lastFrame: 60, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 22, images: 8, lastFrame: 60, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 23, positionTo: 22, images: 12, lastFrame: 60, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions272 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_272 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences273 table of MonumentSceneData.c (sequences). */
const SEQUENCES_273 = Object.freeze([
  Object.freeze({ positionFrom: 21, positionTo: 24, images: 14, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 24, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 25, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 25, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 24, positionTo: 25, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 24, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 25, positionTo: 24, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions274 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_274 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences275 table of MonumentSceneData.c (sequences). */
const SEQUENCES_275 = Object.freeze([
  Object.freeze({ positionFrom: 21, positionTo: 26, images: 14, lastFrame: 40, imageAdd: Object.freeze([0, 1, 5, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 27, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 27, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 27, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 26, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 27, positionTo: 26, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions276 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_276 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences277 table of MonumentSceneData.c (sequences). */
const SEQUENCES_277 = Object.freeze([
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions278 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_278 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences279 table of MonumentSceneData.c (sequences). */
const SEQUENCES_279 = Object.freeze([
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions280 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_280 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences281 table of MonumentSceneData.c (sequences). */
const SEQUENCES_281 = Object.freeze([
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 28, positionTo: 28, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions282 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_282 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences283 table of MonumentSceneData.c (sequences). */
const SEQUENCES_283 = Object.freeze([
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 30, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 30, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions284 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_284 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences285 table of MonumentSceneData.c (sequences). */
const SEQUENCES_285 = Object.freeze([
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions286 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_286 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences287 table of MonumentSceneData.c (sequences). */
const SEQUENCES_287 = Object.freeze([
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions288 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_288 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences289 table of MonumentSceneData.c (sequences). */
const SEQUENCES_289 = Object.freeze([
  Object.freeze({ positionFrom: 34, positionTo: 35, images: 7, lastFrame: 30, imageAdd: Object.freeze([1, 2, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 35, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 36, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 36, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 35, positionTo: 36, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 35, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 36, positionTo: 35, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions290 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_290 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences291 table of MonumentSceneData.c (sequences). */
const SEQUENCES_291 = Object.freeze([
  Object.freeze({ positionFrom: 34, positionTo: 37, images: 14, lastFrame: 30, imageAdd: Object.freeze([0, 4, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 37, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 37, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 38, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 38, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 37, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 37, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions292 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_292 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences293 table of MonumentSceneData.c (sequences). */
const SEQUENCES_293 = Object.freeze([
  Object.freeze({ positionFrom: 34, positionTo: 37, images: 14, lastFrame: 30, imageAdd: Object.freeze([0, 4, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 37, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 37, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 38, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 37, positionTo: 38, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 37, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 37, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions294 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_294 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences295 table of MonumentSceneData.c (sequences). */
const SEQUENCES_295 = Object.freeze([
  Object.freeze({ positionFrom: 54, positionTo: 55, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 55, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 55, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 56, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 56, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 56, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 56, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 55, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 56, positionTo: 55, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions296 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_296 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences297 table of MonumentSceneData.c (sequences). */
const SEQUENCES_297 = Object.freeze([
  Object.freeze({ positionFrom: 54, positionTo: 57, images: 14, lastFrame: 30, imageAdd: Object.freeze([6, 4, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 57, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 57, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions298 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_298 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences299 table of MonumentSceneData.c (sequences). */
const SEQUENCES_299 = Object.freeze([
  Object.freeze({ positionFrom: 54, positionTo: 57, images: 14, lastFrame: 30, imageAdd: Object.freeze([6, 4, 2, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 58, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 58, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 57, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 58, positionTo: 57, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions300 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_300 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences301 table of MonumentSceneData.c (sequences). */
const SEQUENCES_301 = Object.freeze([
  Object.freeze({ positionFrom: 49, positionTo: 50, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 2, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 50, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 50, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 51, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 51, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 51, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 50, positionTo: 51, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 50, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 50, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions302 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_302 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences303 table of MonumentSceneData.c (sequences). */
const SEQUENCES_303 = Object.freeze([
  Object.freeze({ positionFrom: 49, positionTo: 52, images: 14, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 52, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 52, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 53, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 53, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 52, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 52, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions304 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_304 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences305 table of MonumentSceneData.c (sequences). */
const SEQUENCES_305 = Object.freeze([
  Object.freeze({ positionFrom: 49, positionTo: 52, images: 14, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 52, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 52, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 53, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 53, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 53, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 52, images: 15, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 52, images: 16, lastFrame: 70, imageAdd: Object.freeze([6, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions306 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_306 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences307 table of MonumentSceneData.c (sequences). */
const SEQUENCES_307 = Object.freeze([
  Object.freeze({ positionFrom: 39, positionTo: 40, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 2, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 40, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 41, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 41, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 41, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 41, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 40, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 41, positionTo: 40, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions308 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_308 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences309 table of MonumentSceneData.c (sequences). */
const SEQUENCES_309 = Object.freeze([
  Object.freeze({ positionFrom: 39, positionTo: 42, images: 14, lastFrame: 40, imageAdd: Object.freeze([0, 0, 2, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 42, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 42, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions310 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_310 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences311 table of MonumentSceneData.c (sequences). */
const SEQUENCES_311 = Object.freeze([
  Object.freeze({ positionFrom: 39, positionTo: 42, images: 14, lastFrame: 40, imageAdd: Object.freeze([0, 0, 2, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 42, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 43, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 42, positionTo: 43, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 42, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 43, positionTo: 42, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions312 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_312 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences313 table of MonumentSceneData.c (sequences). */
const SEQUENCES_313 = Object.freeze([
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 7, lastFrame: 40, imageAdd: Object.freeze([1, 5, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 46, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 46, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 46, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 46, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 45, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 45, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 6, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions314 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_314 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences315 table of MonumentSceneData.c (sequences). */
const SEQUENCES_315 = Object.freeze([
  Object.freeze({ positionFrom: 44, positionTo: 47, images: 14, lastFrame: 40, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 47, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 47, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 48, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 48, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 47, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 47, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions316 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_316 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences317 table of MonumentSceneData.c (sequences). */
const SEQUENCES_317 = Object.freeze([
  Object.freeze({ positionFrom: 44, positionTo: 47, images: 14, lastFrame: 40, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 47, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 47, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 48, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 48, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 47, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 47, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions318 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_318 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences319 table of MonumentSceneData.c (sequences). */
const SEQUENCES_319 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 2, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 12, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 8, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 12, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions320 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_320 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences321 table of MonumentSceneData.c (sequences). */
const SEQUENCES_321 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 15, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 16, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 14, lastFrame: 30, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions322 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_322 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences323 table of MonumentSceneData.c (sequences). */
const SEQUENCES_323 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 15, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 16, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 14, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions324 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_324 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences325 table of MonumentSceneData.c (sequences). */
const SEQUENCES_325 = Object.freeze([
  Object.freeze({ positionFrom: 9, positionTo: 10, images: 7, lastFrame: 20, imageAdd: Object.freeze([4, 2, 4, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 8, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 10, images: 12, lastFrame: 100, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 11, images: 7, lastFrame: 20, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 8, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 11, positionTo: 11, images: 12, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions326 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_326 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences327 table of MonumentSceneData.c (sequences). */
const SEQUENCES_327 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 15, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 16, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 14, lastFrame: 30, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions328 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_328 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences329 table of MonumentSceneData.c (sequences). */
const SEQUENCES_329 = Object.freeze([
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 15, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 12, images: 16, lastFrame: 50, imageAdd: Object.freeze([7, 7, 7, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 12, positionTo: 13, images: 14, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 13, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 14, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 15, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 13, images: 16, lastFrame: 80, imageAdd: Object.freeze([0, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions330 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_330 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences331 table of MonumentSceneData.c (sequences). */
const SEQUENCES_331 = Object.freeze([
  Object.freeze({ positionFrom: 29, positionTo: 30, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 30, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 31, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 30, positionTo: 31, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 30, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 31, positionTo: 30, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions332 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_332 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences333 table of MonumentSceneData.c (sequences). */
const SEQUENCES_333 = Object.freeze([
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions334 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_334 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences335 table of MonumentSceneData.c (sequences). */
const SEQUENCES_335 = Object.freeze([
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 33, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions336 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_336 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences337 table of MonumentSceneData.c (sequences). */
const SEQUENCES_337 = Object.freeze([
  Object.freeze({ positionFrom: 59, positionTo: 60, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions338 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_338 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences339 table of MonumentSceneData.c (sequences). */
const SEQUENCES_339 = Object.freeze([
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 62, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 62, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 61, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 61, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions340 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_340 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences341 table of MonumentSceneData.c (sequences). */
const SEQUENCES_341 = Object.freeze([
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 61, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 62, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 62, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 62, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 61, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 62, positionTo: 61, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions342 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_342 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences343 table of MonumentSceneData.c (sequences). */
const SEQUENCES_343 = Object.freeze([
  Object.freeze({ positionFrom: 68, positionTo: 68, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 68, positionTo: 68, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions344 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_344 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences345 table of MonumentSceneData.c (sequences). */
const SEQUENCES_345 = Object.freeze([
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 70, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 70, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 70, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 70, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 69, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 69, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions346 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_346 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences347 table of MonumentSceneData.c (sequences). */
const SEQUENCES_347 = Object.freeze([
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 70, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 70, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 70, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 70, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 69, images: 15, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 69, images: 16, lastFrame: 70, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions348 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_348 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences349 table of MonumentSceneData.c (sequences). */
const SEQUENCES_349 = Object.freeze([
  Object.freeze({ positionFrom: 71, positionTo: 72, images: 7, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 72, positionTo: 72, images: 8, lastFrame: 75, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 72, positionTo: 72, images: 12, lastFrame: 75, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions350 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_350 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences351 table of MonumentSceneData.c (sequences). */
const SEQUENCES_351 = Object.freeze([
  Object.freeze({ positionFrom: 73, positionTo: 73, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 73, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 74, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 74, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 74, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 74, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 73, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 73, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions352 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_352 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences353 table of MonumentSceneData.c (sequences). */
const SEQUENCES_353 = Object.freeze([
  Object.freeze({ positionFrom: 73, positionTo: 73, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 73, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 74, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 74, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 74, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 73, positionTo: 74, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 73, images: 15, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 74, positionTo: 73, images: 16, lastFrame: 90, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions354 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_354 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences355 table of MonumentSceneData.c (sequences). */
const SEQUENCES_355 = Object.freeze([
  Object.freeze({ positionFrom: 63, positionTo: 64, images: 7, lastFrame: 100, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 64, images: 8, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 64, images: 12, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 8, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 65, images: 12, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 65, images: 8, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 64, positionTo: 65, images: 12, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 64, images: 8, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 65, positionTo: 64, images: 12, lastFrame: 75, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions356 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_356 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences357 table of MonumentSceneData.c (sequences). */
const SEQUENCES_357 = Object.freeze([
  Object.freeze({ positionFrom: 66, positionTo: 66, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 66, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 67, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 67, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 67, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 67, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 66, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 66, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions358 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_358 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences359 table of MonumentSceneData.c (sequences). */
const SEQUENCES_359 = Object.freeze([
  Object.freeze({ positionFrom: 66, positionTo: 66, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 66, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 67, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 67, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 67, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 66, positionTo: 67, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 66, images: 15, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 67, positionTo: 66, images: 16, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions360 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_360 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences361 table of MonumentSceneData.c (sequences). */
const SEQUENCES_361 = Object.freeze([
  Object.freeze({ positionFrom: 99, positionTo: 99, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 99, positionTo: 99, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 99, positionTo: 100, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 99, positionTo: 100, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 99, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 99, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 6, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions362 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_362 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences363 table of MonumentSceneData.c (sequences). */
const SEQUENCES_363 = Object.freeze([
  Object.freeze({ positionFrom: 101, positionTo: 101, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 101, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 102, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 102, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 102, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 102, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 101, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 101, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions364 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_364 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences365 table of MonumentSceneData.c (sequences). */
const SEQUENCES_365 = Object.freeze([
  Object.freeze({ positionFrom: 101, positionTo: 101, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 101, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 102, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 102, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 102, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 102, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 101, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 101, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions366 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_366 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences367 table of MonumentSceneData.c (sequences). */
const SEQUENCES_367 = Object.freeze([
  Object.freeze({ positionFrom: 91, positionTo: 91, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 91, positionTo: 91, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 92, positionTo: 92, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 92, positionTo: 92, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 91, positionTo: 92, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 91, positionTo: 92, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 92, positionTo: 91, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 92, positionTo: 91, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 0, 6, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions368 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_368 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences369 table of MonumentSceneData.c (sequences). */
const SEQUENCES_369 = Object.freeze([
  Object.freeze({ positionFrom: 93, positionTo: 93, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 93, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 94, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 94, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 94, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 94, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 93, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 93, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions370 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_370 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences371 table of MonumentSceneData.c (sequences). */
const SEQUENCES_371 = Object.freeze([
  Object.freeze({ positionFrom: 93, positionTo: 93, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 93, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 94, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 94, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 94, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 93, positionTo: 94, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 93, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 93, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions372 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_372 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences373 table of MonumentSceneData.c (sequences). */
const SEQUENCES_373 = Object.freeze([
  Object.freeze({ positionFrom: 95, positionTo: 95, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 95, positionTo: 95, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 96, positionTo: 96, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 96, positionTo: 96, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 95, positionTo: 96, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 95, positionTo: 96, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 96, positionTo: 95, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 96, positionTo: 95, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions374 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_374 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences375 table of MonumentSceneData.c (sequences). */
const SEQUENCES_375 = Object.freeze([
  Object.freeze({ positionFrom: 97, positionTo: 97, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 97, positionTo: 97, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 98, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 98, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 97, positionTo: 98, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 97, positionTo: 98, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 97, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 97, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions376 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_376 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences377 table of MonumentSceneData.c (sequences). */
const SEQUENCES_377 = Object.freeze([
  Object.freeze({ positionFrom: 97, positionTo: 97, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 97, positionTo: 97, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 98, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 98, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 97, positionTo: 98, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 97, positionTo: 98, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 97, images: 15, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 98, positionTo: 97, images: 16, lastFrame: 50, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions378 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_378 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences379 table of MonumentSceneData.c (sequences). */
const SEQUENCES_379 = Object.freeze([
  Object.freeze({ positionFrom: 75, positionTo: 76, images: 7, lastFrame: 30, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 76, images: 8, lastFrame: 50, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 76, positionTo: 76, images: 12, lastFrame: 50, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions380 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_380 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences381 table of MonumentSceneData.c (sequences). */
const SEQUENCES_381 = Object.freeze([
  Object.freeze({ positionFrom: 77, positionTo: 77, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 77, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 78, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 78, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 77, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 77, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions382 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_382 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences383 table of MonumentSceneData.c (sequences). */
const SEQUENCES_383 = Object.freeze([
  Object.freeze({ positionFrom: 77, positionTo: 77, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 77, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 78, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 78, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 77, positionTo: 78, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 77, images: 15, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 78, positionTo: 77, images: 16, lastFrame: 50, imageAdd: Object.freeze([6, 6, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions384 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_384 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences385 table of MonumentSceneData.c (sequences). */
const SEQUENCES_385 = Object.freeze([
  Object.freeze({ positionFrom: 79, positionTo: 80, images: 7, lastFrame: 40, imageAdd: Object.freeze([2, 4, 2, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 80, positionTo: 81, images: 7, lastFrame: 50, imageAdd: Object.freeze([0, 2, 4, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 81, positionTo: 82, images: 7, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 82, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 82, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 83, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 83, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 83, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 83, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 82, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 82, images: 12, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions386 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_386 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences387 table of MonumentSceneData.c (sequences). */
const SEQUENCES_387 = Object.freeze([
  Object.freeze({ positionFrom: 84, positionTo: 84, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 84, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 85, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 85, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 84, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 84, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions388 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_388 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences389 table of MonumentSceneData.c (sequences). */
const SEQUENCES_389 = Object.freeze([
  Object.freeze({ positionFrom: 84, positionTo: 84, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 84, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 85, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 85, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 84, images: 15, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 84, images: 16, lastFrame: 100, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions390 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_390 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences391 table of MonumentSceneData.c (sequences). */
const SEQUENCES_391 = Object.freeze([
  Object.freeze({ positionFrom: 86, positionTo: 87, images: 7, lastFrame: 40, imageAdd: Object.freeze([0, 2, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 12, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 12, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 12, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 87, images: 8, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 87, images: 12, lastFrame: 80, imageAdd: Object.freeze([0, 0, 0, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions392 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_392 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences393 table of MonumentSceneData.c (sequences). */
const SEQUENCES_393 = Object.freeze([
  Object.freeze({ positionFrom: 89, positionTo: 89, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 89, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 90, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 90, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 90, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 90, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 89, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 89, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions394 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_394 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences395 table of MonumentSceneData.c (sequences). */
const SEQUENCES_395 = Object.freeze([
  Object.freeze({ positionFrom: 89, positionTo: 89, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 89, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 90, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 90, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 90, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 90, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 89, images: 15, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 89, images: 16, lastFrame: 60, imageAdd: Object.freeze([6, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions396 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_396 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native positions397 table of MonumentSceneData.c (positions). */
const POSITIONS_397 = Object.freeze([
  Object.freeze({ x: 512, y: -30 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -328, y: -42 }),
  Object.freeze({ x: 272, y: -7 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -402, y: -163 }),
  Object.freeze({ x: 272, y: -68 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -402, y: -224 }),
  Object.freeze({ x: 232, y: -48 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -442, y: -244 }),
  Object.freeze({ x: 312, y: -88 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -362, y: -204 }),
  Object.freeze({ x: 192, y: -98 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -322, y: -254 }),
  Object.freeze({ x: 152, y: -78 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -362, y: -274 }),
  Object.freeze({ x: 232, y: -118 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -282, y: -234 }),
  Object.freeze({ x: 272, y: -132 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -402, y: -288 }),
  Object.freeze({ x: 232, y: -112 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -442, y: -308 }),
  Object.freeze({ x: 312, y: -152 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -362, y: -268 }),
  Object.freeze({ x: 192, y: -162 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -322, y: -318 }),
  Object.freeze({ x: 152, y: -142 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -362, y: -338 }),
  Object.freeze({ x: 232, y: -182 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -282, y: -298 }),
  Object.freeze({ x: 259, y: -177 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -389, y: -333 }),
  Object.freeze({ x: 219, y: -157 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -429, y: -353 }),
  Object.freeze({ x: 299, y: -197 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -349, y: -313 }),
  Object.freeze({ x: 179, y: -207 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -309, y: -363 }),
  Object.freeze({ x: 139, y: -187 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -349, y: -383 }),
  Object.freeze({ x: 219, y: -227 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -269, y: -343 }),
  Object.freeze({ x: 249, y: -237 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -379, y: -393 }),
  Object.freeze({ x: 209, y: -217 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -419, y: -413 }),
  Object.freeze({ x: 289, y: -257 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -339, y: -373 }),
  Object.freeze({ x: 169, y: -267 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -299, y: -423 }),
  Object.freeze({ x: 129, y: -247 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -339, y: -443 }),
  Object.freeze({ x: 209, y: -287 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -259, y: -403 }),
  Object.freeze({ x: 239, y: -287 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -369, y: -443 }),
  Object.freeze({ x: 199, y: -267 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -409, y: -463 }),
  Object.freeze({ x: 279, y: -307 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -329, y: -423 }),
  Object.freeze({ x: 159, y: -317 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -289, y: -473 }),
  Object.freeze({ x: 119, y: -297 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -329, y: -493 }),
  Object.freeze({ x: 199, y: -337 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: 0, y: 0 }),
  Object.freeze({ x: -249, y: -453 }),
  Object.freeze({ x: 229, y: -347 }),
  Object.freeze({ x: 0, y: 0 }),
]);

/** Native sequences398 table of MonumentSceneData.c (sequences). */
const SEQUENCES_398 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 0, lastFrame: 60, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions399 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_399 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences400 table of MonumentSceneData.c (sequences). */
const SEQUENCES_400 = Object.freeze([
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions401 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_401 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences402 table of MonumentSceneData.c (sequences). */
const SEQUENCES_402 = Object.freeze([
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 14, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions403 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_403 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences404 table of MonumentSceneData.c (sequences). */
const SEQUENCES_404 = Object.freeze([
  Object.freeze({ positionFrom: 14, positionTo: 20, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 26, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions405 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_405 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences406 table of MonumentSceneData.c (sequences). */
const SEQUENCES_406 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 0, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions407 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_407 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences408 table of MonumentSceneData.c (sequences). */
const SEQUENCES_408 = Object.freeze([
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions409 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_409 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences410 table of MonumentSceneData.c (sequences). */
const SEQUENCES_410 = Object.freeze([
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions411 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_411 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences412 table of MonumentSceneData.c (sequences). */
const SEQUENCES_412 = Object.freeze([
  Object.freeze({ positionFrom: 57, positionTo: 63, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 69, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions413 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_413 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences414 table of MonumentSceneData.c (sequences). */
const SEQUENCES_414 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 0, lastFrame: 60, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions415 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_415 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences416 table of MonumentSceneData.c (sequences). */
const SEQUENCES_416 = Object.freeze([
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions417 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_417 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences418 table of MonumentSceneData.c (sequences). */
const SEQUENCES_418 = Object.freeze([
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 100, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions419 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_419 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences420 table of MonumentSceneData.c (sequences). */
const SEQUENCES_420 = Object.freeze([
  Object.freeze({ positionFrom: 100, positionTo: 106, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 112, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 112, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 112, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions421 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_421 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences422 table of MonumentSceneData.c (sequences). */
const SEQUENCES_422 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 14, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 20, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 26, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 32, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 38, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 38, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 38, positionTo: 39, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 39, positionTo: 40, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 40, positionTo: 38, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions423 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_423 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences424 table of MonumentSceneData.c (sequences). */
const SEQUENCES_424 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 63, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 69, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 75, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 75, positionTo: 81, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 81, positionTo: 81, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 81, positionTo: 82, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 82, positionTo: 83, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 83, positionTo: 81, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions425 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_425 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences426 table of MonumentSceneData.c (sequences). */
const SEQUENCES_426 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 63, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 69, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 75, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 75, positionTo: 84, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 84, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 84, positionTo: 85, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 85, positionTo: 84, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions427 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_427 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences428 table of MonumentSceneData.c (sequences). */
const SEQUENCES_428 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 100, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 106, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 112, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 118, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 118, positionTo: 124, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 124, positionTo: 124, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 124, positionTo: 125, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 125, positionTo: 126, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 126, positionTo: 124, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions429 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_429 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(12, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(12, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences430 table of MonumentSceneData.c (sequences). */
const SEQUENCES_430 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 0, lastFrame: 60, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 14, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 20, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 26, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 26, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions431 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_431 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences432 table of MonumentSceneData.c (sequences). */
const SEQUENCES_432 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 14, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 20, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 20, positionTo: 26, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 26, positionTo: 32, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 32, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 32, positionTo: 34, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 34, positionTo: 33, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 33, positionTo: 32, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions433 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_433 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(11, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(11, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences434 table of MonumentSceneData.c (sequences). */
const SEQUENCES_434 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 0, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 63, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 69, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions435 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_435 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences436 table of MonumentSceneData.c (sequences). */
const SEQUENCES_436 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 63, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 63, positionTo: 69, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 69, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 69, positionTo: 70, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 70, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 70, positionTo: 69, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions437 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_437 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences438 table of MonumentSceneData.c (sequences). */
const SEQUENCES_438 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 0, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 57, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions439 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_439 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences440 table of MonumentSceneData.c (sequences). */
const SEQUENCES_440 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 57, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 57, positionTo: 60, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 60, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 60, positionTo: 61, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 61, positionTo: 60, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions441 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_441 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences442 table of MonumentSceneData.c (sequences). */
const SEQUENCES_442 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 0, lastFrame: 60, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 100, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 106, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 112, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 112, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 112, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions443 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_443 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences444 table of MonumentSceneData.c (sequences). */
const SEQUENCES_444 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 100, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 106, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 106, positionTo: 112, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 112, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 112, positionTo: 114, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 114, positionTo: 113, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 113, positionTo: 112, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions445 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_445 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(9, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(9, 0), entry(10, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(10, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences446 table of MonumentSceneData.c (sequences). */
const SEQUENCES_446 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 0, lastFrame: 60, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 14, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions447 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_447 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences448 table of MonumentSceneData.c (sequences). */
const SEQUENCES_448 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 14, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 14, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 14, positionTo: 16, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 16, positionTo: 15, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 15, positionTo: 14, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions449 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_449 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences450 table of MonumentSceneData.c (sequences). */
const SEQUENCES_450 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([0, 6, 0, 6]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 51, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 53, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 53, positionTo: 52, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 52, positionTo: 51, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions451 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_451 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences452 table of MonumentSceneData.c (sequences). */
const SEQUENCES_452 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 0, lastFrame: 60, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 100, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions453 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_453 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences454 table of MonumentSceneData.c (sequences). */
const SEQUENCES_454 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 100, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 100, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 100, positionTo: 102, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 102, positionTo: 101, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 101, positionTo: 100, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions455 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_455 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(8, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(8, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences456 table of MonumentSceneData.c (sequences). */
const SEQUENCES_456 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 8, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 8, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 8, positionTo: 10, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 10, positionTo: 13, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 13, positionTo: 8, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions457 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_457 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences458 table of MonumentSceneData.c (sequences). */
const SEQUENCES_458 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 51, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 51, positionTo: 54, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 54, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 54, positionTo: 55, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 55, positionTo: 54, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions459 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_459 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences460 table of MonumentSceneData.c (sequences). */
const SEQUENCES_460 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 94, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 94, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 94, positionTo: 96, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 96, positionTo: 95, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 95, positionTo: 94, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions461 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_461 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(7, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(7, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences462 table of MonumentSceneData.c (sequences). */
const SEQUENCES_462 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 0, lastFrame: 60, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions463 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_463 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences464 table of MonumentSceneData.c (sequences). */
const SEQUENCES_464 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 2, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 2, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 2, positionTo: 4, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 4, positionTo: 3, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 3, positionTo: 2, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions465 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_465 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences466 table of MonumentSceneData.c (sequences). */
const SEQUENCES_466 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 0, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions467 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_467 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences468 table of MonumentSceneData.c (sequences). */
const SEQUENCES_468 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 45, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 47, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 47, positionTo: 46, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 45, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions469 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_469 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences470 table of MonumentSceneData.c (sequences). */
const SEQUENCES_470 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 0, lastFrame: 60, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 6, lastFrame: 60, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 2, lastFrame: 100, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions471 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_471 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences472 table of MonumentSceneData.c (sequences). */
const SEQUENCES_472 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 88, images: 13, lastFrame: 50, imageAdd: Object.freeze([0, 1, 0, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 88, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 88, positionTo: 90, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 90, positionTo: 89, images: 12, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 89, positionTo: 88, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions473 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_473 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(6, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(6, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences474 table of MonumentSceneData.c (sequences). */
const SEQUENCES_474 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 0, lastFrame: 60, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions475 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_475 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences476 table of MonumentSceneData.c (sequences). */
const SEQUENCES_476 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions477 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_477 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences478 table of MonumentSceneData.c (sequences). */
const SEQUENCES_478 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 0, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 44, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions479 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_479 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences480 table of MonumentSceneData.c (sequences). */
const SEQUENCES_480 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 48, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 49, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 48, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions481 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_481 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences482 table of MonumentSceneData.c (sequences). */
const SEQUENCES_482 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 45, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 45, positionTo: 46, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 46, positionTo: 45, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions483 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_483 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences484 table of MonumentSceneData.c (sequences). */
const SEQUENCES_484 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 0, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 4, 2, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions485 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_485 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences486 table of MonumentSceneData.c (sequences). */
const SEQUENCES_486 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 48, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 49, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 48, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions487 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_487 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences488 table of MonumentSceneData.c (sequences). */
const SEQUENCES_488 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 5, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 0, lastFrame: 60, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 1, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 2, lastFrame: 80, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions489 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_489 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences490 table of MonumentSceneData.c (sequences). */
const SEQUENCES_490 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions491 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_491 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences492 table of MonumentSceneData.c (sequences). */
const SEQUENCES_492 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions493 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_493 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences494 table of MonumentSceneData.c (sequences). */
const SEQUENCES_494 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 48, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 49, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 48, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions495 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_495 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences496 table of MonumentSceneData.c (sequences). */
const SEQUENCES_496 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 48, images: 7, lastFrame: 30, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 48, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 48, positionTo: 49, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 49, positionTo: 48, images: 8, lastFrame: 70, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions497 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_497 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(4, 0), entry(5, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(5, 0), entry(4, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences498 table of MonumentSceneData.c (sequences). */
const SEQUENCES_498 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions499 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_499 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences500 table of MonumentSceneData.c (sequences). */
const SEQUENCES_500 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions501 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_501 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences502 table of MonumentSceneData.c (sequences). */
const SEQUENCES_502 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions503 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_503 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences504 table of MonumentSceneData.c (sequences). */
const SEQUENCES_504 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 1, images: 7, lastFrame: 50, imageAdd: Object.freeze([5, 7, 5, 7]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 1, positionTo: 1, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions505 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_505 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences506 table of MonumentSceneData.c (sequences). */
const SEQUENCES_506 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 87, images: 7, lastFrame: 50, imageAdd: Object.freeze([7, 1, 7, 1]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 12, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 87, positionTo: 87, images: 8, lastFrame: 40, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions507 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_507 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(3, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(3, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Native sequences508 table of MonumentSceneData.c (sequences). */
const SEQUENCES_508 = Object.freeze([
  Object.freeze({ positionFrom: 0, positionTo: 0, images: 11, lastFrame: 1, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 0, positionTo: 44, images: 8, lastFrame: 50, imageAdd: Object.freeze([6, 0, 6, 0]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
  Object.freeze({ positionFrom: 44, positionTo: 0, images: 8, lastFrame: 50, imageAdd: Object.freeze([2, 4, 2, 4]), imageAddReverse: Object.freeze([0, 0, 0, 0]) }),
]);

/** Native transitions509 table of MonumentSceneData.c (transitions). */
const TRANSITIONS_509 = Object.freeze([
  Object.freeze([entry(-1, 0), entry(0, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(0, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(1, 0), entry(2, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
  Object.freeze([entry(2, 0), entry(1, 0), entry(-1, 0), entry(-1, 0), entry(-1, 0)]),
]);

/** Library position variants: index 0 is the standard source, index 1 the alternate (LibrarySpotTableSetVariant). */
export const MONUMENT_LIBRARY_POSITION_VARIANTS = Object.freeze([POSITIONS_117A, POSITIONS_117B]);

/** Animation scripts of the scene (native monumentAnimationScripts). Positions are shared tables. */
export const MONUMENT_ANIM_SCRIPTS = Object.freeze([
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_2, transitions: TRANSITIONS_3, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_4, transitions: TRANSITIONS_5, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_6, transitions: TRANSITIONS_7, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_8, transitions: TRANSITIONS_9, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_10, transitions: TRANSITIONS_11, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_12, transitions: TRANSITIONS_13, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_14, transitions: TRANSITIONS_15, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_16, transitions: TRANSITIONS_17, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_18, transitions: TRANSITIONS_19, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_20, transitions: TRANSITIONS_21, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_22, transitions: TRANSITIONS_23, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_24, transitions: TRANSITIONS_25, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_26, transitions: TRANSITIONS_27, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_28, transitions: TRANSITIONS_29, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_0, images: IMAGES_1, sequences: SEQUENCES_30, transitions: TRANSITIONS_31, xOffset: 189, yOffset: 123 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_33, transitions: TRANSITIONS_34, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_35, transitions: TRANSITIONS_36, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_37, transitions: TRANSITIONS_38, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_39, transitions: TRANSITIONS_40, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_41, transitions: TRANSITIONS_42, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_43, transitions: TRANSITIONS_44, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_45, transitions: TRANSITIONS_46, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_47, transitions: TRANSITIONS_48, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_49, transitions: TRANSITIONS_50, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_32, images: IMAGES_1, sequences: SEQUENCES_51, transitions: TRANSITIONS_52, xOffset: -8, yOffset: 61 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_54, transitions: TRANSITIONS_55, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_56, transitions: TRANSITIONS_57, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_58, transitions: TRANSITIONS_59, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_60, transitions: TRANSITIONS_61, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_62, transitions: TRANSITIONS_63, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_64, transitions: TRANSITIONS_65, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_66, transitions: TRANSITIONS_67, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_68, transitions: TRANSITIONS_69, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_70, transitions: TRANSITIONS_71, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_72, transitions: TRANSITIONS_73, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_74, transitions: TRANSITIONS_75, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_76, transitions: TRANSITIONS_77, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_78, transitions: TRANSITIONS_79, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_80, transitions: TRANSITIONS_81, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_82, transitions: TRANSITIONS_83, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_84, transitions: TRANSITIONS_85, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_86, transitions: TRANSITIONS_87, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_53, images: IMAGES_1, sequences: SEQUENCES_88, transitions: TRANSITIONS_89, xOffset: 7, yOffset: 78 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_91, transitions: TRANSITIONS_92, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_93, transitions: TRANSITIONS_94, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_95, transitions: TRANSITIONS_96, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_97, transitions: TRANSITIONS_98, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_99, transitions: TRANSITIONS_100, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_101, transitions: TRANSITIONS_102, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_103, transitions: TRANSITIONS_104, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_105, transitions: TRANSITIONS_106, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_107, transitions: TRANSITIONS_108, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_109, transitions: TRANSITIONS_110, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_111, transitions: TRANSITIONS_112, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_113, transitions: TRANSITIONS_114, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_90, images: IMAGES_1, sequences: SEQUENCES_115, transitions: TRANSITIONS_116, xOffset: 145, yOffset: 94 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_118, transitions: TRANSITIONS_119, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_120, transitions: TRANSITIONS_121, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_122, transitions: TRANSITIONS_123, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_124, transitions: TRANSITIONS_125, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_126, transitions: TRANSITIONS_127, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_128, transitions: TRANSITIONS_129, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_130, transitions: TRANSITIONS_131, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_132, transitions: TRANSITIONS_133, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_134, transitions: TRANSITIONS_135, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_136, transitions: TRANSITIONS_137, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_138, transitions: TRANSITIONS_139, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_140, transitions: TRANSITIONS_141, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_142, transitions: TRANSITIONS_143, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_144, transitions: TRANSITIONS_145, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_146, transitions: TRANSITIONS_147, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_148, transitions: TRANSITIONS_149, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_150, transitions: TRANSITIONS_151, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_152, transitions: TRANSITIONS_153, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_154, transitions: TRANSITIONS_155, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_156, transitions: TRANSITIONS_157, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_158, transitions: TRANSITIONS_159, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_160, transitions: TRANSITIONS_161, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_162, transitions: TRANSITIONS_163, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_117A, images: IMAGES_1, sequences: SEQUENCES_164, transitions: TRANSITIONS_165, xOffset: -52, yOffset: 287 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_167, transitions: TRANSITIONS_168, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_167, transitions: TRANSITIONS_168, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_167, transitions: TRANSITIONS_168, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_169, transitions: TRANSITIONS_170, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_171, transitions: TRANSITIONS_172, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_173, transitions: TRANSITIONS_174, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_175, transitions: TRANSITIONS_176, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_177, transitions: TRANSITIONS_178, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_179, transitions: TRANSITIONS_180, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_181, transitions: TRANSITIONS_182, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_183, transitions: TRANSITIONS_184, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_185, transitions: TRANSITIONS_186, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_187, transitions: TRANSITIONS_188, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_189, transitions: TRANSITIONS_190, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_191, transitions: TRANSITIONS_192, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_193, transitions: TRANSITIONS_194, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_195, transitions: TRANSITIONS_196, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_197, transitions: TRANSITIONS_198, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_199, transitions: TRANSITIONS_200, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_201, transitions: TRANSITIONS_202, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_203, transitions: TRANSITIONS_204, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_205, transitions: TRANSITIONS_206, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_207, transitions: TRANSITIONS_208, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_207, transitions: TRANSITIONS_208, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_209, transitions: TRANSITIONS_210, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_211, transitions: TRANSITIONS_212, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_166, images: IMAGES_1, sequences: SEQUENCES_213, transitions: TRANSITIONS_214, xOffset: 154, yOffset: 397 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_216, transitions: TRANSITIONS_217, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_218, transitions: TRANSITIONS_219, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_220, transitions: TRANSITIONS_221, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_222, transitions: TRANSITIONS_223, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_224, transitions: TRANSITIONS_225, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_226, transitions: TRANSITIONS_227, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_228, transitions: TRANSITIONS_229, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_230, transitions: TRANSITIONS_231, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_232, transitions: TRANSITIONS_233, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_234, transitions: TRANSITIONS_235, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_236, transitions: TRANSITIONS_237, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_238, transitions: TRANSITIONS_239, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_240, transitions: TRANSITIONS_241, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_242, transitions: TRANSITIONS_243, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_215, images: IMAGES_1, sequences: SEQUENCES_244, transitions: TRANSITIONS_245, xOffset: 181, yOffset: 115 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_247, transitions: TRANSITIONS_248, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_249, transitions: TRANSITIONS_250, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_251, transitions: TRANSITIONS_252, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_253, transitions: TRANSITIONS_254, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_255, transitions: TRANSITIONS_256, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_257, transitions: TRANSITIONS_258, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_259, transitions: TRANSITIONS_260, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_261, transitions: TRANSITIONS_262, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_263, transitions: TRANSITIONS_264, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_265, transitions: TRANSITIONS_266, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_267, transitions: TRANSITIONS_268, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_269, transitions: TRANSITIONS_270, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_271, transitions: TRANSITIONS_272, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_273, transitions: TRANSITIONS_274, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_275, transitions: TRANSITIONS_276, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_277, transitions: TRANSITIONS_278, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_279, transitions: TRANSITIONS_280, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_281, transitions: TRANSITIONS_282, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_283, transitions: TRANSITIONS_284, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_285, transitions: TRANSITIONS_286, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_287, transitions: TRANSITIONS_288, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_289, transitions: TRANSITIONS_290, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_291, transitions: TRANSITIONS_292, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_293, transitions: TRANSITIONS_294, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_295, transitions: TRANSITIONS_296, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_297, transitions: TRANSITIONS_298, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_299, transitions: TRANSITIONS_300, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_301, transitions: TRANSITIONS_302, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_303, transitions: TRANSITIONS_304, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_305, transitions: TRANSITIONS_306, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_307, transitions: TRANSITIONS_308, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_309, transitions: TRANSITIONS_310, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_311, transitions: TRANSITIONS_312, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_313, transitions: TRANSITIONS_314, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_315, transitions: TRANSITIONS_316, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_317, transitions: TRANSITIONS_318, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_319, transitions: TRANSITIONS_320, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_321, transitions: TRANSITIONS_322, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_323, transitions: TRANSITIONS_324, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_325, transitions: TRANSITIONS_326, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_327, transitions: TRANSITIONS_328, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_329, transitions: TRANSITIONS_330, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_331, transitions: TRANSITIONS_332, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_333, transitions: TRANSITIONS_334, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_335, transitions: TRANSITIONS_336, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_337, transitions: TRANSITIONS_338, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_339, transitions: TRANSITIONS_340, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_341, transitions: TRANSITIONS_342, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_343, transitions: TRANSITIONS_344, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_345, transitions: TRANSITIONS_346, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_347, transitions: TRANSITIONS_348, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_349, transitions: TRANSITIONS_350, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_351, transitions: TRANSITIONS_352, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_353, transitions: TRANSITIONS_354, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_355, transitions: TRANSITIONS_356, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_357, transitions: TRANSITIONS_358, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_359, transitions: TRANSITIONS_360, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_361, transitions: TRANSITIONS_362, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_363, transitions: TRANSITIONS_364, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_365, transitions: TRANSITIONS_366, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_367, transitions: TRANSITIONS_368, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_369, transitions: TRANSITIONS_370, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_371, transitions: TRANSITIONS_372, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_373, transitions: TRANSITIONS_374, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_375, transitions: TRANSITIONS_376, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_377, transitions: TRANSITIONS_378, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_379, transitions: TRANSITIONS_380, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_381, transitions: TRANSITIONS_382, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_383, transitions: TRANSITIONS_384, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_385, transitions: TRANSITIONS_386, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_387, transitions: TRANSITIONS_388, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_389, transitions: TRANSITIONS_390, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_391, transitions: TRANSITIONS_392, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_393, transitions: TRANSITIONS_394, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_246, images: IMAGES_1, sequences: SEQUENCES_395, transitions: TRANSITIONS_396, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_398, transitions: TRANSITIONS_399, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_400, transitions: TRANSITIONS_401, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_402, transitions: TRANSITIONS_403, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_404, transitions: TRANSITIONS_405, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_406, transitions: TRANSITIONS_407, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_408, transitions: TRANSITIONS_409, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_410, transitions: TRANSITIONS_411, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_412, transitions: TRANSITIONS_413, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_414, transitions: TRANSITIONS_415, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_416, transitions: TRANSITIONS_417, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_418, transitions: TRANSITIONS_419, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_420, transitions: TRANSITIONS_421, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_422, transitions: TRANSITIONS_423, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_424, transitions: TRANSITIONS_425, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_426, transitions: TRANSITIONS_427, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_428, transitions: TRANSITIONS_429, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_430, transitions: TRANSITIONS_431, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_432, transitions: TRANSITIONS_433, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_434, transitions: TRANSITIONS_435, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_436, transitions: TRANSITIONS_437, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_438, transitions: TRANSITIONS_439, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_440, transitions: TRANSITIONS_441, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_442, transitions: TRANSITIONS_443, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_444, transitions: TRANSITIONS_445, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_446, transitions: TRANSITIONS_447, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_448, transitions: TRANSITIONS_449, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_450, transitions: TRANSITIONS_451, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_452, transitions: TRANSITIONS_453, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_454, transitions: TRANSITIONS_455, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_456, transitions: TRANSITIONS_457, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_458, transitions: TRANSITIONS_459, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_460, transitions: TRANSITIONS_461, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_462, transitions: TRANSITIONS_463, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_464, transitions: TRANSITIONS_465, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_466, transitions: TRANSITIONS_467, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_468, transitions: TRANSITIONS_469, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_470, transitions: TRANSITIONS_471, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_472, transitions: TRANSITIONS_473, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_474, transitions: TRANSITIONS_475, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_476, transitions: TRANSITIONS_477, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_478, transitions: TRANSITIONS_479, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_480, transitions: TRANSITIONS_481, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_482, transitions: TRANSITIONS_483, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_484, transitions: TRANSITIONS_485, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_486, transitions: TRANSITIONS_487, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_488, transitions: TRANSITIONS_489, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_490, transitions: TRANSITIONS_491, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_492, transitions: TRANSITIONS_493, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_494, transitions: TRANSITIONS_495, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_496, transitions: TRANSITIONS_497, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_498, transitions: TRANSITIONS_499, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_500, transitions: TRANSITIONS_501, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_502, transitions: TRANSITIONS_503, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_504, transitions: TRANSITIONS_505, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_506, transitions: TRANSITIONS_507, xOffset: 0, yOffset: 0 }),
  Object.freeze({ positions: POSITIONS_397, images: IMAGES_1, sequences: SEQUENCES_508, transitions: TRANSITIONS_509, xOffset: 0, yOffset: 0 }),
]);

/** Initial spot states and bindings of each group (native initial* arrays and *Bindings arrays). */
export const MONUMENT_SPOT_GROUPS = Object.freeze({
  smallObelisk: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 15, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 16, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 17, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 18, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 19, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 20, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 21, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 22, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 23, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 24, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 1, aux: 79, spot: 0, work: 320 }),
      Object.freeze({ tag: 2, aux: 79, spot: 1, work: 320 }),
      Object.freeze({ tag: 3, aux: 79, spot: 2, work: 600 }),
      Object.freeze({ tag: 4, aux: 79, spot: 3, work: 600 }),
      Object.freeze({ tag: 5, aux: 81, spot: 4, work: 580 }),
      Object.freeze({ tag: 6, aux: 81, spot: 5, work: 580 }),
      Object.freeze({ tag: 7, aux: 81, spot: 6, work: 520 }),
      Object.freeze({ tag: 8, aux: 81, spot: 7, work: 520 }),
      Object.freeze({ tag: 9, aux: 81, spot: 8, work: 340 }),
      Object.freeze({ tag: 10, aux: 81, spot: 9, work: 340 }),
    ]),
  }),
  largeObelisk: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 25, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 26, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 27, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 28, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 29, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 30, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 31, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 32, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 33, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 34, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 35, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 36, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 37, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 38, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 39, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 40, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 41, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 42, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 1, aux: 79, spot: 0, work: 320 }),
      Object.freeze({ tag: 2, aux: 79, spot: 1, work: 320 }),
      Object.freeze({ tag: 3, aux: 79, spot: 2, work: 610 }),
      Object.freeze({ tag: 4, aux: 79, spot: 3, work: 610 }),
      Object.freeze({ tag: 5, aux: 79, spot: 4, work: 680 }),
      Object.freeze({ tag: 6, aux: 79, spot: 5, work: 680 }),
      Object.freeze({ tag: 7, aux: 79, spot: 6, work: 750 }),
      Object.freeze({ tag: 8, aux: 79, spot: 7, work: 750 }),
      Object.freeze({ tag: 9, aux: 81, spot: 8, work: 740 }),
      Object.freeze({ tag: 10, aux: 81, spot: 9, work: 740 }),
      Object.freeze({ tag: 11, aux: 81, spot: 10, work: 670 }),
      Object.freeze({ tag: 12, aux: 81, spot: 11, work: 670 }),
      Object.freeze({ tag: 13, aux: 81, spot: 12, work: 500 }),
      Object.freeze({ tag: 14, aux: 81, spot: 13, work: 500 }),
      Object.freeze({ tag: 15, aux: 81, spot: 14, work: 530 }),
      Object.freeze({ tag: 16, aux: 81, spot: 15, work: 530 }),
      Object.freeze({ tag: 17, aux: 81, spot: 16, work: 340 }),
      Object.freeze({ tag: 18, aux: 81, spot: 17, work: 340 }),
    ]),
  }),
  sphinx: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 0, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 1, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 2, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 4, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 5, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 3, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 4, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 5, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 7, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 5, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 7, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 8, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 6, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 8, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 7, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 8, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 9, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 10, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 11, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 12, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 13, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 14, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 1, aux: 79, spot: 0, work: 500 }),
      Object.freeze({ tag: 2, aux: 79, spot: 1, work: 700 }),
      Object.freeze({ tag: 3, aux: 79, spot: 2, work: 400 }),
      Object.freeze({ tag: 4, aux: 81, spot: 3, work: 600 }),
      Object.freeze({ tag: 4, aux: 81, spot: 4, work: 800 }),
      Object.freeze({ tag: 4, aux: 81, spot: 5, work: 400 }),
      Object.freeze({ tag: 5, aux: 81, spot: 6, work: 600 }),
      Object.freeze({ tag: 5, aux: 81, spot: 7, work: 800 }),
      Object.freeze({ tag: 5, aux: 81, spot: 8, work: 1200 }),
      Object.freeze({ tag: 6, aux: 81, spot: 9, work: 800 }),
      Object.freeze({ tag: 7, aux: 81, spot: 10, work: 1200 }),
      Object.freeze({ tag: 7, aux: 81, spot: 11, work: 650 }),
      Object.freeze({ tag: 7, aux: 79, spot: 12, work: 600 }),
      Object.freeze({ tag: 8, aux: 81, spot: 13, work: 650 }),
      Object.freeze({ tag: 8, aux: 81, spot: 14, work: 1200 }),
      Object.freeze({ tag: 9, aux: 81, spot: 15, work: 650 }),
      Object.freeze({ tag: 10, aux: 81, spot: 16, work: 650 }),
      Object.freeze({ tag: 11, aux: 81, spot: 17, work: 900 }),
      Object.freeze({ tag: 12, aux: 81, spot: 18, work: 500 }),
      Object.freeze({ tag: 13, aux: 81, spot: 19, work: 400 }),
      Object.freeze({ tag: 14, aux: 79, spot: 20, work: 540 }),
      Object.freeze({ tag: 15, aux: 81, spot: 21, work: 450 }),
    ]),
  }),
  sunTemple: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 43, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 44, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 45, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 46, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 47, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 48, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 49, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 50, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 51, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 52, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 53, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 54, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 55, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 0, aux: 79, spot: 0, work: 260 }),
      Object.freeze({ tag: 1, aux: 79, spot: 1, work: 260 }),
      Object.freeze({ tag: 2, aux: 79, spot: 2, work: 450 }),
      Object.freeze({ tag: 3, aux: 79, spot: 3, work: 450 }),
      Object.freeze({ tag: 4, aux: 81, spot: 4, work: 360 }),
      Object.freeze({ tag: 5, aux: 79, spot: 5, work: 520 }),
      Object.freeze({ tag: 6, aux: 81, spot: 6, work: 360 }),
      Object.freeze({ tag: 7, aux: 79, spot: 7, work: 520 }),
      Object.freeze({ tag: 8, aux: 81, spot: 8, work: 300 }),
      Object.freeze({ tag: 9, aux: 79, spot: 9, work: 290 }),
      Object.freeze({ tag: 10, aux: 81, spot: 10, work: 270 }),
      Object.freeze({ tag: 11, aux: 79, spot: 11, work: 310 }),
      Object.freeze({ tag: 12, aux: 81, spot: 12, work: 380 }),
    ]),
  }),
  library: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 56, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 56, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 56, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 56, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 57, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 58, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 59, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 60, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 61, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 62, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 63, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 64, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 65, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 66, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 67, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 68, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 69, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 70, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 71, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 72, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 73, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 74, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 75, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 76, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 77, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 78, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 79, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 0, aux: 81, spot: 0, work: 0 }),
      Object.freeze({ tag: 1, aux: 81, spot: 1, work: 0 }),
      Object.freeze({ tag: 2, aux: 81, spot: 2, work: 0 }),
      Object.freeze({ tag: 3, aux: 81, spot: 3, work: 500 }),
      Object.freeze({ tag: 4, aux: 81, spot: 4, work: 900 }),
      Object.freeze({ tag: 5, aux: 81, spot: 5, work: 750 }),
      Object.freeze({ tag: 6, aux: 81, spot: 6, work: 600 }),
      Object.freeze({ tag: 6, aux: 79, spot: 7, work: 400 }),
      Object.freeze({ tag: 7, aux: 81, spot: 8, work: 1100 }),
      Object.freeze({ tag: 7, aux: 79, spot: 9, work: 450 }),
      Object.freeze({ tag: 8, aux: 81, spot: 10, work: 900 }),
      Object.freeze({ tag: 8, aux: 79, spot: 11, work: 500 }),
      Object.freeze({ tag: 9, aux: 81, spot: 12, work: 700 }),
      Object.freeze({ tag: 9, aux: 79, spot: 13, work: 200 }),
      Object.freeze({ tag: 10, aux: 81, spot: 14, work: 1300 }),
      Object.freeze({ tag: 10, aux: 79, spot: 15, work: 750 }),
      Object.freeze({ tag: 11, aux: 81, spot: 16, work: 900 }),
      Object.freeze({ tag: 11, aux: 79, spot: 17, work: 800 }),
      Object.freeze({ tag: 12, aux: 81, spot: 18, work: 600 }),
      Object.freeze({ tag: 13, aux: 81, spot: 19, work: 1200 }),
      Object.freeze({ tag: 14, aux: 81, spot: 20, work: 1000 }),
      Object.freeze({ tag: 15, aux: 81, spot: 21, work: 1000 }),
      Object.freeze({ tag: 16, aux: 81, spot: 22, work: 760 }),
      Object.freeze({ tag: 17, aux: 81, spot: 23, work: 690 }),
      Object.freeze({ tag: 18, aux: 81, spot: 24, work: 580 }),
      Object.freeze({ tag: 19, aux: 81, spot: 25, work: 600 }),
      Object.freeze({ tag: 20, aux: 81, spot: 26, work: 430 }),
    ]),
  }),
  abuSimbel: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 197, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 198, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 199, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 200, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 201, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 202, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 203, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 204, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 205, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 206, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 207, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 208, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 209, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 210, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 211, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 212, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 213, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 214, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 215, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 216, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 217, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 218, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 219, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 220, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 221, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 222, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 223, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 224, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 225, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 226, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 227, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 228, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 229, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 230, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 231, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 232, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 233, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 234, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 235, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 236, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 237, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 238, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 239, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 240, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 241, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 242, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 243, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 244, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 245, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 246, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 247, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 248, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 249, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 250, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 251, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 252, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 0, aux: 79, spot: 0, work: 200 }),
      Object.freeze({ tag: 1, aux: 79, spot: 1, work: 200 }),
      Object.freeze({ tag: 2, aux: 79, spot: 2, work: 250 }),
      Object.freeze({ tag: 3, aux: 79, spot: 3, work: 300 }),
      Object.freeze({ tag: 4, aux: 79, spot: 4, work: 170 }),
      Object.freeze({ tag: 5, aux: 79, spot: 5, work: 200 }),
      Object.freeze({ tag: 6, aux: 79, spot: 6, work: 250 }),
      Object.freeze({ tag: 7, aux: 79, spot: 7, work: 300 }),
      Object.freeze({ tag: 8, aux: 79, spot: 8, work: 300 }),
      Object.freeze({ tag: 9, aux: 79, spot: 9, work: 300 }),
      Object.freeze({ tag: 10, aux: 79, spot: 10, work: 350 }),
      Object.freeze({ tag: 11, aux: 79, spot: 11, work: 400 }),
      Object.freeze({ tag: 12, aux: 81, spot: 12, work: 1550 }),
      Object.freeze({ tag: 13, aux: 81, spot: 13, work: 1000 }),
      Object.freeze({ tag: 14, aux: 81, spot: 14, work: 950 }),
      Object.freeze({ tag: 15, aux: 81, spot: 15, work: 1050 }),
      Object.freeze({ tag: 16, aux: 79, spot: 16, work: 500 }),
      Object.freeze({ tag: 17, aux: 81, spot: 17, work: 1050 }),
      Object.freeze({ tag: 18, aux: 79, spot: 18, work: 500 }),
      Object.freeze({ tag: 19, aux: 81, spot: 19, work: 1200 }),
      Object.freeze({ tag: 20, aux: 79, spot: 20, work: 400 }),
      Object.freeze({ tag: 21, aux: 81, spot: 21, work: 1100 }),
      Object.freeze({ tag: 22, aux: 79, spot: 22, work: 500 }),
      Object.freeze({ tag: 23, aux: 81, spot: 23, work: 1000 }),
      Object.freeze({ tag: 24, aux: 79, spot: 24, work: 400 }),
      Object.freeze({ tag: 25, aux: 81, spot: 25, work: 1000 }),
      Object.freeze({ tag: 26, aux: 81, spot: 26, work: 900 }),
      Object.freeze({ tag: 27, aux: 79, spot: 27, work: 300 }),
      Object.freeze({ tag: 28, aux: 81, spot: 28, work: 1000 }),
      Object.freeze({ tag: 29, aux: 81, spot: 29, work: 1200 }),
      Object.freeze({ tag: 30, aux: 81, spot: 30, work: 900 }),
      Object.freeze({ tag: 31, aux: 81, spot: 31, work: 400 }),
      Object.freeze({ tag: 32, aux: 79, spot: 32, work: 300 }),
      Object.freeze({ tag: 33, aux: 81, spot: 33, work: 500 }),
      Object.freeze({ tag: 34, aux: 79, spot: 34, work: 300 }),
      Object.freeze({ tag: 35, aux: 81, spot: 35, work: 800 }),
      Object.freeze({ tag: 36, aux: 79, spot: 36, work: 300 }),
      Object.freeze({ tag: 37, aux: 81, spot: 37, work: 900 }),
      Object.freeze({ tag: 38, aux: 79, spot: 38, work: 300 }),
      Object.freeze({ tag: 39, aux: 81, spot: 39, work: 900 }),
      Object.freeze({ tag: 40, aux: 79, spot: 40, work: 200 }),
      Object.freeze({ tag: 41, aux: 81, spot: 41, work: 500 }),
      Object.freeze({ tag: 42, aux: 81, spot: 42, work: 500 }),
      Object.freeze({ tag: 43, aux: 81, spot: 43, work: 400 }),
      Object.freeze({ tag: 44, aux: 81, spot: 44, work: 350 }),
      Object.freeze({ tag: 45, aux: 79, spot: 45, work: 200 }),
      Object.freeze({ tag: 46, aux: 81, spot: 46, work: 700 }),
      Object.freeze({ tag: 47, aux: 81, spot: 47, work: 300 }),
      Object.freeze({ tag: 48, aux: 81, spot: 48, work: 400 }),
      Object.freeze({ tag: 49, aux: 81, spot: 49, work: 300 }),
      Object.freeze({ tag: 50, aux: 81, spot: 50, work: 500 }),
      Object.freeze({ tag: 51, aux: 81, spot: 51, work: 400 }),
      Object.freeze({ tag: 52, aux: 81, spot: 52, work: 300 }),
      Object.freeze({ tag: 53, aux: 81, spot: 53, work: 300 }),
      Object.freeze({ tag: 54, aux: 81, spot: 54, work: 600 }),
      Object.freeze({ tag: 55, aux: 81, spot: 55, work: 400 }),
    ]),
  }),
  caesareum: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 80, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 81, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 82, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 83, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 84, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 85, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 86, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 87, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 88, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 89, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 90, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 91, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 92, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 93, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 94, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 95, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 96, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 97, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 98, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 99, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 100, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 101, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 102, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 103, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 104, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 105, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 106, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 0, aux: 81, spot: 0, work: 700 }),
      Object.freeze({ tag: 1, aux: 81, spot: 1, work: 700 }),
      Object.freeze({ tag: 2, aux: 79, spot: 19, work: 400 }),
      Object.freeze({ tag: 2, aux: 81, spot: 2, work: 700 }),
      Object.freeze({ tag: 3, aux: 79, spot: 20, work: 400 }),
      Object.freeze({ tag: 3, aux: 81, spot: 3, work: 600 }),
      Object.freeze({ tag: 4, aux: 79, spot: 21, work: 400 }),
      Object.freeze({ tag: 4, aux: 81, spot: 4, work: 700 }),
      Object.freeze({ tag: 5, aux: 79, spot: 22, work: 300 }),
      Object.freeze({ tag: 5, aux: 81, spot: 5, work: 400 }),
      Object.freeze({ tag: 6, aux: 79, spot: 23, work: 300 }),
      Object.freeze({ tag: 6, aux: 81, spot: 6, work: 725 }),
      Object.freeze({ tag: 7, aux: 81, spot: 7, work: 560 }),
      Object.freeze({ tag: 8, aux: 81, spot: 8, work: 600 }),
      Object.freeze({ tag: 9, aux: 81, spot: 9, work: 600 }),
      Object.freeze({ tag: 9, aux: 79, spot: 24, work: 400 }),
      Object.freeze({ tag: 10, aux: 81, spot: 10, work: 400 }),
      Object.freeze({ tag: 10, aux: 79, spot: 25, work: 400 }),
      Object.freeze({ tag: 11, aux: 81, spot: 11, work: 700 }),
      Object.freeze({ tag: 11, aux: 79, spot: 26, work: 400 }),
      Object.freeze({ tag: 12, aux: 81, spot: 12, work: 525 }),
      Object.freeze({ tag: 13, aux: 81, spot: 13, work: 600 }),
      Object.freeze({ tag: 14, aux: 81, spot: 14, work: 500 }),
      Object.freeze({ tag: 15, aux: 81, spot: 15, work: 600 }),
      Object.freeze({ tag: 16, aux: 81, spot: 16, work: 500 }),
      Object.freeze({ tag: 17, aux: 81, spot: 17, work: 500 }),
      Object.freeze({ tag: 18, aux: 81, spot: 18, work: 550 }),
    ]),
  }),
  lighthouse: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 107, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 108, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 109, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 110, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 111, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 112, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 113, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 114, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 115, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 116, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 117, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 118, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 119, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 120, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 121, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 0, aux: 81, spot: 0, work: 400 }),
      Object.freeze({ tag: 1, aux: 81, spot: 1, work: 400 }),
      Object.freeze({ tag: 2, aux: 81, spot: 2, work: 410 }),
      Object.freeze({ tag: 2, aux: 79, spot: 9, work: 300 }),
      Object.freeze({ tag: 3, aux: 81, spot: 3, work: 600 }),
      Object.freeze({ tag: 3, aux: 79, spot: 10, work: 350 }),
      Object.freeze({ tag: 4, aux: 81, spot: 4, work: 355 }),
      Object.freeze({ tag: 4, aux: 79, spot: 11, work: 600 }),
      Object.freeze({ tag: 5, aux: 81, spot: 5, work: 500 }),
      Object.freeze({ tag: 5, aux: 79, spot: 12, work: 500 }),
      Object.freeze({ tag: 6, aux: 81, spot: 6, work: 500 }),
      Object.freeze({ tag: 6, aux: 79, spot: 13, work: 500 }),
      Object.freeze({ tag: 7, aux: 81, spot: 7, work: 500 }),
      Object.freeze({ tag: 7, aux: 79, spot: 14, work: 500 }),
      Object.freeze({ tag: 8, aux: 81, spot: 8, work: 400 }),
    ]),
  }),
  royalTomb: Object.freeze({
    initial: Object.freeze([
      Object.freeze({ script: 122, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 123, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 124, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 125, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 126, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 127, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 128, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 129, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 130, sequence: -2, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 131, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 132, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 133, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 134, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 135, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 136, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 137, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 138, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 139, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 140, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 141, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 142, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 143, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 144, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 145, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 146, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 147, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 148, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 149, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 150, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 151, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 152, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 153, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 154, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 155, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 156, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 157, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 158, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 159, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 160, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 161, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 162, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 163, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 164, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 165, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 166, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 167, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 168, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 169, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 170, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 171, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 172, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 173, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 174, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 175, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 176, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 177, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 178, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 179, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 180, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 181, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 182, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 183, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 184, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 185, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 186, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 187, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 188, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 189, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 190, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 191, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 192, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 193, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 194, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 195, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
      Object.freeze({ script: 196, sequence: -1, frame: 0, workRemaining: 0, mode: 0, walkerId: 0, walkerAction: 0, reverse: 0 }),
    ]),
    bindings: Object.freeze([
      Object.freeze({ tag: 1, aux: 81, spot: 0, work: 400 }),
      Object.freeze({ tag: 2, aux: 108, spot: 1, work: 400 }),
      Object.freeze({ tag: 3, aux: 108, spot: 2, work: 400 }),
      Object.freeze({ tag: 1, aux: 81, spot: 3, work: 400 }),
      Object.freeze({ tag: 2, aux: 108, spot: 4, work: 400 }),
      Object.freeze({ tag: 3, aux: 108, spot: 5, work: 400 }),
      Object.freeze({ tag: 1, aux: 81, spot: 6, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 7, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 8, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 9, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 10, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 11, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 12, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 13, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 14, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 15, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 16, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 17, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 18, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 19, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 20, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 21, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 22, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 23, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 24, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 25, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 26, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 27, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 28, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 29, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 30, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 31, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 32, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 33, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 34, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 35, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 36, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 37, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 38, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 39, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 40, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 41, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 42, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 43, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 44, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 45, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 46, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 47, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 48, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 49, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 50, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 51, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 52, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 53, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 54, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 55, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 56, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 57, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 58, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 59, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 60, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 61, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 62, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 63, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 64, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 65, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 66, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 67, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 68, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 69, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 70, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 71, work: 100 }),
      Object.freeze({ tag: 1, aux: 81, spot: 72, work: 100 }),
      Object.freeze({ tag: 2, aux: 108, spot: 73, work: 100 }),
      Object.freeze({ tag: 3, aux: 108, spot: 74, work: 100 }),
    ]),
  }),
});

/** Royal tomb group start indexes into the royal tomb bindings, one per group (25 groups). */
export const ROYAL_TOMB_GROUP_STARTS = Object.freeze([0, 3, 6, 36, 39, 9, 12, 15, 18, 42, 45, 21, 24, 57, 48, 60, 63, 27, 30, 33, 51, 54, 66, 69, 72]);
/** Group whose first-work override binding is replaced (native `i == 4 ? &royalTomb[6]`). */
export const ROYAL_TOMB_OVERRIDE_GROUP = 4;
/** Royal tomb binding index that overrides the initial work of the override group. */
export const ROYAL_TOMB_OVERRIDE_BINDING = 6;
/** Royal tomb spot table per chamber kind (native RoyalTombSpotTable); -1 when the kind has none. */
export const ROYAL_TOMB_SPOT_TABLE = Object.freeze([5, 0, 1, 2, 12, 13, 6, 14, 15, 7, 8, 19, 16, 20, 21, 3, 4, -1, -1, 9, 10, 11, 17, 18, 22, 23, 24, -1, -1, 0]);

