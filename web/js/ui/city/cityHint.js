/**
 * Mission hint under the city top bar (BriefingSelectTutorialHint in game/ui/BriefingHint.c). The rules pick one
 * text number of group 62 from the mission, the tutorial flags, the active building counts and the monument goal.
 * The text group and the drawing live in cityChrome.js; this module only chooses the entry.
 */
import { BuildingType } from "../../sim/buildMenu.js";

/** Text group of the mission hints (the native TextSelect group). */
export const HINT_GROUP = 62;

/** Building types whose first building ends a hint: the firehouse and the architect of the first mission, the physician
 * and the apothecary of the third. */
const { Firehouse, ArchitectPost, Physician, Apothecary } = BuildingType;

/**
 * Counts the active buildings of a type, treating a missing entry as none.
 * @param {number[]|undefined} active counts indexed by building type
 * @param {number} type building type index
 * @returns {number} active buildings of that type
 */
function activeCount(active, type) {
  return Number(active?.[type] ?? 0);
}

/**
 * Chooses the hint text entry of the mission as BriefingSelectTutorialHint does.
 * @param {object} h hint inputs: scenarioMode (non-zero for custom scenarios), missionId, tutorialFlags (array
 *   indexed by rule), activeBuildings (counts by type), monumentRating, monumentGoal
 * @returns {number|null} text entry of HINT_GROUP, or null when no hint shows
 */
export function tutorialHintEntry(h) {
  if (h.scenarioMode) return null;
  const flags = h.tutorialFlags ?? [];
  const on = (index) => Boolean(flags[index]);
  const active = h.activeBuildings;
  switch (h.missionId) {
    case 0:
      if (on(0) && activeCount(active, Firehouse) < 1) return 17;
      if (on(3) && activeCount(active, ArchitectPost) < 1) return 18;
      if (on(2)) return 20;
      if (on(1)) return 19;
      return 21;
    case 1:
      if (on(5)) return 22;
      if (on(4)) return 23;
      return 24;
    case 2:
      if (on(6) && activeCount(active, Physician) < 1 && activeCount(active, Apothecary) < 1) return 25;
      if (on(9)) return 26;
      if (on(7)) return 27;
      return 28;
    case 3:
      return on(10) ? null : 33;
    case 4:
      if (h.monumentRating === h.monumentGoal) return null;
      if (on(13)) return 32;
      if (on(12)) return 29;
      if (on(11)) return 30;
      return 31;
    default:
      return null;
  }
}

/**
 * Reads the hint inputs from the city state and the briefing goals, then chooses the entry.
 * @param {object} state city state with scenarioMode, activeBuildings and city.monumentRating
 * @param {object} info briefing info with goals.monument.value (the monument goal)
 * @param {number} missionId mission index of the loaded game
 * @param {ArrayLike<number>|undefined} tutorialFlags saved tutorial flags, one byte per rule
 * @returns {number|null} text entry of HINT_GROUP, or null when no hint shows
 */
export function cityHintEntry(state, info, missionId, tutorialFlags) {
  return tutorialHintEntry({
    scenarioMode: state.scenarioMode,
    missionId,
    tutorialFlags: tutorialFlags ?? state.tutorialFlags,
    activeBuildings: state.activeBuildings,
    monumentRating: state.city?.monumentRating,
    monumentGoal: info?.goals?.monument?.value,
  });
}
