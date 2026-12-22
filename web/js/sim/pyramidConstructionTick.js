/**
 * Pyramid construction step of the god's speedup (native PyramidConstructionTick in game/monuments/PyramidConstruction.c,
 * run by TickStepPyramids while the speedup is active). Every in-use pyramid takes one step: a monument in its block
 * phase lays one block on the first part of its sorted frontier (PyramidAddBlock), raises that part's ramp and redraws
 * it, or places its next complex temple piece when no frontier part is left; a monument still preparing its site levels
 * one corner (or starts the block phase) and the citizen routing is rebuilt.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { pyramidPartCount } from "./pyramidPlacement.js";
import { stepPyramidPrep } from "./pyramidPrep.js";
import { pyramidLevelHooks, updatePyramidPart } from "./pyramidImages.js";
import { collectWorkPieces, sortWorkList } from "./pyramidWorkerSelection.js";
import { advancePyramidBlock } from "./pyramidWork.js";
import { pyramidAvailableWorkerSlot, buildPyramidRamp } from "./pyramidCrew.js";
import { pyramidReleaseEntryTile } from "./demolitionParts.js";
import { placeComplexTemple } from "./pyramidTempleWork.js";
import { blockArithmetic } from "./monumentBuilders.js";
import { buildCitizenRouting } from "./routingGrids.js";

/**
 * Lays one block on a part (native PyramidAddBlock): the block arithmetic, and the entry tile release after the last
 * block of the monument.
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {number} partId part that receives the block
 * @returns {void}
 */
function addBlock(state, partId) {
  const root = partId - state.buildings[partId].subtype;
  const advanced = advancePyramidBlock(state.buildings, partId, blockArithmetic(state, state.buildings[root]));
  if (advanced.released) pyramidReleaseEntryTile(state, root);
}

/**
 * Runs one speedup step for every pyramid of the city (native PyramidConstructionTick).
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @returns {void}
 */
export function stepPyramidConstruction(state) {
  const buildings = state.buildings ?? [];
  const style = state.pyramidStyle ?? 0;
  for (let id = 1; id < buildings.length; id++) {
    const root = buildings[id];
    if (!root || root.state !== BuildingState.InUse || root.buildingType !== BuildingType.Pyramid) continue;
    if (root.pyramidWorkPhase <= 1) {
      const frontier = collectWorkPieces(state, id);
      sortWorkList(state, frontier);
      if (frontier.length < 1) {
        placeComplexTemple(state, root);
      } else {
        const part = frontier[0];
        addBlock(state, part);
        if (pyramidAvailableWorkerSlot(buildings, part, style) !== 0) {
          buildPyramidRamp(buildings, part, style, (piece) => updatePyramidPart(state, piece));
        }
        updatePyramidPart(state, part);
      }
    } else {
      stepPyramidPrep(buildings, id, style, (corner) => pyramidLevelHooks(state, corner));
      if (state.grids) buildCitizenRouting(state);
    }
    id += Math.max(1, pyramidPartCount(style, root.pyramidSizeVariant)) - 1;
  }
}
