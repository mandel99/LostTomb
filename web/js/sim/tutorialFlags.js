/**
 * Tutorial flags of the city: one byte per tutorial rule in state.tutorialFlags. Setting a flag posts the rule's message
 * as a popup (native TutorialSetFlag), and the build menu reads the flags when it unlocks the tutorial buildings.
 * The checks of a flag need the mission of the city to match the rule's mission threshold and the city to be a
 * standard scenario (the native advisorOverride is the custom-scenario flag).
 * Original owners: game/scenario/TutorialComplete.c (TutorialSetFlag), game/scenario/MissionSceneProgram.c (the
 * tutorialRules table, whose message ids are listed in TUTORIAL_MESSAGES), game/commerce/WarehouseTrade.c (CheckTutorial).
 * Inputs: state.tutorialFlags, state.missionId, state.scenarioMode and state.cityMessages (optional; without it the
 * flag is set silently).
 */
import { publish } from "./cityMessages.js";
import { TUTORIAL_RULES } from "./buildMenu.js";

/** Rule index of the plague tutorial (native TutorialPlague). */
export const TUTORIAL_PLAGUE = 6;
/** Rule index of the pottery stored tutorial (native TutorialPotteryStored). */
export const TUTORIAL_POTTERY_STORED = 9;
/** Rule index of the beer stored tutorial (native TutorialBeerStored). */
export const TUTORIAL_BEER_STORED = 10;
/** Rule index of the scribe tutorial, which the bricks tutorial needs first (native TutorialScribe). */
export const TUTORIAL_SCRIBE = 12;
/** Rule index of the bricks stored tutorial (native TutorialBricksStored). */
export const TUTORIAL_BRICKS_STORED = 13;

/**
 * Message id of each tutorial rule (native tutorialRules[index].message, MessageIds.h), by rule index. The ids are in
 * the order of the rules: fire, food, clean water, collapsed building, gods, entertainment, healthcare, industry,
 * requests, municipal structures, finances, education, trade, monuments, world map, housing and roads, gold and crime,
 * farming, developing culture, getting started, soldiers and forts, edge of water, bricks, luxury goods, jewelry,
 * innovations.
 */
export const TUTORIAL_MESSAGES = Object.freeze([
  252, 239, 255, 253, 258, 240, 250, 259, 251, 256, 310, 254, 260, 283, 282, 249, 241, 242, 243, 244, 245, 246, 247,
  248, 284, 285,
]);

/**
 * Whether a standard city is at the mission of a tutorial rule and the rule's flag is still unset (the first checks
 * of CheckTutorial and HousePlagueClear).
 * @param {Object} state city state with missionId, scenarioMode and tutorialFlags
 * @param {number} flag tutorial rule index
 * @returns {boolean} true when the rule can be set now
 */
export function tutorialIsDue(state, flag) {
  if (state.scenarioMode) return false;
  if ((state.missionId ?? 0) !== TUTORIAL_RULES[flag].missionThreshold) return false;
  return !(state.tutorialFlags?.[flag]);
}

/**
 * Sets a tutorial flag and posts its message as a popup (native TutorialSetFlag). The flag stays set when the message
 * table is full.
 * @param {Object} state city state with tutorialFlags and the optional cityMessages table
 * @param {number} flag tutorial rule index
 * @returns {void}
 */
export function setTutorialFlag(state, flag) {
  if (!Array.isArray(state.tutorialFlags)) state.tutorialFlags = [];
  state.tutorialFlags[flag] = 1;
  if (state.cityMessages) publish(state, TUTORIAL_MESSAGES[flag], { forcePopup: true });
}

/**
 * Sets a stored-goods tutorial when the mission, the prerequisite flag and the stock are right (native CheckTutorial).
 * @param {Object} state city state with missionId, scenarioMode and tutorialFlags
 * @param {number} flag tutorial rule index
 * @param {number} prerequisite rule index that must be set first, or 0 for none
 * @param {ArrayLike<number>} stored city stock per resource id (city.resourcesStored)
 * @param {number} resource resource id of the stock that is checked
 * @param {number} minimum stock that the city must hold
 * @returns {boolean} true when the flag was set now
 */
export function checkStoredTutorial(state, flag, prerequisite, stored, resource, minimum) {
  if (!tutorialIsDue(state, flag)) return false;
  if (prerequisite !== 0 && !state.tutorialFlags?.[prerequisite]) return false;
  if ((stored[resource] ?? 0) < minimum) return false;
  setTutorialFlag(state, flag);
  return true;
}
