#ifndef PHARAOH_SIMULATION_FINANCE_CALENDAR_H
#define PHARAOH_SIMULATION_FINANCE_CALENDAR_H

#include <stdint.h>

#include "pharaoh/commerce/trader_records.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/scenario_init_custom.h"

typedef struct PharaohFinanceLedger {
    int32_t treasury;
    uint32_t worker_count;
    uint32_t wage_rate;
    uint32_t wages_current_year;
    uint32_t wages_previous_year;
    uint32_t wage_units_current_year;
    uint32_t wage_units_previous_year;
    uint32_t trade_income_current_year;
    uint32_t trade_income_previous_year;
    uint32_t trade_expense_current_year;
    uint32_t trade_expense_previous_year;
    uint32_t construction_current_year;
    uint32_t construction_previous_year;
    uint32_t interest_current_year;
    uint32_t interest_previous_year;
    uint32_t salary_value;
    uint32_t salary_enabled;
    uint32_t salary_current_year;
    uint32_t salary_previous_year;
    uint32_t salary_total;
    uint32_t sundries_current_year;
    uint32_t sundries_previous_year;
    uint16_t festival_cost_current_year;
    uint16_t festival_cost_previous_year;
    uint32_t festival_events_current_year;
    uint32_t requests_festivals_current_year;
    uint32_t requests_festivals_previous_year;
} PharaohFinanceLedger;

typedef struct PharaohFinanceTotals {
    uint32_t income_components[4];
    uint32_t expense_components[7];
    uint32_t income_previous_year;
    uint32_t expense_previous_year;
    uint32_t projection_base;
    uint32_t income_current_year;
    uint32_t expense_current_year;
    uint32_t net_previous_year;
    uint32_t net_current_year;
    uint32_t projected_balance;
} PharaohFinanceTotals;

typedef struct PharaohYearlyTradeStats {
    uint32_t imports_current;
    uint32_t imports_previous;
    uint32_t imports_accumulator;
    uint32_t exports_current;
    uint32_t exports_previous;
    uint32_t exports_accumulator;
} PharaohYearlyTradeStats;

typedef struct PharaohFinanceTaxYear {
    int32_t yearly_collected_plebs;
    int32_t yearly_collected_nobles;
    int32_t yearly_uncollected_plebs;
    int32_t yearly_uncollected_nobles;
    int32_t taxes_this_year;
    int32_t taxes_last_year;
} PharaohFinanceTaxYear;

typedef struct PharaohFinanceTributeState {
    /* A copy of the current player's cells; the addresses are player 0's,
       each player record is 0x49D8 bytes further. */
    int32_t treasury;                   /* 0x00EA187C */
    int32_t population;                 /* 0x00EA1894 */
    uint32_t carried_income_previous;   /* 0x00EA5CC4 */
    uint32_t carried_income_current;    /* 0x00EA5CC8 */
    uint32_t secondary_income_previous; /* 0x00EA601C */
    uint32_t secondary_income_current;  /* 0x00EA6020 */
    uint32_t income_components[2];      /* 0x00EA44C0, 0x00EA44D8 */
    uint32_t expense_components[5];     /* 0x00EA4500, 0x00EA44E8, 0x00EA44F8, 0x00EA448C, 0x00EA44E0 */
    uint32_t scenario_rank;             /* 0x00EA5CBC */
    uint32_t tribute_due;               /* 0x00EA5D54 */
    uint32_t tribute_unpaid;            /* 0x00EA5D58 */
    uint32_t tribute_unpaid_years;      /* 0x00EA5D5C */
    uint32_t provisional_tribute;       /* 0x00EA5D50, 0x0045A7B0 scratch/result */
    int32_t net_current_year;           /* 0x00EA4528 */
    int32_t closing_treasury;           /* 0x00EA452C */
    uint32_t closing_income;            /* 0x00EA4514 */
    uint32_t closing_expense;           /* 0x00EA451C */
} PharaohFinanceTributeState;

/* Original addresses 0x0045A2E0 and 0x0045A3F0. */
void pharaoh_finance_pay_monthly_wages(PharaohFinanceLedger *ledger);
void pharaoh_finance_pay_monthly_salary(PharaohFinanceLedger *ledger);
void pharaoh_finance_pay_monthly_interest(PharaohFinanceLedger *ledger,
    const PharaohBuildingTypeRecord *buildings,
    uint16_t special_building_count, int32_t special_building_id,
    uint32_t interest_rate);

/* Original annual rollover addresses 0x0045A450 through 0x0045A5A0. */
void pharaoh_finance_rollover_wages(PharaohFinanceLedger *ledger);
void pharaoh_finance_rollover_trade(PharaohFinanceLedger *ledger);
void pharaoh_empire_update_yearly_trade_stats(PharaohYearlyTradeStats *stats,
    uint32_t imports_total, uint32_t exports_total);
void pharaoh_finance_rollover_construction(PharaohFinanceLedger *ledger);
void pharaoh_finance_rollover_interest(PharaohFinanceLedger *ledger);
void pharaoh_finance_rollover_salary(PharaohFinanceLedger *ledger);
void pharaoh_finance_rollover_sundries(PharaohFinanceLedger *ledger);
void pharaoh_finance_rollover_requests_festivals(PharaohFinanceLedger *ledger);
void pharaoh_finance_estimate_salary(PharaohFinanceLedger *ledger);
void pharaoh_finance_estimate_wages(
    PharaohFinanceLedger *ledger, uint32_t month, uint32_t *projected_wages);
void pharaoh_finance_estimate_interest(PharaohFinanceLedger *ledger,
    const PharaohBuildingTypeRecord *buildings,
    uint16_t special_building_count, int32_t special_building_id);
void pharaoh_finance_calculate_tribute(int32_t treasury, int32_t population,
    int32_t net_current_year, volatile uint32_t *provisional_tribute);
void pharaoh_finance_pay_tribute(PharaohFinanceTributeState *state);
void pharaoh_finance_calculate_totals(PharaohFinanceTotals *totals);
void pharaoh_finance_handle_year_change(PharaohFinanceTaxYear *taxes,
    PharaohBuildingTypeRecord *buildings, int32_t highest_building_id);
/* Players 0x00EA1870, buy prices 0x005D2C48 (0x0045D4D0). */
void pharaoh_finance_pay_for_import(PharaohScenarioPlayerRuntime *players,
    const PharaohTradePrice *prices, int32_t player_id,
    int32_t ignored_building_id, int32_t resource);
void FinanceProcessConstruction(PharaohScenarioPlayerRuntime *players,
    const uint32_t *editor_active /* 0x00605A3C */, int32_t player_id,
    int32_t amount);

#endif
