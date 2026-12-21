/**
 * Pyramid part helpers: the named record fields of a pyramid part, the worker slot of a part, the ramp raise and the ramp
 * claim of a laborer (native LaborerFindPyramidRampJob in game/monuments/LaborerJobFinders.c). The stone mason, bricklayer
 * and carpenter walkers, their block work step and their job finders are in monumentBuilders.js.
 *
 * Named fields: PyramidPartField maps the meaning of each pyramid record field to its property name on the building
 * record. The block arithmetic itself is advancePyramidBlock in pyramidWork.js.
 *
 * The ramp claim of the laborer only claims the part; the layout target (LaborerPyramidSetLayoutTarget) is set by
 * setLayoutTarget in laborerWalkers.js and the full finder is findPyramidRampJob in monumentBuilders.js. Parts are gated by pyramidAvailableWorkerSlot.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { PyramidStyle } from "./pyramidPlacement.js";
import { pyramidRampEntries } from "./pyramidRampTable.js";
import {
  PYRAMID_WORK_DESCRIPTORS, PYRAMID_WORK_DESCRIPTOR_COUNTS, PyramidWorkDescriptorStride,
} from "./pyramidWorkDescriptors.js";

/** Property names of the pyramid fields on a building record (named fields of BuildingRecord). */
export const PyramidPartField = Object.freeze({
  workPhase: "pyramidWorkPhase",
  workRow: "pyramidWorkRow",
  workColumn: "pyramidWorkColumn",
  targetLayers: "pyramidTargetLayers",
  ramp1Height: "pyramidRamp1Height",
  ramp2Height: "pyramidRamp2Height",
  workerId: "pyramidWorkerId",
  remainingBlocks: "monumentRemainingBlocks",
  sizeVariant: "pyramidSizeVariant",
  subtype: "subtype",
  workColumn: "pyramidWorkColumn",
  workRowIndex: "pyramidWorkRow",
  firstWorkerStaged: "pyramidRamp1Height",
  secondWorkerStaged: "pyramidRamp2Height",
});

/** Columns of one work row of a pyramid part grid (native position = column + row * 6). */
const PYRAMID_COLUMNS_PER_ROW = 6;

/** Work phase values of a part (pyramidWorkPhase): laying blocks up, then taking them down again. */
export const PyramidWorkPhase = Object.freeze({ laying: 0, removing: 1 });

/**
 * Number of workers a part admits right now (native PyramidAvailableWorkerSlot): 0 for none, 1 when the first worker
 * may start, 2 when the second may. A mastaba has no slots, and a part being taken down admits none when its root is
 * also being taken down. The first worker is admitted once the part's column position reaches the first threshold of its
 * descriptor, and the second once the position reaches the second threshold; each admission needs its stage flag clear.
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} partId building id of the part
 * @param {number} style PyramidStyle value of the monument
 * @returns {number} the number of workers the part admits: 0, 1 or 2
 */
export function pyramidAvailableWorkerSlot(buildings, partId, style) {
  if (style === PyramidStyle.mastaba) return 0;
  const part = buildings[partId];
  if (part[PyramidPartField.workPhase] === PyramidWorkPhase.removing) {
    const root = buildings[partId - part[PyramidPartField.subtype]];
    if (root[PyramidPartField.workPhase] === PyramidWorkPhase.removing) return 0;
  }
  const position = part[PyramidPartField.workColumn] + part[PyramidPartField.workRowIndex] * PYRAMID_COLUMNS_PER_ROW;
  const variant = part[PyramidPartField.sizeVariant];
  const count = PYRAMID_WORK_DESCRIPTOR_COUNTS[variant] ?? 0;
  for (let index = 0; index < count; index++) {
    const descriptor = PYRAMID_WORK_DESCRIPTORS[variant * PyramidWorkDescriptorStride + index];
    if (descriptor.part !== part[PyramidPartField.subtype]) continue;
    if (descriptor.firstWorkerThreshold > 0 && descriptor.firstWorkerThreshold <= position
      && !part[PyramidPartField.firstWorkerStaged]) return 1;
    if (descriptor.secondWorkerThreshold <= 0 || position < descriptor.secondWorkerThreshold
      || part[PyramidPartField.secondWorkerStaged]) return 0;
    return 2;
  }
  return 0;
}

/**
 * Raises a part's ramp when its level reaches a ramp descriptor (native PyramidBuildRamp in
 * game/monuments/PyramidConstruction.c): the first ramp is set at its first height, the second at its second height, and
 * a stepped pyramid also sets the linked part's ramp. The ramp heights are the stage bytes that close a worker slot
 * (pyramidAvailableWorkerSlot). A part with no open slot, and a mastaba, builds nothing.
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} partId id of the part whose ramp is built
 * @param {number} style PyramidStyle value of the monument
 * @param {((partId: number) => void) | null} [update] map picture update of a part, called after its ramp is set (native
 *   PyramidUpdatePieceImage), for the part and for the linked part
 * @returns {void}
 */
export function buildPyramidRamp(buildings, partId, style, update = null) {
  const part = buildings[partId];
  if (style === PyramidStyle.mastaba || pyramidAvailableWorkerSlot(buildings, partId, style) === 0) return;
  const rootId = partId - part[PyramidPartField.subtype];
  const level = part[PyramidPartField.workColumn] + part[PyramidPartField.workRowIndex] * PYRAMID_COLUMNS_PER_ROW;
  for (const ramp of pyramidRampEntries(part[PyramidPartField.sizeVariant])) {
    if (part[PyramidPartField.subtype] !== ramp.part) continue;
    let height = 0;
    let link = 0;
    let heightField = PyramidPartField.ramp1Height;
    if (ramp.firstHeight < 1 || level < ramp.firstHeight || part[PyramidPartField.ramp1Height] !== 0) {
      if (ramp.secondHeight > 0 && ramp.secondHeight <= level && part[PyramidPartField.ramp2Height] === 0) {
        link = ramp.secondLink;
        height = ramp.secondHeight;
        heightField = PyramidPartField.ramp2Height;
      }
    } else {
      link = ramp.firstLink;
      height = ramp.firstHeight;
    }
    if (height === 0) continue;
    part[heightField] = height;
    update?.(partId);
    if (style === PyramidStyle.stepped && link !== 0) {
      buildings[link + rootId][heightField] = height;
      update?.(link + rootId);
    }
    return;
  }
}

/**
 * Whether a walker may work on a part: no worker holds it, or the walker itself does.
 * @param {{pyramidWorkerId: number}} part pyramid part record
 * @param {number} walkerId id of the walker asking
 * @returns {boolean} true when the part is free for this walker
 */
export function pyramidPartIsFreeFor(part, walkerId) {
  const holder = part[PyramidPartField.workerId] ?? 0;
  return holder === 0 || holder === walkerId;
}

/**
 * Laborer side of the pyramid claim: claims the first free ramp part of a pyramid (native LaborerFindPyramidRampJob,
 * which reads the ramp descriptors of the size variant): the scan visits the ramp parts of each size variant in table
 * order and stops at the first ramp part that a worker holds. Mastaba monuments have no ramp work and return 0.
 * @param {Array<Object>} buildings building records indexed by id (index 0 unused)
 * @param {number} walkerId id of the laborer that claims the part
 * @param {{style: number, partCountOf: (sizeVariant: number) => number}} options style and part counts of the monument
 * @returns {number} the claimed part id, or 0 when no ramp part needs work
 */
export function claimPyramidRampPart(buildings, walkerId, options) {
  if (options.style === PyramidStyle.mastaba) return 0;
  for (let id = 1; id < buildings.length; id++) {
    const root = buildings[id];
    if (root.state !== BuildingState.InUse || root.buildingType !== BuildingType.Pyramid) continue;
    const variant = root[PyramidPartField.sizeVariant];
    const count = Math.max(1, options.partCountOf(variant));
    for (const ramp of pyramidRampEntries(variant)) {
      const part = buildings[id + ramp.part];
      if (!part || root[PyramidPartField.remainingBlocks] < 1) continue;
      if (pyramidAvailableWorkerSlot(buildings, id + ramp.part, options.style) === 0) continue;
      if (!pyramidPartIsFreeFor(part, walkerId)) break;
      part[PyramidPartField.workerId] = walkerId;
      return id + ramp.part;
    }
    id += count - 1;
  }
  return 0;
}
