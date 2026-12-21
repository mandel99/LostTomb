/**
 * Finance estimates of the advisor window: the expense copy fields, the income and expense totals, the projected
 * balance and the provisional tribute. Original owners: game/city/AdvisorFinance.c (CityFinanceEstimateWages,
 * CityFinanceEstimateInterest, CityFinanceEstimateSalary, CityFinanceCalculateTotals, CityFinanceCalculateTribute)
 * over game/simulation/FinanceCalendar.c (FinanceEstimateWages, FinanceEstimateInterest, FinanceEstimateSalary,
 * FinanceCalculateTotals). The native code runs them when an advisor opens (AdvisorsInitialize), after a tax, wage,
 * salary or donation change and in the debt bailout.
 */
/** Months per year used by the payroll forecast. */
const MONTHS_PER_YEAR = 12;

/**
 * Provisional tribute of the year (FinanceCalculateTribute). The native code publishes the intermediate amount
 * through a volatile store and clears it on every path, so the value left is zero.
 * @param {Object} city city record with provisionalTribute
 * @returns {void}
 */
export function calculateProvisionalTribute(city) {
  city.provisionalTribute = 0;
}

/**
 * Copies the wages of the year to the expense copy field and projects the payroll to the end of the year
 * (CityFinanceEstimateWages over FinanceEstimateWages).
 * @param {Object} state city state with the month and city
 * @returns {void}
 */
export function estimateWages(state) {
  const city = state.city;
  const product = Math.imul(city.laborEmployed, city.wageRate) >>> 0;
  const monthly = Math.trunc(Math.trunc((product | 0) / 10) / MONTHS_PER_YEAR) >>> 0;
  city.wagesExpenseCurrentYear = city.wagesCurrentYear >>> 0;
  city.wagesForecast = (Math.imul(MONTHS_PER_YEAR - state.month, monthly) + city.wagesCurrentYear) >>> 0;
}

/**
 * Copies the interest of the year to the expense copy field (CityFinanceEstimateInterest; the group query of the
 * selected temple complex has no effect on the result).
 * @param {Object} state city state
 * @returns {void}
 */
export function estimateInterest(state) {
  state.city.interestExpenseCurrentYear = state.city.interestCurrentYear >>> 0;
}

/**
 * Copies the salary paid to the expense copy field (CityFinanceEstimateSalary over FinanceEstimateSalary).
 * @param {Object} state city state
 * @returns {void}
 */
export function estimateSalary(state) {
  state.city.salaryExpenseCurrentYear = state.city.salaryCurrentYear >>> 0;
}

/**
 * Sums the income and expense components of the year and projects the balance (CityFinanceCalculateTotals).
 * @param {Object} state city state
 * @returns {void}
 */
export function calculateFinanceTotals(state) {
  const city = state.city;
  const income = [city.goldIncomeCurrentYear, city.carriedIncomeCurrentYear, city.taxesCurrentYear, city.tradeIncomeCurrentYear];
  const expense = [city.specialExpensesCurrentYear, city.sundriesCurrentYear, city.salaryExpenseCurrentYear,
    city.interestExpenseCurrentYear, city.constructionCurrentYear, city.wagesExpenseCurrentYear, city.tradeExpenseCurrentYear];
  const incomeTotal = income.reduce((sum, value) => (sum + (value >>> 0)) >>> 0, 0);
  const expenseTotal = expense.reduce((sum, value) => (sum + (value >>> 0)) >>> 0, 0);
  city.incomeCurrentYear = incomeTotal;
  city.expensesCurrentYear = expenseTotal;
  city.netPreviousYear = ((city.incomePreviousYear >>> 0) - (city.expensesPreviousYear >>> 0)) | 0;
  city.netCurrentYear = (incomeTotal - expenseTotal) | 0;
  city.balanceCurrentYear = ((city.treasuryCopy | 0) + city.netCurrentYear) | 0;
}

/**
 * Runs the finance totals and then the provisional tribute (the pair every native finance change calls).
 * @param {Object} state city state
 * @returns {void}
 */
export function refreshFinanceTotals(state) {
  calculateFinanceTotals(state);
  calculateProvisionalTribute(state.city);
}

/**
 * Finance part of AdvisorsInitialize after the tax estimate: the three expense copies, the totals and the tribute.
 * @param {Object} state city state
 * @returns {void}
 */
export function initializeAdvisorFinance(state) {
  estimateWages(state);
  estimateInterest(state);
  estimateSalary(state);
  refreshFinanceTotals(state);
}
