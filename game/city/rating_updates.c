/* City rating updates (Pharaoh.exe 0x0046E180, 0x0046E1E0, 0x0046E970, 0x0046EF50). */
#include "pharaoh/city/rating_updates.h"

#include "pharaoh/scenario/player_record.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"

static PharaohScenarioPlayerRuntime *player(PharaohCityRatingContext *c)
{
    return (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
}

static void clamp_rating(int32_t *rating)
{
    if (*rating < 0)
        *rating = 0;
    if (*rating > 100)
        *rating = 100;
}

void pharaoh_city_ratings_update(PharaohCityRatingContext *c, int32_t yearly)
{
    c->update_culture(c->user);
    pharaoh_city_ratings_update_kingdom(c, yearly);
    pharaoh_city_ratings_update_monument(c);
    c->update_prosperity_cap(c->user);
    if (*c->current_month == 0 || *c->current_month == 3 || *c->current_month == 6 ||
        *c->current_month == 9)
        pharaoh_city_ratings_update_prosperity(c);
}

void pharaoh_city_ratings_update_prosperity(PharaohCityRatingContext *c)
{
    const int32_t bonus = c->temple_wage_bonus(c->user);
    int32_t change = 0, value, workers_needed, workers_idle;
    const int32_t salaries = (int32_t)player(c)->construction_previous_year;
    const int32_t income = (int32_t)player(c)->gold_income_previous_year + (int32_t)player(c)->carried_income_previous_year + (int32_t)player(c)->taxes_previous_year +
        (int32_t)player(c)->trade_income_previous_year;
    const int32_t expenses = (int32_t)player(c)->salary_previous_year + (int32_t)player(c)->interest_previous_year + (int32_t)player(c)->wages_previous_year +
        (int32_t)player(c)->trade_expense_previous_year + salaries;
    if (income - expenses > 0)
        change = 5;
    else if (salaries / 2 - expenses + income > 0)
        change = 3;
    else if (income - expenses < 0)
        change = -8;
    else if (salaries - expenses + income < 0)
        change = -5;
    if ((int32_t)player(c)->trade_income_previous_year > (int32_t)player(c)->trade_expense_previous_year)
        ++change;
    else if ((int32_t)player(c)->trade_income_previous_year < (int32_t)player(c)->trade_expense_previous_year)
        --change;
    if (player(c)->labor_unfilled < 1) {
        value = player(c)->unemployment_rate;
        if (value < 5)
            change += 2;
        else if (value > 9)
            change -= value < 15 ? 1 : value < 20 ? 2 : 3;
    } else {
        --change;
    }
    if (player(c)->prosperity_supply_level >= 0 && player(c)->prosperity_supply_level < 2)
        --change;
    value = player(c)->wage_units_previous_year / 12 - player(c)->wage_rate_kingdom - bonus;
    if (value >= 6)
        change += 2;
    else if (value >= 1)
        ++change;
    else if (value < -10)
        change -= 3;
    else if (value < -5)
        change -= 2;
    else if (value < 0)
        --change;
    workers_needed = pharaoh_scale_value_to_percent(player(c)->population_in_poor_housing,
        player(c)->population).value;
    workers_idle = pharaoh_scale_value_to_percent(player(c)->population_in_fine_housing,
        player(c)->population).value;
    if (workers_needed > 0x5f)
        --change;
    if (workers_idle > 10)
        change += 2;
    if (player(c)->tribute_unpaid != 0)
        --change;
    if (player(c)->venue_shows[3][0] > 0)
        ++change;
    if (c->has_completed_monument(c->user) != 0)
        ++change;
    change += player(c)->prosperity_rating;
    player(c)->prosperity_rating = change;
    if (player(c)->prosperity_cap < change)
        player(c)->prosperity_rating = player(c)->prosperity_cap;
    clamp_rating(&player(c)->prosperity_rating);
    c->prosperity_explanation(c->user);
}

static void milestone(PharaohCityRatingContext *c, int32_t percent)
{
    const PharaohScenarioPlayerRuntime *p = player(c);
    const int32_t rating[4] = { p->culture_rating, p->prosperity_rating, p->monument_rating, p->kingdom_rating };
    int met = 1, i;
    for (i = 0; i < 3; ++i) {
        if (c->goal_enabled[i] != 0 &&
            rating[i] < pharaoh_adjust_by_percentage(c->goals[i], percent))
            met = 0;
        if (i == 1 && *c->population_enabled != 0 &&
            player(c)->population < pharaoh_adjust_by_percentage(*c->population_goal, percent))
            met = 0;
    }
    if (c->goal_enabled[3] != 0 &&
        player(c)->kingdom_rating < pharaoh_adjust_by_percentage(c->goals[3], percent))
        met = 0;
    if (met) {
        player(c)->kingdom_rating += 5;
    } else {
        player(c)->kingdom_rating += -2;
        player(c)->milestone_penalty = 2;
    }
}

void pharaoh_city_ratings_update_kingdom(PharaohCityRatingContext *c, int32_t yearly)
{
    int32_t months, missing, start;
    if (*c->kingdom_fixed != 0) {
        player(c)->kingdom_rating = 0x32;
        return;
    }
    months = player(c)->gift_sent + 1;
    player(c)->gift_sent = months;
    if (months > 0xb)
        player(c)->gift_count = 0;
    if (yearly != 0) {
        player(c)->salary_penalty = 0;
        player(c)->milestone_penalty = 0;
        player(c)->ignored_request_penalty = 0;
        if (*c->robber_warning > 1 || *c->kingdom_penalty != 0)
            player(c)->kingdom_rating += -1;
        if (player(c)->tribute_unpaid == 0) {
            if ((int32_t)player(c)->expenses_previous_year < (int32_t)player(c)->income_previous_year)
                player(c)->kingdom_rating += 1;
        } else {
            const int32_t years = player(c)->tribute_unpaid_years;
            player(c)->kingdom_rating += years < 2 ? -3 : years < 3 ? -5 : -8;
        }
        missing = player(c)->rank_clamped - player(c)->initial_rank;
        if (player(c)->initial_rank == 0) {
            if (missing > 0) {
                player(c)->kingdom_rating += -missing;
                player(c)->salary_penalty = missing;
            }
        } else if (missing > 0) {
            player(c)->kingdom_rating += -missing;
            player(c)->salary_penalty = missing + 1;
        } else if (missing < 0) {
            player(c)->kingdom_rating += 1;
        }
        start = *c->start_year;
        if (*c->current_year == start + c->milestone_years[0])
            milestone(c, 0x19);
        else if (*c->current_year == c->milestone_years[1] + start)
            milestone(c, 0x32);
        else if (*c->current_year == start + c->milestone_years[2])
            milestone(c, 0x4b);
        c->kingdom_clear_yearly(c->user);
        {
            const int32_t last = player(c)->kingdom_rating_last, now = player(c)->kingdom_rating;
            if (last < now)
                player(c)->kingdom_change = 2;
            else if (last == now)
                player(c)->kingdom_change = 1;
            else
                player(c)->kingdom_change = 0;
            player(c)->kingdom_rating_last = player(c)->kingdom_rating;
        }
    }
    clamp_rating(&player(c)->kingdom_rating);
    c->kingdom_explanation(c->user);
}

/* __ftol 0x0056133C: 64-bit truncation, low DWORD returned in EAX. */
static int32_t ftol_low(double v)
{
    if (!(v > -9223372036854775808.0 && v < 9223372036854775808.0))
        return 0;
    return (int32_t)(uint32_t)(uint64_t)(int64_t)v;
}

void pharaoh_city_ratings_update_monument(PharaohCityRatingContext *c)
{
    const int32_t value = ftol_low(c->monument_rating_value(c->user, 0));
    player(c)->monument_rating = value;
    if (value < 0)
        player(c)->monument_rating = 0;
    if (player(c)->monument_rating > 100)
        player(c)->monument_rating = 100;
    player(c)->monument_rating_reset = 0;
}
