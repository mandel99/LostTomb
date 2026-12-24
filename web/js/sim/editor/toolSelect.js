/**
 * Choice of the editor tools (native ui/EditorCityTools.c and the editor rows of ui/CityIngameDispatch.c).
 */
import { BUILD_MENU_TYPES, BuildMenuGroup, BuildingType, EditorTool } from "../buildMenu.js";
import { EditorAction } from "./editorIds.js";
import { setMapField } from "./editorState.js";

/** Popup menu that a sidebar action opens. */
const SUBMENUS = Object.freeze({
  [EditorAction.BrushSize]: BuildMenuGroup.MenuBrushSize, [EditorAction.Water]: BuildMenuGroup.MenuWaterTerrain,
  [EditorAction.EntryExit]: BuildMenuGroup.MenuEntryExit, [EditorAction.InvasionPoint]: BuildMenuGroup.MenuInvasionPoints,
  [EditorAction.Predators]: BuildMenuGroup.MenuPredatorPoints, [EditorAction.Elevation]: BuildMenuGroup.MenuElevation,
  [EditorAction.River]: BuildMenuGroup.MenuRiverEntryExit, [EditorAction.Natives]: BuildMenuGroup.MenuNatives,
  [EditorAction.FishingPoint]: BuildMenuGroup.MenuAnimalPoints, [EditorAction.Rock]: BuildMenuGroup.MenuRocks,
});

/** Construction tool of the actions without a popup menu. */
const TOOLS = Object.freeze({
  [EditorAction.Clear]: EditorTool.Clear, [EditorAction.Trees]: EditorTool.Trees,
  [EditorAction.EarthquakePoint]: EditorTool.EarthquakePoint, [EditorAction.Shrub]: EditorTool.Shrub,
  [EditorAction.Meadow]: EditorTool.Meadow, [EditorAction.Road]: BuildingType.Road,
  [EditorAction.InvasionPoint]: EditorTool.InvasionPoint, [EditorAction.Floodplain]: EditorTool.Floodplain,
});

/** Category and tool of each row of the menus that only choose a tool. */
const ROW_TOOLS = Object.freeze({
  [BuildMenuGroup.MenuWaterTerrain]: [
    [EditorAction.Water, EditorTool.Water], [EditorAction.Floodplain, EditorTool.Floodplain], [EditorAction.Marsh, EditorTool.Marsh],
    [EditorAction.IrrigationDitch, BuildingType.IrrigationDitch],
  ],
  [BuildMenuGroup.MenuEntryExit]: [[EditorAction.EntryPoint, EditorTool.EntryPoint], [EditorAction.ExitPoint, EditorTool.ExitPoint]],
  [BuildMenuGroup.MenuRiverEntryExit]: [[EditorAction.RiverEntry, EditorTool.RiverEntry], [EditorAction.RiverExit, EditorTool.RiverExit]],
  [BuildMenuGroup.MenuNatives]: [
    [EditorAction.NativeHut, BuildingType.NativeHut], [EditorAction.NativeMeeting, BuildingType.NativeMeeting],
    [EditorAction.NativeCrops, BuildingType.NativeCrops],
  ],
  [BuildMenuGroup.MenuElevation]: [
    [EditorAction.RaiseLand, EditorTool.RaiseLand], [EditorAction.LowerLand, EditorTool.LowerLand],
    [EditorAction.AccessRamp, EditorTool.AccessRamp],
  ],
});

/** Last row of each kind in the menu of animal and landing points. */
const LAST_FISHING_ROW = 8;
const LAST_PREDATOR_ROW = 12;
const LAST_PREY_ROW = 16;

/**
 * Popup menu of a sidebar action.
 * @param {number} action EditorAction value
 * @returns {number|null} BuildMenuGroup value, or null when the action chooses its tool at once
 */
export function submenuOf(action) {
  return SUBMENUS[action] ?? null;
}

/**
 * Chooses the tool of a sidebar action that has no popup menu (native EditorCityToolSelect).
 * @param {Object} cells editor tool cells
 * @param {number} action EditorAction value
 * @param {number} current construction tool in hand
 * @returns {number} the new construction tool
 */
export function selectAction(cells, action, current) {
  cells.category = action;
  return TOOLS[action] ?? current;
}

/**
 * Sets category and returns the tool of a pair.
 * @param {Object} cells editor tool cells
 * @param {number} category EditorAction value
 * @param {number} tool construction tool
 * @returns {number} the tool
 */
function choose(cells, category, tool) {
  cells.category = category;
  return tool;
}

/**
 * Handles a row of an editor popup menu.
 * @param {{scenarioMetadata: Object}} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number} menu BuildMenuGroup value
 * @param {number} selection chosen row, from 1
 * @param {number} current construction tool in hand
 * @returns {number} the new construction tool
 */
export function selectMenuRow(state, cells, menu, selection, current) {
  switch (menu) {
    case BuildMenuGroup.MenuBrushSize:
      cells.brushSize = selection - 1;
      return current;
    case BuildMenuGroup.MenuPredatorPoints:
      setMapField(state.scenarioMetadata, "predatorVariant", selection - 1);
      return current;
    case BuildMenuGroup.MenuInvasionPoints:
      cells.invasionPoint = selection;
      return choose(cells, EditorAction.InvasionPoint, EditorTool.InvasionPoint);
    case BuildMenuGroup.MenuAnimalPoints:
      if (selection <= LAST_FISHING_ROW) {
        cells.fishingPoint = selection;
        return choose(cells, EditorAction.FishingPoint, EditorTool.FishingPoint);
      }
      if (selection <= LAST_PREDATOR_ROW) {
        cells.animalPoint = selection - LAST_FISHING_ROW;
        return choose(cells, EditorAction.HerdPoint, EditorTool.HerdPoint);
      }
      if (selection <= LAST_PREY_ROW) {
        cells.animalPoint = selection - LAST_PREDATOR_ROW;
        return choose(cells, EditorAction.PredatorPoint, EditorTool.PredatorPoint);
      }
      cells.landingPoint = selection - LAST_PREY_ROW;
      return choose(cells, EditorAction.LandingPoint, EditorTool.LandingPoint);
    case BuildMenuGroup.MenuRocks: {
      const tool = BUILD_MENU_TYPES[menu][selection - 1];
      const category = { [EditorTool.Dune]: EditorAction.Dune, [EditorTool.MonumentRock]: EditorAction.MonumentRock }[tool];
      return choose(cells, category ?? EditorAction.Rock, tool);
    }
    default: {
      if (menu === BuildMenuGroup.MenuEntryExit) cells.entryPoint = selection;
      const row = ROW_TOOLS[menu]?.[selection - 1];
      return row ? choose(cells, row[0], row[1]) : current;
    }
  }
}

/**
 * Whether a tool is built through the normal construction instead of a brush.
 * @param {number} tool construction tool
 * @returns {boolean} true for the road and the native settlement
 */
export function isConstructionTool(tool) {
  return tool === BuildingType.Road || tool === BuildingType.NativeHut || tool === BuildingType.NativeMeeting || tool === BuildingType.NativeCrops;
}
