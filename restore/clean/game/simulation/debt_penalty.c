/* Monthly kingdom penalty for a city in debt. */
#include "pharaoh/simulation/debt_penalty.h"

#include <string.h>

#include "pharaoh/simulation/culture_ratings.h"
#include "pharaoh/ui/message_ids.h"

static int32_t get(const uint8_t *p, size_t offset)
{
    int32_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

static void put(uint8_t *p, size_t offset, int32_t v)
{
    memcpy(p + offset, &v, sizeof v);
}

void pharaoh_city_debt_month_tick(PharaohDebtPenaltyContext *c)
{
    uint8_t *p = c->players + (size_t)*c->current_player * 0x49d8u;
    int32_t months, years;

    if (get(p, 0x0c) >= 0) {
        put(p, 0x482c, 0);
        put(p, 0x4830, 0);
        return;
    }
    months = get(p, 0x482c) + 1;
    put(p, 0x482c, months);
    if (months == 0 || months % 12 != 0) {
        return;
    }
    years = get(p, 0x4830) + 1;
    put(p, 0x4830, years);
    if (years > 9) {
        years = 10;
    }
    pharaoh_city_ratings_change_kingdom(c->kingdom_rating,
        c->penalties[years + *c->difficulty * 10]);
    *c->event_popup = 1;
    pharaoh_city_message_post(c->messages, MessageDebtAnniversary, 0, 0, NULL, 0);
}
