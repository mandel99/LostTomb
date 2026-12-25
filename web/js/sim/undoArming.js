/**
 * Arming of the construction undo: the map backup at the start of a construction, the capture of each building the
 * construction creates or deletes, and the finish that starts the undo ticks. Original owners:
 * game/building/ConstructionUndo.c (ConstructionBackupMap), game/map/PyramidSurface.c (MapBuildingUndoCapture) and
 * game/ui/WindowStateActions.c (GameUndoFinishBuild).
 * The record is state.undoTimer: ready (native undoReady), mode (native buildingUndo available cell), ticks, cursor (the
 * cost of the last commit), count, ids (525 entries), snapshot (a copy of each captured record), kind (the construction
 * tool), redraw and earthquake. The ticks run in undoTimer.js and the id list is read by the allocator
 * (buildingAllocator.js undoIdsOf). The copies of the terrain, image and byte grids that ConstructionBackupMap also
 * makes are kept in undo.saved (images, terrain, canalWater, footprints, edges and tileDirection, the native canal
 * water, footprint, edge and sprite byte grids), and undo.costs holds the 36 resource costs of the construction; the
 * undo restore (undoRestore.js) reads them.
 */
import { BuildingState, copyRecord } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";

/** Entries of the undo id table (native 525 words). */
export const UNDO_ID_SLOTS = 525;
/** Building record slots scanned by the backup (native ids 1 to 3999). */
const RECORD_SLOTS = 4000;
/** Resource cost entries of a construction (native 36 DWORDs). */
const RESOURCE_SLOTS = 36;
/** Grids that the backup copies (the renderer grid names of the native image, terrain and four byte grids). */
const SAVED_GRIDS = Object.freeze(["images", "terrain", "canalWater", "footprints", "edges", "tileDirection"]);
/** Ticks the undo stays available after a construction (native GameUndoFinishBuild writes 500). */
export const UNDO_TICKS = 500;

/**
 * Returns the undo record of the state, creating the empty one on first use.
 * @param {Object} state city state
 * @returns {Object} the record state.undoTimer
 */
export function undoRecordOf(state) {
  state.undoTimer ??= {
    ready: 0, mode: 0, ticks: 0, cursor: 0, count: 0, kind: 0, redraw: 0, earthquake: 0,
    ids: new Array(UNDO_ID_SLOTS).fill(0), snapshot: new Array(UNDO_ID_SLOTS).fill(null),
    costs: new Array(RESOURCE_SLOTS).fill(0), saved: null,
  };
  return state.undoTimer;
}

/**
 * Starts the undo of a construction (ConstructionBackupMap): the ready flag, ticks, cursor and count are cleared, the
 * mode flag is set, the id list and snapshots are emptied, then every record is scanned: a record in the undo state
 * clears the mode flag and ends the backup, a record deleted by the player clears the mode flag only.
 * @param {Object} state city state with buildings
 * @param {number} tool the construction tool (building type) of the new construction
 * @returns {boolean} false when a record in the undo state was found (the construction does not start)
 */
export function backupConstruction(state, tool) {
  const undo = undoRecordOf(state);
  undo.ready = 0;
  undo.mode = 1;
  undo.ticks = 0;
  undo.cursor = 0;
  undo.count = 0;
  undo.kind = tool;
  undo.ids.fill(0);
  undo.snapshot.fill(null);
  undo.costs = new Array(RESOURCE_SLOTS).fill(0);
  for (let id = 1; id < RECORD_SLOTS; id += 1) {
    const recordState = state.buildings[id]?.state ?? BuildingState.Unused;
    if (recordState === BuildingState.Undo) {
      undo.mode = 0;
      return false;
    }
    if (recordState === BuildingState.DeletedByPlayer) undo.mode = 0;
  }
  undo.saved = saveGrids(state.grids);
  return true;
}

/**
 * Gate of ConstructionBegin (game/ui/ConstructionInput.c): the undo backup runs for every tool except a ferry landing
 * with no ferry link under way, which starts the drag without a backup.
 * @param {Object} state city state with buildings and ferryLink
 * @param {number} tool the construction tool (building type) of the press
 * @returns {boolean} true when the construction starts (the backup succeeded or was skipped)
 */
export function constructionBegin(state, tool) {
  const ferryState = state.ferryLink?.ferryState ?? 0;
  if (ferryState === 0 && tool === BuildingType.FerryLanding) return true;
  return backupConstruction(state, tool);
}

/**
 * Copies the grids that the undo restore needs (the native copy of the live image, terrain and four byte grids to
 * their undo owners). A grid that the city does not hold is left out.
 * @param {Object|undefined} grids city grids (the map renderer)
 * @returns {Object|null} copies by grid name, null without grids
 */
function saveGrids(grids) {
  if (!grids) return null;
  const saved = {};
  for (const name of SAVED_GRIDS) if (grids[name]) saved[name] = grids[name].slice();
  return saved;
}

/**
 * Records a building in the undo list (MapBuildingUndoCapture): the used entries are counted, an id that is already in
 * the list is left alone, else the first empty entry takes the id and a copy of the record. A full list clears the
 * mode flag.
 * @param {Object} state city state with buildings
 * @param {number} id building record id
 * @returns {boolean} true when the id was added
 */
export function captureUndoBuilding(state, id) {
  if (id <= 0) return false;
  const undo = undoRecordOf(state);
  let count = 0;
  let found = false;
  for (let i = 0; i < UNDO_ID_SLOTS; i += 1) {
    const value = undo.ids[i];
    if (value) count += 1;
    if (value === id) found = true;
  }
  undo.count = count;
  if (found) return false;
  for (let i = 0; i < UNDO_ID_SLOTS; i += 1) {
    if (undo.ids[i]) continue;
    undo.count = count + 1;
    undo.snapshot[i] = copyRecord(state.buildings[id]);
    undo.ids[i] = id;
    return true;
  }
  undo.mode = 0;
  return false;
}

/**
 * Releases the buildings that a demolition pass or the last commit marked for removal (native
 * MapUndoReleaseReservations): every captured id that is deleted by the player is in use again and loses its demolition
 * mark, and the undo list is emptied. A record that was created or mothballed before it was marked comes back in use,
 * as in the exe.
 * @param {Object} state city state with buildings and undoTimer
 * @returns {void}
 */
export function releaseUndoReservations(state) {
  const undo = state.undoTimer;
  if (!undo) return;
  for (let i = 0; i < (undo.count | 0); i++) {
    const id = undo.ids[i];
    if (!id) continue;
    const b = state.buildings[id];
    if (!b) continue;
    if (b.state === BuildingState.DeletedByPlayer) b.state = BuildingState.InUse;
    b.demolitionMarked = 0;
  }
  undo.count = 0;
  undo.ids.fill(0);
  undo.snapshot.fill(null);
}

/**
 * Ends a construction commit (GameUndoFinishBuild): the undo is ready for 500 ticks, the cursor holds the cost of the
 * commit and a redraw is requested. The native caller skips the triumphal arch and clear land.
 * @param {Object} state city state
 * @param {number} cost cost of the commit
 * @returns {void}
 */
export function finishConstruction(state, cost) {
  const undo = undoRecordOf(state);
  undo.ready = 1;
  undo.ticks = UNDO_TICKS;
  undo.cursor = cost;
  undo.redraw = 1;
}
