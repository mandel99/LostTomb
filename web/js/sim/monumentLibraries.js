/**
 * Sprite libraries of the monuments that a loaded city shows (native ConstructionLoad: the sphinx and obelisk cases of
 * BuildingConstructionAddToMap run for every saved building and load the stage libraries into their slots).
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { loadSphinxStageLibraries } from "./sphinxWork.js";
import { obeliskUpdateImage } from "./obeliskWork.js";

/**
 * Loads the stage libraries of the saved sphinx and obelisks into their picture slots.
 * @param {Object} context game context with runtimeImages and imageTags
 * @param {Object} state city state with buildings and city.sphinxStage
 * @returns {void}
 */
export function loadSavedMonumentLibraries(context, state) {
  let sphinx = false;
  for (const record of state.buildings ?? []) {
    if (!record || record.state !== BuildingState.InUse) continue;
    if (record.buildingType === BuildingType.Sphinx) sphinx = true;
    else if (record.buildingType === BuildingType.SmallObelisk || record.buildingType === BuildingType.LargeObelisk) {
      state.spriteSlotContext = context;
      obeliskUpdateImage(state, record.id);
    }
  }
  if (sphinx) loadSphinxStageLibraries(context, state.city?.sphinxStage ?? 0);
}
