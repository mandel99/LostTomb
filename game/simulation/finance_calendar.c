#include "pharaoh/simulation/finance_calendar.h"

#include <stddef.h>
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/building/building_state_ids.h"

static uint32_t wrap_add(uint32_t left, uint32_t right)
{
    return left + right;
}

static uint32_t wrap_sub(uint32_t left, uint32_t right)
{
    return left - right;
}

static void rollover_u32(uint32_t *current, uint32_t *previous)
{
    *previous = *current;
    *current = 0;
}

void pharaoh_finance_pay_monthly_wages(PharaohFinanceLedger *ledger)
{
    uint32_t product = ledger->worker_count * ledger->wage_rate;
    const uint32_t cost = (uint32_t)(((int32_t)product / 10) / 12);

    ledger->treasury = (int32_t)wrap_sub((uint32_t)ledger->treasury, cost);
    ledger->wages_current_year = wrap_add(ledger->wages_current_year, cost);
    ledger->wage_units_current_year =
        wrap_add(ledger->wage_units_current_year, ledger->wage_rate);
}

void pharaoh_finance_pay_monthly_salary(PharaohFinanceLedger *ledger)
{
    uint32_t salary;

    if (ledger->treasury <= -5000 || ledger->salary_enabled == 0u) {
        return;
    }
    salary = ledger->salary_value;
    ledger->salary_current_year =
        wrap_add(ledger->salary_current_year, salary);
    salary = ledger->salary_value;
    ledger->salary_total = wrap_add(ledger->salary_total, salary);
    salary = ledger->salary_value;
    ledger->treasury =
        (int32_t)wrap_sub((uint32_t)ledger->treasury, salary);
}

/* Complete C translation of Pharaoh.exe 0x0045A350. */
void pharaoh_finance_pay_monthly_interest(PharaohFinanceLedger *ledger,
    const PharaohBuildingTypeRecord *buildings,
    uint16_t special_building_count, int32_t special_building_id,
    uint32_t interest_rate)
{
    uint32_t rate = interest_rate;
    int32_t adjusted;
    uint32_t monthly;

    if (special_building_count != 0u &&
        pharaoh_building_group_index(buildings, special_building_id) == 1) {
        rate -= 5u;
        if ((int32_t)rate < 0) rate = 0;
    }
    if (ledger->treasury >= 0) return;

    adjusted = pharaoh_adjust_by_percentage(
        (int32_t)(0u - (uint32_t)ledger->treasury), (int32_t)rate);
    monthly = (uint32_t)(adjusted / 12);
    ledger->treasury =
        (int32_t)((uint32_t)ledger->treasury - monthly);
    ledger->interest_current_year += monthly;
}

void pharaoh_finance_rollover_wages(PharaohFinanceLedger *ledger)
{
    rollover_u32(&ledger->wages_current_year, &ledger->wages_previous_year);
    rollover_u32(
        &ledger->wage_units_current_year, &ledger->wage_units_previous_year);
}

void pharaoh_finance_rollover_trade(PharaohFinanceLedger *ledger)
{
    rollover_u32(
        &ledger->trade_income_current_year, &ledger->trade_income_previous_year);
    rollover_u32(
        &ledger->trade_expense_current_year, &ledger->trade_expense_previous_year);
}

/* Complete C translation of Pharaoh.exe 0x004474E0. */
void pharaoh_empire_update_yearly_trade_stats(PharaohYearlyTradeStats *stats,
    uint32_t imports_total, uint32_t exports_total)
{
    stats->imports_current = imports_total;
    stats->imports_previous = stats->imports_accumulator;
    stats->imports_accumulator = 0;
    stats->exports_current = exports_total;
    stats->exports_previous = stats->exports_accumulator;
    stats->exports_accumulator = 0;
}

void pharaoh_finance_rollover_construction(PharaohFinanceLedger *ledger)
{
    rollover_u32(
        &ledger->construction_current_year, &ledger->construction_previous_year);
}

void pharaoh_finance_rollover_interest(PharaohFinanceLedger *ledger)
{
    rollover_u32(
        &ledger->interest_current_year, &ledger->interest_previous_year);
}

void pharaoh_finance_rollover_salary(PharaohFinanceLedger *ledger)
{
    rollover_u32(&ledger->salary_current_year, &ledger->salary_previous_year);
}

void pharaoh_finance_rollover_sundries(PharaohFinanceLedger *ledger)
{
    rollover_u32(
        &ledger->sundries_current_year, &ledger->sundries_previous_year);
    ledger->festival_cost_previous_year = ledger->festival_cost_current_year;
    ledger->festival_cost_current_year = 0;
    ledger->festival_events_current_year = 0;
}

void pharaoh_finance_rollover_requests_festivals(PharaohFinanceLedger *ledger)
{
    rollover_u32(&ledger->requests_festivals_current_year,
        &ledger->requests_festivals_previous_year);
}

/* Complete C translation of Pharaoh.exe 0x0045A970. */
void pharaoh_finance_estimate_salary(PharaohFinanceLedger *ledger)
{
    ledger->salary_current_year = ledger->salary_total;
}

/* Complete C translation of Pharaoh.exe 0x0045A8C0. */
void pharaoh_finance_estimate_wages(
    PharaohFinanceLedger *ledger, uint32_t month, uint32_t *projected_wages)
{
    const uint32_t product = ledger->worker_count * ledger->wage_rate;
    const uint32_t monthly =
        (uint32_t)(((int32_t)product / 10) / 12);
    ledger->wages_previous_year = ledger->wages_current_year;
    *projected_wages = (12u - month) * monthly + ledger->wages_current_year;
}

/* Complete C translation of Pharaoh.exe 0x0045A930. */
void pharaoh_finance_estimate_interest(PharaohFinanceLedger *ledger,
    const PharaohBuildingTypeRecord *buildings,
    uint16_t special_building_count, int32_t special_building_id)
{
    if (special_building_count != 0u) {
        (void)pharaoh_building_group_index(buildings, special_building_id);
    }
    ledger->interest_previous_year = ledger->interest_current_year;
}

/* Complete C translation of Pharaoh.exe 0x0045A7B0. Native code clears the
   provisional value on every path after publishing the intermediate amount. */
void pharaoh_finance_calculate_tribute(int32_t treasury, int32_t population,
    int32_t net_current_year, volatile uint32_t *provisional_tribute)
{
    uint32_t amount;

    if (treasury <= 0) {
        *provisional_tribute = 0;
        *provisional_tribute = 0;
        return;
    }
    if (net_current_year <= 0) {
        if (population >= 2001) *provisional_tribute = 200;
        else if (population >= 1001) *provisional_tribute = 100;
        else *provisional_tribute = 0;
        *provisional_tribute = 0;
        return;
    }

    *provisional_tribute = population >= 5001 ? 500u :
        population >= 3001 ? 400u : population >= 2001 ? 300u :
        population >= 1001 ? 225u : population >= 501 ? 150u : 50u;
    amount = (uint32_t)pharaoh_adjust_by_percentage(net_current_year, 25);
    if ((int32_t)amount > (int32_t)*provisional_tribute) {
        *provisional_tribute = amount;
    }
    *provisional_tribute = 0;
}

/* Complete C translation of Pharaoh.exe 0x0045A5D0. */
void pharaoh_finance_pay_tribute(PharaohFinanceTributeState *state)
{
    uint32_t income;
    uint32_t expense;
    uint32_t amount = 0;

    state->carried_income_previous = state->carried_income_current;
    state->carried_income_current = 0;
    state->secondary_income_previous = state->secondary_income_current;
    state->secondary_income_current = 0;
    state->tribute_unpaid = 0;

    income = state->income_components[0] + state->income_components[1];
    income += state->secondary_income_previous;
    income += state->carried_income_previous;
    expense = state->expense_components[0] + state->expense_components[1];
    expense += state->expense_components[2];
    expense += state->expense_components[3];
    expense += state->expense_components[4];

    if (state->scenario_rank == 10u) {
        state->tribute_unpaid = 0;
        state->tribute_unpaid_years = 0;
        state->tribute_due = 0;
    } else if (state->treasury <= 0) {
        state->tribute_unpaid = 1;
        state->tribute_unpaid_years += 1u;
        state->tribute_due = 0;
    } else {
        state->tribute_unpaid_years = 0;
        if ((int32_t)income <= (int32_t)expense) {
            state->tribute_due = state->population >= 2001 ? 200u :
                state->population >= 1001 ? 100u : 0u;
        } else {
            state->tribute_due = state->population >= 5001 ? 500u :
                state->population >= 3001 ? 400u :
                state->population >= 2001 ? 300u :
                state->population >= 1001 ? 225u :
                state->population >= 501 ? 150u : 50u;
            amount = (uint32_t)pharaoh_adjust_by_percentage(
                (int32_t)(income - expense), 25);
            if ((int32_t)amount > (int32_t)state->tribute_due) {
                state->tribute_due = amount;
            }
        }
    }

    amount = state->tribute_due;
    state->treasury =
        (int32_t)((uint32_t)state->treasury - state->tribute_due);
    expense += amount;
    pharaoh_finance_calculate_tribute(state->treasury, state->population,
        state->net_current_year, &state->provisional_tribute);
    state->closing_treasury = state->treasury;
    state->closing_income = income;
    state->closing_expense = expense;
}

/* Complete C translation of Pharaoh.exe 0x0045A990. */
void pharaoh_finance_calculate_totals(PharaohFinanceTotals *totals)
{
    uint32_t income = totals->income_components[0];
    uint32_t expense = totals->expense_components[0];
    int32_t index;
    for (index = 1; index < 4; ++index) income += totals->income_components[index];
    for (index = 1; index < 7; ++index) expense += totals->expense_components[index];
    totals->income_current_year = income;
    totals->expense_current_year = expense;
    totals->net_previous_year =
        totals->income_previous_year - totals->expense_previous_year;
    totals->net_current_year = income - expense;
    totals->projected_balance = totals->projection_base + totals->net_current_year;
}

/* Complete C translation of Pharaoh.exe 0x00459E50. */
void pharaoh_finance_handle_year_change(PharaohFinanceTaxYear *taxes,
    PharaohBuildingTypeRecord *buildings, int32_t highest_building_id)
{
    taxes->taxes_last_year =
        taxes->yearly_collected_nobles + taxes->yearly_collected_plebs;
    taxes->yearly_collected_plebs = 0;
    taxes->yearly_collected_nobles = 0;
    taxes->yearly_uncollected_plebs = 0;
    taxes->yearly_uncollected_nobles = 0;
    for (int32_t id = 1; id <= highest_building_id; ++id) {
        if (buildings[id].state == BuildingStateInUse && buildings[id].house_size != 0) {
            buildings[id].house_tax_income = 0;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0045D4D0. */
_Static_assert(offsetof(PharaohScenarioPlayerRuntime,
    trade_expense_current_year) == 0x2c6c, "native player import expense");

void pharaoh_finance_pay_for_import(PharaohScenarioPlayerRuntime *players,
    const PharaohTradePrice *prices, int32_t player_id,
    int32_t ignored_building_id, int32_t resource)
{
    PharaohScenarioPlayerRuntime *const player = &players[player_id];
    const uint32_t price = (uint32_t)prices[resource].buy_price;
    (void)ignored_building_id;
    player->treasury = (int32_t)((uint32_t)player->treasury - price);
    player->trade_expense_current_year += price;
}

/* Complete C translation of Pharaoh.exe 0x004E9680. */
void FinanceProcessConstruction(PharaohScenarioPlayerRuntime *players,
    const uint32_t *editor_active, int32_t player_id, int32_t amount)
{
    PharaohScenarioPlayerRuntime *player = &players[player_id];
    if (player->player_active == 1u && *editor_active != 1u) {
        player->treasury =
            (int32_t)((uint32_t)player->treasury - (uint32_t)amount);
        player->construction_current_year += (uint32_t)amount;
    }
}
