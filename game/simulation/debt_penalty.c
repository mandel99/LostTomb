/* Monthly kingdom penalty for a city in debt. */
#include "pharaoh/simulation/debt_penalty.h"

#include "pharaoh/scenario/player_record.h"
#include "pharaoh/simulation/culture_ratings.h"
#include "pharaoh/ui/message_ids.h"

void pharaoh_city_debt_month_tick(PharaohDebtPenaltyContext *c)
{
    PharaohScenarioPlayerRuntime *p = (PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player;
    int32_t months, years;

    if (p->treasury >= 0) {
        p->debt_months = 0;
        p->debt_years = 0;
        return;
    }
    months = p->debt_months + 1;
    p->debt_months = months;
    if (months == 0 || months % 12 != 0) {
        return;
    }
    years = p->debt_years + 1;
    p->debt_years = years;
    if (years > 9) {
        years = 10;
    }
    pharaoh_city_ratings_change_kingdom(c->kingdom_rating,
        c->penalties[years + *c->difficulty * 10]);
    *c->event_popup = 1;
    pharaoh_city_message_post(c->messages, MessageDebtAnniversary, 0, 0, NULL, 0);
}
