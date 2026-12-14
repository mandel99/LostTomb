#include "simulation/FinanceCalendar.h"

#include <stddef.h>
#include "core/PercentageAdjust.h"
#include "building/BuildingStateIds.h"

static uint32_t WrapAdd(uint32_t left, uint32_t right)
{
    return left + right;
}

static uint32_t WrapSub(uint32_t left, uint32_t right)
{
    return left - right;
}

static void RolloverU32(uint32_t *current, uint32_t *previous)
{
    *previous = *current;
    *current = 0;
}

void FinancePayMonthlyWages(FinanceLedger *ledger)
{
    uint32_t product = ledger->workerCount * ledger->wageRate;
    const uint32_t cost = (uint32_t)(((int32_t)product / 10) / 12);

    ledger->treasury = (int32_t)WrapSub((uint32_t)ledger->treasury, cost);
    ledger->wagesCurrentYear = WrapAdd(ledger->wagesCurrentYear, cost);
    ledger->wageUnitsCurrentYear =
        WrapAdd(ledger->wageUnitsCurrentYear, ledger->wageRate);
}

void FinancePayMonthlySalary(FinanceLedger *ledger)
{
    uint32_t salary;

    if (ledger->treasury <= -5000 || ledger->salaryEnabled == 0u) {
        return;
    }
    salary = ledger->salaryValue;
    ledger->salaryCurrentYear =
        WrapAdd(ledger->salaryCurrentYear, salary);
    salary = ledger->salaryValue;
    ledger->salaryTotal = WrapAdd(ledger->salaryTotal, salary);
    salary = ledger->salaryValue;
    ledger->treasury =
        (int32_t)WrapSub((uint32_t)ledger->treasury, salary);
}

/* Complete C translation of Pharaoh.exe 0x0045A350. */
void FinancePayMonthlyInterest(FinanceLedger *ledger,
    const BuildingTypeRecord *buildings,
    uint16_t specialBuildingCount, int32_t specialBuildingId,
    uint32_t interestRate)
{
    uint32_t rate = interestRate;
    int32_t adjusted;
    uint32_t monthly;

    if (specialBuildingCount != 0u &&
        BuildingGroupIndex(buildings, specialBuildingId) == 1) {
        rate -= 5u;
        if ((int32_t)rate < 0) rate = 0;
    }
    if (ledger->treasury >= 0) return;

    adjusted = AdjustByPercentage(
        (int32_t)(0u - (uint32_t)ledger->treasury), (int32_t)rate);
    monthly = (uint32_t)(adjusted / 12);
    ledger->treasury =
        (int32_t)((uint32_t)ledger->treasury - monthly);
    ledger->interestCurrentYear += monthly;
}

void FinanceRolloverWages(FinanceLedger *ledger)
{
    RolloverU32(&ledger->wagesCurrentYear, &ledger->wagesPreviousYear);
    RolloverU32(
        &ledger->wageUnitsCurrentYear, &ledger->wageUnitsPreviousYear);
}

void FinanceRolloverTrade(FinanceLedger *ledger)
{
    RolloverU32(
        &ledger->tradeIncomeCurrentYear, &ledger->tradeIncomePreviousYear);
    RolloverU32(
        &ledger->tradeExpenseCurrentYear, &ledger->tradeExpensePreviousYear);
}

/* Complete C translation of Pharaoh.exe 0x004474E0. */
void EmpireUpdateYearlyTradeStats(YearlyTradeStats *stats,
    uint32_t importsTotal, uint32_t exportsTotal)
{
    stats->importsCurrent = importsTotal;
    stats->importsPrevious = stats->importsAccumulator;
    stats->importsAccumulator = 0;
    stats->exportsCurrent = exportsTotal;
    stats->exportsPrevious = stats->exportsAccumulator;
    stats->exportsAccumulator = 0;
}

void FinanceRolloverConstruction(FinanceLedger *ledger)
{
    RolloverU32(
        &ledger->constructionCurrentYear, &ledger->constructionPreviousYear);
}

void FinanceRolloverInterest(FinanceLedger *ledger)
{
    RolloverU32(
        &ledger->interestCurrentYear, &ledger->interestPreviousYear);
}

void FinanceRolloverSalary(FinanceLedger *ledger)
{
    RolloverU32(&ledger->salaryCurrentYear, &ledger->salaryPreviousYear);
}

void FinanceRolloverSundries(FinanceLedger *ledger)
{
    RolloverU32(
        &ledger->sundriesCurrentYear, &ledger->sundriesPreviousYear);
    ledger->festivalCostPreviousYear = ledger->festivalCostCurrentYear;
    ledger->festivalCostCurrentYear = 0;
    ledger->festivalEventsCurrentYear = 0;
}

void FinanceRolloverRequestsFestivals(FinanceLedger *ledger)
{
    RolloverU32(&ledger->requestsFestivalsCurrentYear,
        &ledger->requestsFestivalsPreviousYear);
}

/* Complete C translation of Pharaoh.exe 0x0045A970. */
void FinanceEstimateSalary(FinanceLedger *ledger)
{
    ledger->salaryCurrentYear = ledger->salaryTotal;
}

/* Complete C translation of Pharaoh.exe 0x0045A8C0. */
void FinanceEstimateWages(
    FinanceLedger *ledger, uint32_t month, uint32_t *projectedWages)
{
    const uint32_t product = ledger->workerCount * ledger->wageRate;
    const uint32_t monthly =
        (uint32_t)(((int32_t)product / 10) / 12);
    ledger->wagesPreviousYear = ledger->wagesCurrentYear;
    *projectedWages = (12u - month) * monthly + ledger->wagesCurrentYear;
}

/* Complete C translation of Pharaoh.exe 0x0045A930. */
void FinanceEstimateInterest(FinanceLedger *ledger,
    const BuildingTypeRecord *buildings,
    uint16_t specialBuildingCount, int32_t specialBuildingId)
{
    if (specialBuildingCount != 0u) {
        (void)BuildingGroupIndex(buildings, specialBuildingId);
    }
    ledger->interestPreviousYear = ledger->interestCurrentYear;
}

/* Complete C translation of Pharaoh.exe 0x0045A7B0. Native code clears the
   provisional value on every path after publishing the intermediate amount. */
void FinanceCalculateTribute(int32_t treasury, int32_t population,
    int32_t netCurrentYear, volatile uint32_t *provisionalTribute)
{
    uint32_t amount;

    if (treasury <= 0) {
        *provisionalTribute = 0;
        *provisionalTribute = 0;
        return;
    }
    if (netCurrentYear <= 0) {
        if (population >= 2001) *provisionalTribute = 200;
        else if (population >= 1001) *provisionalTribute = 100;
        else *provisionalTribute = 0;
        *provisionalTribute = 0;
        return;
    }

    *provisionalTribute = population >= 5001 ? 500u :
        population >= 3001 ? 400u : population >= 2001 ? 300u :
        population >= 1001 ? 225u : population >= 501 ? 150u : 50u;
    amount = (uint32_t)AdjustByPercentage(netCurrentYear, 25);
    if ((int32_t)amount > (int32_t)*provisionalTribute) {
        *provisionalTribute = amount;
    }
    *provisionalTribute = 0;
}

/* Complete C translation of Pharaoh.exe 0x0045A5D0. */
void FinancePayTribute(FinanceTributeState *state)
{
    uint32_t income;
    uint32_t expense;
    uint32_t amount = 0;

    state->carriedIncomePrevious = state->carriedIncomeCurrent;
    state->carriedIncomeCurrent = 0;
    state->secondaryIncomePrevious = state->secondaryIncomeCurrent;
    state->secondaryIncomeCurrent = 0;
    state->tributeUnpaid = 0;

    income = state->incomeComponents[0] + state->incomeComponents[1];
    income += state->secondaryIncomePrevious;
    income += state->carriedIncomePrevious;
    expense = state->expenseComponents[0] + state->expenseComponents[1];
    expense += state->expenseComponents[2];
    expense += state->expenseComponents[3];
    expense += state->expenseComponents[4];

    if (state->scenarioRank == 10u) {
        state->tributeUnpaid = 0;
        state->tributeUnpaidYears = 0;
        state->tributeDue = 0;
    } else if (state->treasury <= 0) {
        state->tributeUnpaid = 1;
        state->tributeUnpaidYears += 1u;
        state->tributeDue = 0;
    } else {
        state->tributeUnpaidYears = 0;
        if ((int32_t)income <= (int32_t)expense) {
            state->tributeDue = state->population >= 2001 ? 200u :
                state->population >= 1001 ? 100u : 0u;
        } else {
            state->tributeDue = state->population >= 5001 ? 500u :
                state->population >= 3001 ? 400u :
                state->population >= 2001 ? 300u :
                state->population >= 1001 ? 225u :
                state->population >= 501 ? 150u : 50u;
            amount = (uint32_t)AdjustByPercentage(
                (int32_t)(income - expense), 25);
            if ((int32_t)amount > (int32_t)state->tributeDue) {
                state->tributeDue = amount;
            }
        }
    }

    amount = state->tributeDue;
    state->treasury =
        (int32_t)((uint32_t)state->treasury - state->tributeDue);
    expense += amount;
    FinanceCalculateTribute(state->treasury, state->population,
        state->netCurrentYear, &state->provisionalTribute);
    state->closingTreasury = state->treasury;
    state->closingIncome = income;
    state->closingExpense = expense;
}

/* Complete C translation of Pharaoh.exe 0x0045A990. */
void FinanceCalculateTotals(FinanceTotals *totals)
{
    uint32_t income = totals->incomeComponents[0];
    uint32_t expense = totals->expenseComponents[0];
    int32_t index;
    for (index = 1; index < 4; ++index) income += totals->incomeComponents[index];
    for (index = 1; index < 7; ++index) expense += totals->expenseComponents[index];
    totals->incomeCurrentYear = income;
    totals->expenseCurrentYear = expense;
    totals->netPreviousYear =
        totals->incomePreviousYear - totals->expensePreviousYear;
    totals->netCurrentYear = income - expense;
    totals->projectedBalance = totals->projectionBase + totals->netCurrentYear;
}

/* Complete C translation of Pharaoh.exe 0x00459E50. */
void FinanceHandleYearChange(FinanceTaxYear *taxes,
    BuildingTypeRecord *buildings, int32_t highestBuildingId)
{
    taxes->taxesLastYear =
        taxes->yearlyCollectedNobles + taxes->yearlyCollectedPlebs;
    taxes->yearlyCollectedPlebs = 0;
    taxes->yearlyCollectedNobles = 0;
    taxes->yearlyUncollectedPlebs = 0;
    taxes->yearlyUncollectedNobles = 0;
    for (int32_t id = 1; id <= highestBuildingId; ++id) {
        if (buildings[id].state == BuildingStateInUse && buildings[id].houseSize != 0) {
            buildings[id].houseTaxIncome = 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0045D4D0. */
_Static_assert(offsetof(ScenarioPlayerRuntime,
    tradeExpenseCurrentYear) == 0x2c6c, "native player import expense");

void FinancePayForImport(ScenarioPlayerRuntime *players,
    const TradePrice *prices, int32_t playerId,
    int32_t ignoredBuildingId, int32_t resource)
{
    ScenarioPlayerRuntime *const player = &players[playerId];
    const uint32_t price = (uint32_t)prices[resource].buyPrice;
    (void)ignoredBuildingId;
    player->treasury = (int32_t)((uint32_t)player->treasury - price);
    player->tradeExpenseCurrentYear += price;
}

/* Complete C translation of Pharaoh.exe 0x004E9680. */
void FinanceProcessConstruction(ScenarioPlayerRuntime *players,
    const uint32_t *editorActive, int32_t playerId, int32_t amount)
{
    ScenarioPlayerRuntime *player = &players[playerId];
    if (player->playerActive == 1u && *editorActive != 1u) {
        player->treasury =
            (int32_t)((uint32_t)player->treasury - (uint32_t)amount);
        player->constructionCurrentYear += (uint32_t)amount;
    }
}
