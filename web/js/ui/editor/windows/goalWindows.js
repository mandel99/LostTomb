/**
 * Windows of the mission goals: the allowed buildings, the win criteria and the monuments with their burial provisions
 * (native UiScenarioPermissionPanel, ScenarioGoalsDrawLive and ScenarioMonumentDrawLive with their buttons).
 */
import { border, centred, centredNumber, gameText, panel, sprite, text } from "../../advisors/advisorPage.js";
import { familyPopup } from "../../popups.js";
import {
  EDITOR_TEXTS, NumericWidth, chooseItem, continueLine, editNumber, editorWindow, frame, scenarioOf, screenPoint,
  textButton, yearsLine,
} from "./shared.js";
import { FIRST_PERMISSION, PERMISSION_COUNT, togglePermission, withdrawForPopup } from "../../../sim/editor/scenario/permissions.js";
import { PROVISION_RESOURCES, monumentChoices, provisionRefusal, settleMonuments, toggleFlag, toggleTimeGoal } from "../../../sim/editor/scenario/goals.js";
import { resourceAvailable } from "../../../sim/editor/scenario/resources.js";

/** Text groups besides the editor's own. */
const YES_NO = 18;
const RESOURCES = 23;
const HOUSES = 29;
const BUILDINGS = 67;
const MONUMENTS = 198;
const MONUMENT_RATING = 199;
const ERAS = 311;
/** Entry of the group of answers for a resource that cannot be had. */
const NOT_AVAILABLE = 6;
const RESOURCE_ICONS = 713;
/** Houses of the house goal list; the plural names follow the singular ones. */
const HOUSE_COUNT = 20;
const ERA_COUNT = 5;

/** Columns of the buildings window. */
const BUILDING_COLUMNS = Object.freeze([25, 224, 423]);
const BUILDING_ROWS = 16;

/**
 * Allowed buildings.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export function openAllowedBuildings(context) {
  const scenario = scenarioOf(context);
  const allowed = scenario.metadata.allowedBuildings;
  /**
   * Withdraws the buildings that lost their goods, one popup each, as the native does draw by draw.
   * @returns {Promise<void>} resolves when no building is left to withdraw
   */
  const settle = async () => {
    for (let popup = withdrawForPopup(scenario); popup !== 0; popup = withdrawForPopup(scenario)) await familyPopup(context, popup);
  };
  const toggle = async (building) => {
    const popup = togglePermission(scenario, building);
    if (popup !== 0) await familyPopup(context, popup);
    await settle();
  };
  return settle().then(() => editorWindow(({ act }) => [
    panel(16, 32, 38, 26), text(26, 42, gameText(context, EDITOR_TEXTS, 47), "Title"), continueLine(context, 16, 424, 608),
    Array.from({ length: PERMISSION_COUNT }, (_, i) => {
      const building = FIRST_PERMISSION + i;
      const font = allowed[building] !== 0 ? "Black" : "Red";
      // The native click areas of the first column are one row too high; here they are the drawn boxes.
      return textButton(BUILDING_COLUMNS[Math.trunc(i / BUILDING_ROWS)], 82 + 20 * (i % BUILDING_ROWS), 190, 18,
        gameText(context, BUILDINGS, building), 4, act(() => toggle(building)), font);
    }),
  ], { covers: true }));
}

/**
 * Win criteria.
 * @param {object} context render context
 * @param {(id: string) => Promise<void>} open opens another editor window
 * @returns {Promise<void>} resolves when it closes
 */
export function openWinCriteria(context, open) {
  const { metadata } = scenarioOf(context);
  const answer = (flag) => gameText(context, YES_NO, flag);
  const edit = (target, field, width) => () => editNumber(context, target, field, screenPoint(300, 200), width);
  return editorWindow(async ({ act }) => {
    const fixed = metadata.kingdomFixed !== 0;
    const row = (y, entry, [left, onLeft], [right, onRight]) => {
      const label = gameText(context, EDITOR_TEXTS, entry);
      const value = (x, width, shown) => (typeof shown === "number" ? centredNumber(x, y + 9, width, shown)
        : typeof shown === "string" ? centred(x, y + 9, width, shown) : shown);
      return [
        text(66, y + 9, label), value(316, 80, left), frame(316, y, 80, 30, label, act(onLeft)), value(416, 180, right),
        frame(416, y, 180, 30, label, act(onRight)),
      ];
    };
    const goal = (flags, name) => [answer(fixed ? 0 : flags[name]), () => toggleFlag(flags, name)];
    const rating = (index) => [metadata.ratingGoals[index], edit(metadata.ratingGoals, index)];
    const timeGoal = async (y, entry, mode, years) => row(y, entry, [answer(fixed ? 0 : metadata[mode]), () => toggleTimeGoal(metadata, mode)],
      [await yearsLine(context, metadata[years], metadata.startYear, 436, 446, y + 9), edit(metadata, years)]);
    // The native draws the culture answer outside the window when the kingdom is fixed.
    const culture = goal(metadata.ratingGoalEnabled, 1);
    if (fixed) culture[0] = null;
    return [
      panel(16, 32, 38, 28), text(26, 42, gameText(context, EDITOR_TEXTS, 48), "Title"), continueLine(context, 16, 456, 608),
      row(92, 107, [answer(metadata.kingdomFixed), () => toggleFlag(metadata, "kingdomFixed")],
        [metadata.openPlayScenarioId, edit(metadata, "openPlayScenarioId", NumericWidth.Int8)]),
      row(132, 210, [metadata.houseGoal, edit(metadata, "houseGoal")],
        [gameText(context, HOUSES, metadata.houseLevel + (metadata.houseGoal > 1 ? HOUSE_COUNT : 0)), async () => {
          const level = await chooseItem(context, { at: screenPoint(300, 100), group: HOUSES, count: HOUSE_COUNT });
          if (level !== null) metadata.houseLevel = level;
        }]),
      row(172, 50, goal(metadata.ratingGoalEnabled, 0), rating(0)),
      row(212, 51, culture, rating(1)),
      row(252, 52, [[...metadata.goalDefinitionIds].filter((id) => id !== 0).length, () => toggleFlag(metadata.ratingGoalEnabled, 2)],
        [gameText(context, EDITOR_TEXTS, 201), () => open("WindowEditorMonuments")]),
      row(292, 53, goal(metadata.ratingGoalEnabled, 3), rating(3)),
      await timeGoal(332, 54, "survivalMode", "survivalYears"),
      await timeGoal(372, 55, "deadlineMode", "deadlineYears"),
      row(412, 56, goal(metadata, "populationGoalEnabled"), [metadata.populationGoal, edit(metadata, "populationGoal")]),
    ];
  }, { covers: true });
}

/**
 * Monuments of the mission, their era and the burial provisions.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export function openMonuments(context) {
  const scenario = scenarioOf(context);
  const { metadata } = scenario;
  const amounts = metadata.monumentRequiredAmounts;
  const chooseMonument = async (slot) => {
    const items = monumentChoices(scenario, slot);
    const chosen = await chooseItem(context, { at: screenPoint(302, 284), group: MONUMENTS, items, rows: Math.trunc((items.length + 1) / 2) });
    if (chosen !== null) metadata.goalDefinitionIds[slot] = chosen;
  };
  const chooseEra = async () => {
    const era = await chooseItem(context, { at: screenPoint(302, 284), group: ERAS, count: ERA_COUNT, rows: 3 });
    if (era !== null) metadata.monumentEra = era;
  };
  const editProvision = async (resource) => {
    const popup = provisionRefusal(scenario, resource);
    if (popup !== 0) await familyPopup(context, popup);
    else await editNumber(context, amounts, resource, screenPoint(300, 200));
  };
  return editorWindow(async ({ act }) => {
    const { score, burial } = settleMonuments(scenario);
    const provision = async (resource, row) => {
      const y = 29 + 25 * row;
      const name = gameText(context, RESOURCES, resource);
      const available = resourceAvailable(scenario, resource);
      return [
        await sprite(context, RESOURCE_ICONS, resource, 350, y - 4), await sprite(context, RESOURCE_ICONS, resource, 600, y - 4), text(450, y, name),
        text(385, y, available ? `@${amounts[resource]} ` : gameText(context, YES_NO, NOT_AVAILABLE)),
        frame(375, y - 4, 225, 25, name, act(() => editProvision(resource))),
      ];
    };
    return [
      panel(0, 0, 40, 28), continueLine(context, 0, 422, 608),
      [...metadata.goalDefinitionIds].map((id, slot) => textButton(10, 70 + 24 * slot, 270, 20, gameText(context, MONUMENTS, id), 4,
        act(() => chooseMonument(slot)))),
      border(10, 166, 270, 100), centred(10, 190, 270, gameText(context, MONUMENT_RATING, 11)), centredNumber(10, 214, 270, score, "Title"),
      textButton(10, 22, 270, 20, gameText(context, ERAS, metadata.monumentEra), 4, act(chooseEra)),
      burial ? [text(290, 400, gameText(context, EDITOR_TEXTS, 213)), ...await Promise.all(PROVISION_RESOURCES.map(provision))] : null,
    ];
  }, { covers: true });
}
