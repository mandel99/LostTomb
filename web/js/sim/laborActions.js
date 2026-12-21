/**
 * Player actions of the labor advisor (native LaborAdvisorOpenPriority, LaborAdvisorSetPriority and
 * LaborAdvisorChangeWages in game/ui/WindowStateActions.c, and CityFinanceEstimateWages / FinanceEstimateWages
 * for the wage forecast). The priorities are stored on the city's labor category records; each change runs the
 * same allocation chain as the native (allocate, shares, assign).
 */
import { rebuildLaborDemand, allocateLaborCategories, rebuildBuildingShares, assignBuildingWorkers } from "./labor.js";

/** Number of labor category records on the city and the ranked ones (the first nine take a priority). */
const CATEGORY_COUNT = 10;
const RANKED_COUNT = 9;
/** Highest wage rate the player can set (native clamp). */
const WAGE_MAX = 100;
/** Months per year, the divisor of the monthly payroll. */
const MONTHS_PER_YEAR = 12;

/**
 * Number of ranked categories that already hold a priority.
 * @param {Object} city city state with laborCategories
 * @returns {number} count of categories whose priority is above zero
 */
function usedPriorities(city) {
  return city.laborCategories.slice(0, CATEGORY_COUNT).filter((category) => category.priority > 0).length;
}

/**
 * Opens the priority popup for a category (native LaborAdvisorOpenPriority). The popup offers the priorities
 * 1 to `limit`; a category without a priority may take the next free rank.
 * @param {Object} state city state with the city labor categories
 * @param {number} category category index from 0
 * @returns {{category:number, limit:number}} the popup state
 */
export function openLaborPriority(state, category) {
  const used = usedPriorities(state.city);
  let limit = used;
  if (used < RANKED_COUNT && state.city.laborCategories[category].priority === 0) limit = used + 1;
  return { category, limit };
}

/**
 * Sets the priority of a category and renumbers the ranked categories (native LaborAdvisorSetPriority). A value of
 * zero removes the priority. Ties are resolved by the direction of the change, as the native bubble pass does.
 * Then the labor allocation chain runs again.
 * @param {Object} state city state with laborConfig
 * @param {number} category category index from 0
 * @param {number} value new priority, 0 for none
 */
export function setLaborPriority(state, category, value) {
  const records = state.city.laborCategories;
  const old = records[category].priority;
  if (old === value) return;
  let direction;
  if (old === 0 && value !== 0) direction = 1;
  else if (old !== 0 && value === 0) direction = -1;
  else direction = old >= value ? 1 : -1;
  records[category].priority = value;
  const order = Array.from({ length: RANKED_COUNT }, (_, i) => i);
  for (let pass = 0; pass < RANKED_COUNT; pass += 1) {
    for (let i = 1; i < RANKED_COUNT; i += 1) {
      const current = order[i];
      const previous = order[i - 1];
      const currentPriority = records[current].priority;
      if (currentPriority === 0) continue;
      const previousPriority = records[previous].priority;
      let swap = previousPriority === 0 || previousPriority > currentPriority;
      if (previousPriority === currentPriority) {
        swap = (category === current && direction === 1) || (category === previous && direction === -1);
      }
      if (swap) {
        order[i - 1] = current;
        order[i] = previous;
      }
    }
  }
  for (let i = 0; i < RANKED_COUNT; i += 1) {
    if (records[order[i]].priority !== 0) records[order[i]].priority = i + 1;
  }
  runLaborChain(state);
}

/**
 * Runs the labor chain after a priority change (native allocate, shares, no-op, no-op, assign).
 * @param {Object} state city state with laborConfig
 */
function runLaborChain(state) {
  rebuildLaborDemand(state);
  allocateLaborCategories(state);
  rebuildBuildingShares(state);
  assignBuildingWorkers(state);
  state.laborCategories.forEach((category, index) => {
    const record = state.city.laborCategories[index];
    if (!record) return;
    record.demand = category.demand;
    record.allocated = category.allocated;
  });
}

/**
 * Recalculates the payroll forecast of the year (FinanceEstimateWages): the monthly payroll of the employed workers
 * for the remaining months, plus the wages already paid this year. The previous-year wage total takes the current one.
 * @param {Object} state city state with the month
 */
export function estimateWages(state) {
  const city = state.city;
  const product = Math.imul(city.laborEmployed, city.wageRate) >>> 0;
  const monthly = Math.trunc(Math.trunc((product | 0) / 10) / MONTHS_PER_YEAR) >>> 0;
  city.wagesPreviousYear = city.wagesCurrentYear;
  city.wagesForecast = ((MONTHS_PER_YEAR - state.month) * monthly + city.wagesCurrentYear) >>> 0;
}

/**
 * Raises or lowers the wage rate by one step, clamped to 0 to 100 (native LaborAdvisorChangeWages), and refreshes
 * the payroll forecast.
 * @param {Object} state city state
 * @param {number} step +1 to raise, -1 to lower
 */
export function changeWageRate(state, step) {
  const city = state.city;
  city.wageRate = Math.min(WAGE_MAX, Math.max(0, city.wageRate + step));
  estimateWages(state);
}
