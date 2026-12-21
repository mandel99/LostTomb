/**
 * Undo timer of the last player construction (TickStepUndoTimer, every tick before the city phases).
 * Original owner: game/map/TerrainUpdatesLive.c (MapUpdateUndoTimer), run by game/platform/WindowsSimulation.c
 * (NativeUndo) at the start of SimulationTickRun.
 * The timer lives on state.undoTimer: the mode flag (native buildingUndo available cell, also read by the allocator)
 * and the ready flag (native undoReady cell), the ticks left, the construction kind, the building ids and their
 * snapshots (gridOffset and buildingType per id), the redraw flag and the earthquake flag. The timer is armed by
 * undoArming.js (construction begin, capture and finish); without a state.undoTimer the step does nothing.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";

/** Construction kinds whose undo timer only counts down and never cancels on the building checks. */
const TIMER_ONLY_KINDS = new Set([
  BuildingType.ClearLand, BuildingType.IrrigationDitch, BuildingType.Road, BuildingType.MudWall,
  BuildingType.BrickWall, BuildingType.Wall, BuildingType.SmallBridge, BuildingType.LargeBridge,
  BuildingType.Plaza, BuildingType.Gardens,
]);

/**
 * Cancels the undo: the timer is inactive, the redraw is requested and the stored ids and snapshots are cleared.
 * @param {Object} undo undo timer record
 */
function cancelUndo(undo) {
  undo.mode = 0;
  undo.redraw = 1;
}

/**
 * Clears the stored ids and snapshots of the undo (the native memory fill of the expired timer).
 * @param {Object} undo undo timer record
 */
function clearUndoRecords(undo) {
  undo.ids.fill(0);
  undo.snapshot.fill(null);
}

/**
 * Tells whether one stored building no longer matches its snapshot: it is being undone, rubble, deleted by the game,
 * or its grid position or type changed.
 * @param {Object} building the building record of the stored id
 * @param {{gridOffset: number, buildingType: number}} snap the snapshot of the id
 * @returns {boolean} true when the undo must be cancelled
 */
function snapshotChanged(building, snap) {
  return building.state === BuildingState.Undo || building.state === BuildingState.Rubble
    || building.state === BuildingState.DeletedByGame || building.gridOffset !== snap.gridOffset
    || building.buildingType !== snap.buildingType;
}

/**
 * Runs one tick of the undo timer (MapUpdateUndoTimer). An armed timer with ticks left counts down; it cancels when
 * the ticks run out, an earthquake is active, a stored building is gone or changed, or a crude hut was populated.
 * Kinds in TIMER_ONLY_KINDS count down without the building checks.
 * @param {Object} state city state; state.undoTimer holds the timer (see the module header)
 * @returns {void}
 */
export function updateUndoTimer(state) {
  const undo = state.undoTimer;
  if (!undo || undo.mode !== 1 || undo.ready !== 1) return;
  if (undo.ticks <= 0 || undo.earthquake) {
    cancelUndo(undo);
    clearUndoRecords(undo);
    return;
  }
  undo.ticks -= 1;
  if (TIMER_ONLY_KINDS.has(undo.kind)) return;
  const count = undo.count;
  if (count <= 0) {
    cancelUndo(undo);
    return;
  }
  if (undo.kind === BuildingType.HouseCrudeHut) {
    for (let i = 0; i < count; i += 1) {
      if (undo.ids[i] && state.buildings[undo.ids[i]].housePopulation) {
        cancelUndo(undo);
        return;
      }
    }
  }
  for (let i = 0; i < count; i += 1) {
    if (!undo.ids[i]) continue;
    if (snapshotChanged(state.buildings[undo.ids[i]], undo.snapshot[i])) {
      cancelUndo(undo);
      return;
    }
  }
}
