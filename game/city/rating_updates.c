/* City rating updates (Pharaoh.exe 0x0046E180, 0x0046E1E0, 0x0046E970, 0x0046EF50). */
#include "pharaoh/city/rating_updates.h"

#include "pharaoh/core/native_field_view.h"
#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/core/percentage_scale.h"

enum {
    P_STRIDE = 0x49d8, P_POPULATION = 0x24, P_WORKERS_NEEDED = 0x2708,
    P_WORKERS_IDLE = 0x270c, P_WAGE_STATE = 0x2974, P_UNEMPLOY = 0x2bfc, P_DEBT = 0x2c04,
    P_WAGE_KINGDOM = 0x2c0c, P_EXP_1C = 0x2c1c, P_INC_50 = 0x2c50, P_INC_68 = 0x2c68,
    P_EXP_70 = 0x2c70, P_EXP_78 = 0x2c78, P_EXP_88 = 0x2c88, P_EXP_90 = 0x2c90,
    P_TRIBUTE_PAID = 0x2c9c, P_TRIBUTE_DUE_A = 0x2ca4, P_TRIBUTE_DUE_B = 0x2cac,
    P_CULTURE = 0x42cc, P_PROSPERITY = 0x42d0, P_MONUMENT = 0x42d4, P_KINGDOM = 0x42d8,
    P_BONUS = 0x4378, P_MONUMENT_RESET = 0x443c, P_TRIBUTE_SENT = 0x444c, P_INC_4454 = 0x4454,
    P_IN_DEBT = 0x44e8, P_DEBT_YEARS = 0x44ec, P_KINGDOM_MONTHS = 0x455c,
    P_KINGDOM_MONTH_FLAG = 0x4560, P_LOST_TRIBUTE = 0x4580, P_LOST_GOALS = 0x4584,
    P_LOST_OTHER = 0x4588, P_KINGDOM_LAST = 0x458c, P_KINGDOM_TREND = 0x4590,
    P_WAGES = 0x45a8, P_PROSPERITY_CAP = 0x46a8, P_INC_47AC = 0x47ac
};

static uint8_t *player(PharaohCityRatingContext *c)
{
    return c->players + (size_t)*c->current_player * P_STRIDE;
}

static int32_t get(PharaohCityRatingContext *c, size_t o) { return pharaoh_nv_i32(player(c), o); }
static void set(PharaohCityRatingContext *c, size_t o, int32_t v) { pharaoh_nv_set_i32(player(c), o, v); }
static void add(PharaohCityRatingContext *c, size_t o, int32_t v) { set(c, o, get(c, o) + v); }

static void clamp_rating(PharaohCityRatingContext *c, size_t o)
{
    if (get(c, o) < 0)
        set(c, o, 0);
    if (get(c, o) > 100)
        set(c, o, 100);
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
    const int32_t salaries = get(c, P_EXP_88);
    const int32_t income = get(c, P_INC_47AC) + get(c, P_INC_4454) + get(c, P_INC_50) +
        get(c, P_INC_68);
    const int32_t expenses = get(c, P_EXP_90) + get(c, P_EXP_78) + get(c, P_EXP_1C) +
        get(c, P_EXP_70) + salaries;
    if (income - expenses > 0)
        change = 5;
    else if (salaries / 2 - expenses + income > 0)
        change = 3;
    else if (income - expenses < 0)
        change = -8;
    else if (salaries - expenses + income < 0)
        change = -5;
    if (get(c, P_INC_68) > get(c, P_EXP_70))
        ++change;
    else if (get(c, P_INC_68) < get(c, P_EXP_70))
        --change;
    if (get(c, P_DEBT) < 1) {
        value = get(c, P_UNEMPLOY);
        if (value < 5)
            change += 2;
        else if (value > 9)
            change -= value < 15 ? 1 : value < 20 ? 2 : 3;
    } else {
        --change;
    }
    if (get(c, P_WAGE_STATE) >= 0 && get(c, P_WAGE_STATE) < 2)
        --change;
    value = get(c, P_WAGES) / 12 - get(c, P_WAGE_KINGDOM) - bonus;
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
    workers_needed = pharaoh_scale_value_to_percent(get(c, P_WORKERS_NEEDED),
        get(c, P_POPULATION)).value;
    workers_idle = pharaoh_scale_value_to_percent(get(c, P_WORKERS_IDLE),
        get(c, P_POPULATION)).value;
    if (workers_needed > 0x5f)
        --change;
    if (workers_idle > 10)
        change += 2;
    if (get(c, P_IN_DEBT) != 0)
        --change;
    if (get(c, P_BONUS) > 0)
        ++change;
    if (c->has_completed_monument(c->user) != 0)
        ++change;
    change += get(c, P_PROSPERITY);
    set(c, P_PROSPERITY, change);
    if (get(c, P_PROSPERITY_CAP) < change)
        set(c, P_PROSPERITY, get(c, P_PROSPERITY_CAP));
    clamp_rating(c, P_PROSPERITY);
    c->prosperity_explanation(c->user);
}

static void milestone(PharaohCityRatingContext *c, int32_t percent)
{
    static const size_t rating[4] = { P_CULTURE, P_PROSPERITY, P_MONUMENT, P_KINGDOM };
    int met = 1, i;
    for (i = 0; i < 3; ++i) {
        if (c->goal_enabled[i] != 0 &&
            get(c, rating[i]) < pharaoh_adjust_by_percentage(c->goals[i], percent))
            met = 0;
        if (i == 1 && *c->population_enabled != 0 &&
            get(c, P_POPULATION) < pharaoh_adjust_by_percentage(*c->population_goal, percent))
            met = 0;
    }
    if (c->goal_enabled[3] != 0 &&
        get(c, P_KINGDOM) < pharaoh_adjust_by_percentage(c->goals[3], percent))
        met = 0;
    if (met) {
        add(c, P_KINGDOM, 5);
    } else {
        add(c, P_KINGDOM, -2);
        set(c, P_LOST_GOALS, 2);
    }
}

void pharaoh_city_ratings_update_kingdom(PharaohCityRatingContext *c, int32_t yearly)
{
    int32_t months, missing, start;
    if (*c->kingdom_fixed != 0) {
        set(c, P_KINGDOM, 0x32);
        return;
    }
    months = get(c, P_KINGDOM_MONTHS) + 1;
    set(c, P_KINGDOM_MONTHS, months);
    if (months > 0xb)
        set(c, P_KINGDOM_MONTH_FLAG, 0);
    if (yearly != 0) {
        set(c, P_LOST_TRIBUTE, 0);
        set(c, P_LOST_GOALS, 0);
        set(c, P_LOST_OTHER, 0);
        if (*c->robber_warning > 1 || *c->kingdom_penalty != 0)
            add(c, P_KINGDOM, -1);
        if (get(c, P_IN_DEBT) == 0) {
            if (get(c, P_TRIBUTE_DUE_B) < get(c, P_TRIBUTE_DUE_A))
                add(c, P_KINGDOM, 1);
        } else {
            const int32_t years = get(c, P_DEBT_YEARS);
            add(c, P_KINGDOM, years < 2 ? -3 : years < 3 ? -5 : -8);
        }
        missing = get(c, P_TRIBUTE_PAID) - get(c, P_TRIBUTE_SENT);
        if (get(c, P_TRIBUTE_SENT) == 0) {
            if (missing > 0) {
                add(c, P_KINGDOM, -missing);
                set(c, P_LOST_TRIBUTE, missing);
            }
        } else if (missing > 0) {
            add(c, P_KINGDOM, -missing);
            set(c, P_LOST_TRIBUTE, missing + 1);
        } else if (missing < 0) {
            add(c, P_KINGDOM, 1);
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
            const int32_t last = get(c, P_KINGDOM_LAST), now = get(c, P_KINGDOM);
            if (last < now)
                set(c, P_KINGDOM_TREND, 2);
            else if (last == now)
                set(c, P_KINGDOM_TREND, 1);
            else
                set(c, P_KINGDOM_TREND, 0);
            set(c, P_KINGDOM_LAST, get(c, P_KINGDOM));
        }
    }
    clamp_rating(c, P_KINGDOM);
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
    set(c, P_MONUMENT, value);
    if (value < 0)
        set(c, P_MONUMENT, 0);
    if (get(c, P_MONUMENT) > 100)
        set(c, P_MONUMENT, 100);
    set(c, P_MONUMENT_RESET, 0);
}
