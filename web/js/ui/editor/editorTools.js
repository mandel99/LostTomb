/**
 * The construction tools of the map editor for the map view (native EditorCityInput, CityConstructionDrag, ConstructionFinish
 * and ConstructionCancelLive in the editor): a press starts a stroke, the held pointer paints, the release settles or commits.
 */
import { MAP_SIDE, mapTileOfGrid } from "../../render/cityGeometry.js";
import { BuildingType, EditorTool } from "../../sim/buildMenu.js";
import { commitCanal } from "../../sim/canalPlacement.js";
import { canalImageBases } from "../../sim/canalRouting.js";
import { postCityWarning, clearCityWarnings } from "../../sim/cityWarnings.js";
import {
  CREDIT_LIMIT, WARNING_BREEDING_GROUNDS_PROTECTED, WARNING_OUT_OF_CREDIT, footprintCornerOf, placeBuilding,
} from "../../sim/construction.js";
import { dragPreview } from "../../sim/constructionDrag.js";
import { commitRoad } from "../../sim/roadPlacement.js";
import { openPreview, paintPreview, restorePreview } from "../../sim/constructionPreview.js";
import { beginConstructionCommit } from "../../sim/constructionWarnings.js";
import { areaHasEntryPoint } from "../../sim/entryPoints.js";
import { buildFloodDepth } from "../../sim/floodDepth.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting } from "../../sim/routingGrids.js";
import { constructionBegin } from "../../sim/undoArming.js";
import { applyEditorTool } from "../../sim/editor/paintApply.js";
import { refreshSmoothedLand } from "../../sim/editor/terrainRefresh.js";
import { smoothElevation } from "../../sim/editor/terrainTiles.js";
import { isConstructionTool } from "../../sim/editor/toolSelect.js";
import { drawEditorGhost, hasEditorGhost } from "./editorGhost.js";

/** Tools that change the height of the land and settle it at the end of the stroke. */
const LAND_TOOLS = new Set([EditorTool.RaiseLand, EditorTool.LowerLand, EditorTool.AccessRamp]);
/** Pictures of the native settlement: image group and offset. */
const NATIVE_IMAGES = Object.freeze({
  [BuildingType.NativeHut]: { group: 452, offset: 0, varied: true }, [BuildingType.NativeMeeting]: { group: 452, offset: 2 },
  [BuildingType.NativeCrops]: { group: 325, offset: 0 },
});

/**
 * Rebuilds the routing of the whole map after a commit.
 * @param {Object} state city state of the editor
 * @returns {void}
 */
export function rebuildRouting(state) {
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
  buildWallRouting(state);
}

/**
 * Creates the tools.
 * @param {Object} editor the running editor
 * @param {object} editor.context game context
 * @param {Object} editor.state city state
 * @param {Object} editor.cells editor tool cells
 * @param {Object} editor.map city renderer, which holds the map grids
 * @param {Object[]} editor.models building models
 * @param {() => boolean} editor.locked whether a menu or the map settings keep the map from the tools
 * @param {() => void} editor.changed called after the map or a point changed
 * @param {() => void} editor.redraw redraws the map view
 * @param {(tile: {x: number, y: number}) => void} editor.showInfo opens the information about a tile
 * @returns {Object} the tool in hand and the handlers of the map view
 */
export function createEditorTools({ context, state, cells, map, models, locked, changed, redraw, showInfo }) {
  let from = null;
  let to = null;
  let immediate = false;
  let painted = null;
  let paintedAt = "";
  let preview = null;

  /**
   * Map tile of a grid tile.
   * @param {{x: number, y: number}} tile grid tile
   * @returns {{x: number, y: number}} the map tile
   */
  const mapTile = (tile) => mapTileOfGrid(tile.x, tile.y, state.gridStart);

  /**
   * Ends the stroke without a commit; a road preview leaves the map.
   * @returns {void}
   */
  const drop = () => {
    restorePreview(painted, map);
    painted = null;
    preview = null;
    from = null;
    to = null;
    paintedAt = "";
  };

  /**
   * Places the road, the native building or the ditch of the stroke.
   * @param {{x: number, y: number}} pressed pressed grid tile
   * @param {{x: number, y: number}} pointer grid tile under the pointer
   * @param {Object|null} route road preview of the stroke
   * @returns {boolean} true when something was built
   */
  const build = (pressed, pointer, route) => {
    if (tools.type === BuildingType.Road) return route !== null && commitRoad(map, state, context, pressed, pointer, models) !== null;
    if (tools.type === BuildingType.IrrigationDitch) {
      map.imageBases ??= canalImageBases(context);
      return commitCanal(map, state, context, pressed, pointer, models) !== null;
    }
    const { group, offset, varied } = NATIVE_IMAGES[tools.type];
    const corner = footprintCornerOf(tools.type, pointer, map.viewTurn);
    const random = varied ? (map.random[corner.y * MAP_SIDE + corner.x] ?? 0) & 1 : 0;
    const image = (map.groupRuntimeId(group) ?? 0) + offset + random;
    return placeBuilding(map, state, tools.type, corner.x, corner.y, { ...models, [tools.type]: { ...models[tools.type], image } }, pressed, pointer).ok;
  };

  const tools = {
    /** Construction tool in hand, or null. */
    type: null,
    /** Grid tile under the pointer. */
    pointerTile: null,
    /**
     * Takes a tool; the stroke under way ends.
     * @param {number|null} type construction tool
     * @returns {void}
     */
    start: (type) => {
      drop();
      tools.type = type;
      state.buildingTool = type ?? 0;
      state.buildRotation = 0;
      redraw();
    },
    /**
     * Notes whether Ctrl is held, which settles painted water at once.
     * @param {boolean} held state of the key
     * @returns {void}
     */
    setImmediate: (held) => { immediate = held; },
    /** Whether a stroke is under way. */
    dragging: () => from !== null,
    drawing: () => tools.type !== null && !locked(),
    dragTool: () => tools.type !== null,
    hover: (tile) => {
      tools.pointerTile = tile ?? null;
      if (hasEditorGhost(tools.type)) redraw();
    },
    tap: (tile) => {
      if (!tile || locked() || tools.type === null) return undefined;
      tools.dragStart(tile);
      const done = tools.dragEnd(tile);
      return done;
    },
    dragStart: (tile) => {
      if (!tile || locked() || !constructionBegin(state, tools.type)) return;
      from = tile;
      to = tile;
      paintedAt = "";
      const at = mapTile(tile);
      cells.selectedElevation = map.elevation[state.gridStart + at.y * MAP_SIDE + at.x] ?? 0;
      if (tools.type === BuildingType.Road) painted = openPreview(state.undoTimer?.saved ?? null);
      tools.dragMove(tile);
    },
    dragMove: (tile) => {
      if (!from || !tile) return;
      to = tile;
      tools.pointerTile = tile;
      const key = `${tile.x},${tile.y},${immediate}`;
      if (paintedAt === key) return;
      paintedAt = key;
      if (tools.type === BuildingType.Road) {
        restorePreview(painted, map);
        map.imageBases ??= canalImageBases(context);
        preview = dragPreview(map, state, tools.type, from.x, from.y, tile.x, tile.y, models);
        paintPreview(painted, state, map, tools.type, from, tile, { models, context });
      } else if (!isConstructionTool(tools.type) && tools.type !== BuildingType.IrrigationDitch) {
        const at = mapTile(tile);
        applyEditorTool(state, cells, tools.type, at.x, at.y, immediate);
        changed();
      }
      redraw();
    },
    dragEnd: (tile) => {
      if (!from) return undefined;
      tools.dragMove(tile);
      const pressed = from;
      const pointer = to;
      const route = preview;
      drop();
      buildFloodDepth(state);
      let done = true;
      if (LAND_TOOLS.has(tools.type)) {
        smoothElevation(map, state.mapWidth, state.mapHeight);
        refreshSmoothedLand(state);
      } else {
        beginConstructionCommit(state);
        if (isConstructionTool(tools.type) || tools.type === BuildingType.IrrigationDitch) done = build(pressed, pointer, route);
        else {
          // The original also takes a building record of the tool's number here, which nothing draws or saves; it is not made.
          const at = mapTile(pressed);
          if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT) postCityWarning(state, WARNING_OUT_OF_CREDIT);
          else if (areaHasEntryPoint(state.scenarioEntries, at.x, at.y, at.x, at.y)) postCityWarning(state, WARNING_BREEDING_GROUNDS_PROTECTED);
        }
        rebuildRouting(state);
      }
      changed();
      redraw();
      return done;
    },
    dragCancel: () => {
      drop();
      redraw();
    },
    /**
     * Right click: leaves the tool; without one it shows the information about the tile.
     * @param {{x: number, y: number}|null} tile grid tile under the pointer
     * @returns {void}
     */
    rightClick: (tile) => {
      if (locked()) return;
      if (tools.type === null) return void (tile && showInfo(tile));
      clearCityWarnings(state);
      tools.start(null);
    },
    /** Two fingers tapped together are the right mouse button. */
    twoFingerTap(tile) { this.rightClick(tile); },
    /**
     * Draws the preview of the tool.
     * @param {CanvasRenderingContext2D} ctx target context
     * @param {Object} renderer city renderer
     * @returns {void}
     */
    drawGhost: (ctx, renderer) => {
      if (!locked()) drawEditorGhost(ctx, renderer, state, cells, tools.type, tools.pointerTile);
    },
  };
  return tools;
}
