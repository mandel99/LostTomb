/**
 * Pyramid work state per part: the block progress of one part record, as the state arithmetic of the native
 * PyramidBlockWorkTickLive (game/monuments/PyramidBlockWorkLive.c). A part record holds the stage (pyramidWorkPhase:
 * 0 while blocks are laid up, 1 while they are taken down again), the layer (pyramidWorkRow), the block in the layer
 * (pyramidWorkColumn), the target layers and the two ramp heights. The root part (subtype 0) holds the blocks still
 * to place in monumentRemainingBlocks.
 *
 * Not ported here: the walker side (claiming a piece, travel and the walker's action), the image update of a piece,
 * and the delays between blocks. The caller supplies the style, the layer flag table and the part count.
 */
import { PyramidStyle } from "./pyramidPlacement.js";

/**
 * Number of blocks one layer of a part takes (native PyramidBlockWorkTickLive count rule).
 * @param {{style: number, root: boolean, oneLayerFlag: (kind: number, row: number) => boolean, kind: number,
 *   row: number}} rule style, whether the part is the root of its monument, the one-layer flag table and the layer
 * @returns {number} the block count of the layer (1 for the mastaba root, 3 or 6 for the bent pyramid)
 */
export function blocksPerLayer(rule) {
  if (rule.style === PyramidStyle.bent) return rule.oneLayerFlag(rule.kind, rule.row) ? 3 : 6;
  if (rule.style === PyramidStyle.mastaba && rule.root) return 1;
  return 6;
}

/**
 * One block of a part's progress (native PyramidAddBlock and the same arithmetic in PyramidBlockWorkTickLive after its
 * delay): the root loses one remaining block, the part moves to the next column, layer or stage, and a finished stepped
 * pyramid clears its ramp heights. Pieces are index-based records in `buildings`; the part's worker claim, the walker
 * record and the delay are not touched here.
 * @param {Array<Object>} buildings building records indexed by id
 * @param {number} partId id of the part that receives the block
 * @param {{style: number, partCount: number, oneLayerFlag: (kind: number, row: number) => boolean}} options style
 *   (PyramidStyle value), number of pieces of the monument, and the bent pyramid's one-layer flag table
 * @returns {{remaining: number, released: boolean, ramped: number[]}} the root's remaining blocks, whether it is
 *   now zero (the auxiliary reservation is released) and the ids of pieces whose ramp heights were cleared
 */
export function advancePyramidBlock(buildings, partId, options) {
  const part = buildings[partId];
  const root = partId - part.subtype;
  const main = buildings[root];
  const kind = main.pyramidSizeVariant;
  main.monumentRemainingBlocks -= 1;

  if (part.pyramidWorkPhase === 0) {
    part.pyramidWorkColumn += 1;
    const count = blocksPerLayer({
      style: options.style, root: root === partId, oneLayerFlag: options.oneLayerFlag, kind,
      row: part.pyramidWorkRow,
    });
    if (part.pyramidWorkColumn >= count) {
      if (part.pyramidWorkRow < part.pyramidTargetLayers) {
        if (part.pyramidWorkColumn > count) {
          part.pyramidWorkRow += 1;
          part.pyramidWorkColumn = 1;
        }
      } else {
        part.pyramidWorkPhase = 1;
        part.pyramidWorkColumn = count;
      }
    }
  } else {
    part.pyramidWorkColumn -= 1;
    if (part.pyramidWorkColumn < part.pyramidRamp1Height) part.pyramidRamp1Height = 0;
    if (part.pyramidWorkColumn < part.pyramidRamp2Height) part.pyramidRamp2Height = 0;
  }

  const released = main.monumentRemainingBlocks === 0;
  const ramped = [];
  if (options.style === PyramidStyle.stepped && released) {
    for (let index = 0; index < options.partCount; index++) {
      const piece = buildings[root + index];
      if (piece.pyramidRamp1Height !== 0 || piece.pyramidRamp2Height !== 0) {
        piece.pyramidRamp1Height = 0;
        piece.pyramidRamp2Height = 0;
        ramped.push(root + index);
      }
    }
  }
  return { remaining: main.monumentRemainingBlocks, released, ramped };
}
