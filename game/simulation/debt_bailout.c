/* Kingdom bailout and the kingdom's invasion at zero rating. */
#include "pharaoh/simulation/debt_bailout.h"

#include <stdbool.h>
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/ui/message_ids.h"

static PharaohScenarioPlayerRuntime *player(const PharaohDebtBailoutState *s)
{
    return (PharaohScenarioPlayerRuntime *)(void *)s->players + *s->current_player;
}

void pharaoh_city_debt_bailout_tick(const PharaohDebtBailoutState *s,
    const PharaohDebtBailoutOperations *o)
{
    PharaohScenarioPlayerRuntime *p = player(s);
    int32_t message = -1;

    if (p->treasury >= 0) {
        p->debt_months = 0;
        p->debt_years = 0;
        p->debt_warning_shown = 0;
    } else if (p->bailout_received == 0) {
        const int32_t percent = s->bailout_percent[*s->difficulty];
        p->treasury = p->treasury + pharaoh_adjust_by_percentage(*s->bailout_amount, percent);
        p->carried_income_current_year += (uint32_t)pharaoh_adjust_by_percentage(*s->bailout_amount,
            s->bailout_percent[*s->difficulty]);
        o->finance_totals(o->user_data);
        o->finance_tribute(o->user_data);
        p = player(s);
        p->bailout_received = 1;
        if (*s->bailout_amount >= 1) {
            *s->event_popup = 1;
            if (p->initial_rank != 10) {
                o->post(o->user_data, 0x73);
                o->reduce_prosperity(o->user_data);
            } else {
                message = MessageOutOfMoney;
            }
        }
    } else if (p->debt_warning_shown == 0) {
        p->debt_warning_shown = 1;
        message = MessageDebt;
    }
    if (message >= 0) {
        *s->event_popup = 1;
        o->post(o->user_data, message);
    }
    p = player(s);
    if (p->kingdom_rating != 0) {
        return;
    }
    for (PharaohScenarioEvent *e = pharaoh_scenario_invasion_next(s->events, *s->event_count, NULL,
            false, s->invasion_search_flag, s->current_event_index);
            e != NULL; e = pharaoh_scenario_invasion_next(s->events, *s->event_count, e, false,
                s->invasion_search_flag, s->current_event_index)) {
        if ((e->flags & 0x10u) == 0) {
            continue;
        }
        if ((e->flags & 4u) == 0) {
            const int16_t kind = e->item_runtime_value;
            e->year_value = 0;
            e->year_min = -1;
            e->year_max = -1;
            o->schedule_followup(o->user_data, e, e->id, (int16_t)(kind != 3 ? 0xb5 : 0xab));
            o->called_off(o->user_data, e);
            e->month = 0x0c;
        }
        return;
    }
}
