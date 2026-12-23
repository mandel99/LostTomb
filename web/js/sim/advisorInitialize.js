/**
 * City figures the advisors show, brought up to date when the advisor window opens (native AdvisorsInitialize in
 * game/ui/AdvisorInitialize.c): the labor allocation, the finance estimates, the advice reasons, the service coverage, the
 * food totals, the company figures, the ship counts and the explanations of the prosperity and kingdom ratings. The house
 * count of the mission goal is counted by the ratings page itself.
 */
import { estimateTaxes } from "./finance.js";
import { initializeAdvisorFinance } from "./advisorFinance.js";
import { updateAdvisorReasons } from "./advisorReasons.js";
import { runLaborChain } from "./laborActions.js";
import { updateCultureRating, updateServiceCoverage } from "./cultureRatings.js";
import { rebuildFood } from "./food.js";
import { calculateFigures } from "./military/formationFigures.js";
import { recountNavalTypes } from "./military/kingdomService.js";
import { refreshProsperityExplanation, updateKingdomExplanation } from "./ratings.js";

/**
 * Recomputes the figures of the advisors in the native order. A part whose host configuration is missing is left out.
 * @param {Object} state city state
 * @returns {void}
 */
export function initializeAdvisors(state) {
  const { city } = state;
  if (state.laborConfig) runLaborChain(state);
  estimateTaxes(state);
  initializeAdvisorFinance(state);
  updateAdvisorReasons(city);
  if (state.godStatus && state.activeBuildings) updateServiceCoverage(state);
  if (state.foodConfig && state.foodEnabled !== false) rebuildFood(state);
  if (state.formations) calculateFigures(state);
  recountNavalTypes(state);
  if (state.serviceCoverage) updateCultureRating(state);
  refreshProsperityExplanation(state);
  updateKingdomExplanation(city);
}
