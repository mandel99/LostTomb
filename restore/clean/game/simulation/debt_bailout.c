/* Kingdom bailout and the kingdom's invasion at zero rating. */
#include "pharaoh/simulation/debt_bailout.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"
#include "pharaoh/ui/message_ids.h"

static int32_t get32(const uint8_t *p, size_t o)
{
    int32_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static void put32(uint8_t *p, size_t o, int32_t v)
{
    memcpy(p + o, &v, sizeof v);
}

static uint8_t *player(const PharaohDebtBailoutState *s)
{
    return s->players + (size_t)*s->current_player * 0x49d8u;
}

void pharaoh_city_debt_bailout_tick(const PharaohDebtBailoutState *s,
    const PharaohDebtBailoutOperations *o)
{
    uint8_t *p = player(s);
    int32_t message = -1;

    if (get32(p, 0x0c) >= 0) {
        put32(p, 0x482c, 0);
        put32(p, 0x4830, 0);
        put32(p, 0x449c, 0);
    } else if (get32(p, 0x4498) == 0) {
        const int32_t percent = s->bailout_percent[*s->difficulty];
        put32(p, 0x0c, get32(p, 0x0c) + pharaoh_adjust_by_percentage(*s->bailout_amount, percent));
        put32(p, 0x4458, get32(p, 0x4458) + pharaoh_adjust_by_percentage(*s->bailout_amount,
            s->bailout_percent[*s->difficulty]));
        o->finance_totals(o->user_data);
        o->finance_tribute(o->user_data);
        p = player(s);
        put32(p, 0x4498, 1);
        if (*s->bailout_amount >= 1) {
            *s->event_popup = 1;
            if (get32(p, 0x444c) != 10) {
                o->post(o->user_data, 0x73);
                o->reduce_prosperity(o->user_data);
            } else {
                message = MessageOutOfMoneyAgain;
            }
        }
    } else if (get32(p, 0x449c) == 0) {
        put32(p, 0x449c, 1);
        message = MessageDebtAgain;
    }
    if (message >= 0) {
        *s->event_popup = 1;
        o->post(o->user_data, message);
    }
    p = player(s);
    if (get32(p, 0x42d8) != 0) {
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
