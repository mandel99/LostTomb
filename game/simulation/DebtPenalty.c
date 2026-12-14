/* Monthly kingdom penalty for a city in debt. */
#include "simulation/DebtPenalty.h"

#include "scenario/PlayerRecord.h"
#include "simulation/CultureRatings.h"
#include "ui/MessageIds.h"

void CityDebtMonthTick(DebtPenaltyContext *c)
{
    ScenarioPlayerRuntime *p = (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
    int32_t months, years;

    if (p->treasury >= 0) {
        p->debtMonths = 0;
        p->debtYears = 0;
        return;
    }
    months = p->debtMonths + 1;
    p->debtMonths = months;
    if (months == 0 || months % 12 != 0) {
        return;
    }
    years = p->debtYears + 1;
    p->debtYears = years;
    if (years > 9) {
        years = 10;
    }
    CityRatingsChangeKingdom(c->kingdomRating,
        c->penalties[years + *c->difficulty * 10]);
    *c->eventPopup = 1;
    CityMessagePost(c->messages, MessageDebtAnniversary, 0, 0, NULL, 0);
}
