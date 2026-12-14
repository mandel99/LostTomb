#pragma once

#include <stdint.h>

#include "commerce/TraderRecords.h"
#include "building/TypeQueries.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct FinanceLedger {
    int32_t treasury;
    uint32_t workerCount;
    uint32_t wageRate;
    uint32_t wagesCurrentYear;
    uint32_t wagesPreviousYear;
    uint32_t wageUnitsCurrentYear;
    uint32_t wageUnitsPreviousYear;
    uint32_t tradeIncomeCurrentYear;
    uint32_t tradeIncomePreviousYear;
    uint32_t tradeExpenseCurrentYear;
    uint32_t tradeExpensePreviousYear;
    uint32_t constructionCurrentYear;
    uint32_t constructionPreviousYear;
    uint32_t interestCurrentYear;
    uint32_t interestPreviousYear;
    uint32_t salaryValue;
    uint32_t salaryEnabled;
    uint32_t salaryCurrentYear;
    uint32_t salaryPreviousYear;
    uint32_t salaryTotal;
    uint32_t sundriesCurrentYear;
    uint32_t sundriesPreviousYear;
    uint16_t festivalCostCurrentYear;
    uint16_t festivalCostPreviousYear;
    uint32_t festivalEventsCurrentYear;
    uint32_t requestsFestivalsCurrentYear;
    uint32_t requestsFestivalsPreviousYear;
} FinanceLedger;

typedef struct FinanceTotals {
    uint32_t incomeComponents[4];
    uint32_t expenseComponents[7];
    uint32_t incomePreviousYear;
    uint32_t expensePreviousYear;
    uint32_t projectionBase;
    uint32_t incomeCurrentYear;
    uint32_t expenseCurrentYear;
    uint32_t netPreviousYear;
    uint32_t netCurrentYear;
    uint32_t projectedBalance;
} FinanceTotals;

typedef struct YearlyTradeStats {
    uint32_t importsCurrent;
    uint32_t importsPrevious;
    uint32_t importsAccumulator;
    uint32_t exportsCurrent;
    uint32_t exportsPrevious;
    uint32_t exportsAccumulator;
} YearlyTradeStats;

typedef struct FinanceTaxYear {
    int32_t yearlyCollectedPlebs;
    int32_t yearlyCollectedNobles;
    int32_t yearlyUncollectedPlebs;
    int32_t yearlyUncollectedNobles;
    int32_t taxesThisYear;
    int32_t taxesLastYear;
} FinanceTaxYear;

typedef struct FinanceTributeState {
    /* A copy of the current player's cells; the addresses are player 0's,
       each player record is 0x49D8 bytes further. */
    int32_t treasury;                   /* 0x00EA187C */
    int32_t population;                 /* 0x00EA1894 */
    uint32_t carriedIncomePrevious;   /* 0x00EA5CC4 */
    uint32_t carriedIncomeCurrent;    /* 0x00EA5CC8 */
    uint32_t secondaryIncomePrevious; /* 0x00EA601C */
    uint32_t secondaryIncomeCurrent;  /* 0x00EA6020 */
    uint32_t incomeComponents[2];      /* 0x00EA44C0, 0x00EA44D8 */
    uint32_t expenseComponents[5];     /* 0x00EA4500, 0x00EA44E8, 0x00EA44F8, 0x00EA448C, 0x00EA44E0 */
    uint32_t scenarioRank;             /* 0x00EA5CBC */
    uint32_t tributeDue;               /* 0x00EA5D54 */
    uint32_t tributeUnpaid;            /* 0x00EA5D58 */
    uint32_t tributeUnpaidYears;      /* 0x00EA5D5C */
    uint32_t provisionalTribute;       /* 0x00EA5D50, 0x0045A7B0 scratch/result */
    int32_t netCurrentYear;           /* 0x00EA4528 */
    int32_t closingTreasury;           /* 0x00EA452C */
    uint32_t closingIncome;            /* 0x00EA4514 */
    uint32_t closingExpense;           /* 0x00EA451C */
} FinanceTributeState;

/* Original addresses 0x0045A2E0 and 0x0045A3F0. */
void FinancePayMonthlyWages(FinanceLedger *ledger);
void FinancePayMonthlySalary(FinanceLedger *ledger);
void FinancePayMonthlyInterest(FinanceLedger *ledger,
    const BuildingTypeRecord *buildings,
    uint16_t specialBuildingCount, int32_t specialBuildingId,
    uint32_t interestRate);

/* Original annual rollover addresses 0x0045A450 through 0x0045A5A0. */
void FinanceRolloverWages(FinanceLedger *ledger);
void FinanceRolloverTrade(FinanceLedger *ledger);
void EmpireUpdateYearlyTradeStats(YearlyTradeStats *stats,
    uint32_t importsTotal, uint32_t exportsTotal);
void FinanceRolloverConstruction(FinanceLedger *ledger);
void FinanceRolloverInterest(FinanceLedger *ledger);
void FinanceRolloverSalary(FinanceLedger *ledger);
void FinanceRolloverSundries(FinanceLedger *ledger);
void FinanceRolloverRequestsFestivals(FinanceLedger *ledger);
void FinanceEstimateSalary(FinanceLedger *ledger);
void FinanceEstimateWages(
    FinanceLedger *ledger, uint32_t month, uint32_t *projectedWages);
void FinanceEstimateInterest(FinanceLedger *ledger,
    const BuildingTypeRecord *buildings,
    uint16_t specialBuildingCount, int32_t specialBuildingId);
void FinanceCalculateTribute(int32_t treasury, int32_t population,
    int32_t netCurrentYear, volatile uint32_t *provisionalTribute);
void FinancePayTribute(FinanceTributeState *state);
void FinanceCalculateTotals(FinanceTotals *totals);
void FinanceHandleYearChange(FinanceTaxYear *taxes,
    BuildingTypeRecord *buildings, int32_t highestBuildingId);
/* Players 0x00EA1870, buy prices 0x005D2C48 (0x0045D4D0). */
void FinancePayForImport(ScenarioPlayerRuntime *players,
    const TradePrice *prices, int32_t playerId,
    int32_t ignoredBuildingId, int32_t resource);
void FinanceProcessConstruction(ScenarioPlayerRuntime *players,
    const uint32_t *editorActive /* 0x00605A3C */, int32_t playerId,
    int32_t amount);
