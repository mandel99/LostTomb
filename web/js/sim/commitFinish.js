/**
 * Finish label of a construction commit (native ConstructionCommit, label finish, game/building/ConstructionCommit.c).
 * A commit that was refused returns before the label, so nothing here runs for it. The charge and the undo arming of the
 * label are made by each commit function (finance.js processConstruction and undoArming.js finishConstruction).
 */
import { alertHerdsNear } from "./herdUpdate.js";
import { rebuildMonumentSlots } from "./monumentSlots.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting } from "./routingGrids.js";

/**
 * Runs the map part of the finish label: the citizen, noncitizen and wall routing are built again over the whole map
 * (MapRoutingInitializeCitizen, Noncitizen and Walls), the herds near the last tile of the commit are alerted
 * (ConstructionAlertFormations) and the monument slots follow the monuments on the map (MonumentRebuildPlayerSlots).
 * @param {Object} state city state with grids, buildings, walkers and city
 * @param {{x: number, y: number}} lastTile last tile of the commit in map tiles (native lastX and lastY)
 * @returns {void}
 */
export function finishCommitLabel(state, lastTile) {
  if (state.grids?.citizenRouting) {
    buildCitizenRouting(state);
    buildNoncitizenRouting(state);
    buildWallRouting(state);
  }
  alertHerdsNear(state, lastTile.x, lastTile.y);
  rebuildMonumentSlots(state);
}
