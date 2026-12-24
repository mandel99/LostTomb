/**
 * Windows of the map editor.
 *
 * Contract for the editor core:
 * - `context.editor.scenario` is the live scenario: `createEditorScenario(sections, state)` of
 *   js/sim/editor/scenario/scenarioState.js, built once when a map is opened. `sections` are the parsed sections
 *   scenario, events, empireObjects, empireRoutes, tradeLimits, resourcePrices and floodplain; `state` is the city state
 *   (year, month, formations, walkers, mummyRevenge and the flood settings are read). Every window writes its fields at
 *   once and `openEditorWindow` calls `scenario.save()` when it closes, so the sections are always ready for saving.
 * - `context.editor.onScenarioChanged?.(id)` runs after a window closed.
 * - `context.editor.onClimateChanged?.()` runs after the climate button, which natively revalidates the water and the
 *   images of the map; the core does that part.
 * - `context.editor.empire` is the state of the empire editor (js/ui/editor/empire/index.js); this module keeps its own
 *   `eventValue` and `laterPharaohs` in `context.editor`.
 *
 * Window ids, what they write, and the window a right click returns to:
 * - `ScenarioDialog` (the City window with the editor dialog): metadata title, climate, enemyKind, briefImage, openPlay
 * - `WindowEditorSettings`: initialRank, initialFunds, bailoutAmount, ratingMilestoneYears, debtInterestRate,
 *   currentPharaoh, playerTitle
 * - `WindowEditorStartYear`: startYear (from the settings)
 * - `WindowEditorFlood`: flood.initialSeason, initialDuration, initialQuality
 * - `WindowEditorAllowedBuildings`: allowedBuildings; reads the resources of the empire
 * - `WindowEditorWinCriteria`: kingdomFixed, openPlayScenarioId, houseGoal, houseLevel, ratingGoals, ratingGoalEnabled,
 *   survivalMode, survivalYears, deadlineMode, deadlineYears, populationGoal, populationGoalEnabled
 * - `WindowEditorMonuments`: goalDefinitionIds, monumentEra, monumentRequiredAmounts, rating goal 2 (from the criteria)
 * - `WindowEditorGods`: godStatus, templeComplexes
 * - `WindowEditorEventList` and `WindowEditorEvent`: scenario.events (requests, invasions, price and demand changes,
 *   disasters and all other events); the event window shows events.selectedEvent
 * - `WindowEditorTradeAmounts`: tradeAmounts of the city selected in the empire editor
 * - `WindowEditorTradePrices`: scenario.prices
 * - `WindowEditorEmpireMap`: the empire editor
 * The number keypad (WindowNumericInput), the lists (WindowSelectList, WindowSelectListAlt) and the warning over the
 * map (WindowEditorEmpireWarning) open from these windows; shared.js and tradeWindows.js export them.
 */
import { scenarioOf } from "./shared.js";
import { openFlood, openGods, openScenarioDialog, openSettings, openStartYear } from "./scenarioWindows.js";
import { openAllowedBuildings, openMonuments, openWinCriteria } from "./goalWindows.js";
import { openEvent, openEventList } from "./eventWindows.js";
import { openTradeAmounts, openTradePrices } from "./tradeWindows.js";

/** Openers by window id. */
const WINDOWS = Object.freeze({
  ScenarioDialog: openScenarioDialog,
  WindowEditorSettings: openSettings,
  WindowEditorStartYear: openStartYear,
  WindowEditorFlood: openFlood,
  WindowEditorAllowedBuildings: openAllowedBuildings,
  WindowEditorWinCriteria: openWinCriteria,
  WindowEditorMonuments: openMonuments,
  WindowEditorGods: openGods,
  WindowEditorEventList: openEventList,
  WindowEditorEvent: openEvent,
  WindowEditorTradeAmounts: openTradeAmounts,
  WindowEditorTradePrices: openTradePrices,
  WindowEditorEmpireMap: async (context) => (await import("../empire/index.js")).openEmpireEditor(context),
});

/** Ids that openEditorWindow opens. */
export const EDITOR_WINDOW_IDS = Object.freeze(Object.keys(WINDOWS));

/**
 * Opens an editor window; a window opened from it returns to it.
 * @param {string} id window id
 * @param {object} context render context with `editor.scenario`
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openEditorWindow(id, context) {
  const open = WINDOWS[id];
  if (!open) throw new Error(`Unknown editor window ${id}`);
  const scenario = scenarioOf(context);
  await open(context, (other) => openEditorWindow(other, context));
  scenario.save();
  context.editor.onScenarioChanged?.(id);
}
