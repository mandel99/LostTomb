/* Kingdom bailout and the kingdom's invasion at zero rating. */
#include "simulation/DebtBailout.h"

#include <stdbool.h>
#include "scenario/PlayerRecord.h"
#include <stddef.h>

#include "core/PercentageAdjust.h"
#include "ui/MessageIds.h"

static ScenarioPlayerRuntime *Player(const DebtBailoutState *s)
{
    return (ScenarioPlayerRuntime *)(void *)s->players + *s->currentPlayer;
}

void CityDebtBailoutTick(const DebtBailoutState *s,
    const DebtBailoutOperations *o)
{
    ScenarioPlayerRuntime *p = Player(s);
    int32_t message = -1;

    if (p->treasury >= 0) {
        p->debtMonths = 0;
        p->debtYears = 0;
        p->debtWarningShown = 0;
    } else if (p->bailoutReceived == 0) {
        const int32_t percent = s->bailoutPercent[*s->difficulty];
        p->treasury = p->treasury + AdjustByPercentage(*s->bailoutAmount, percent);
        p->carriedIncomeCurrentYear += (uint32_t)AdjustByPercentage(*s->bailoutAmount,
            s->bailoutPercent[*s->difficulty]);
        o->financeTotals(o->userData);
        o->financeTribute(o->userData);
        p = Player(s);
        p->bailoutReceived = 1;
        if (*s->bailoutAmount >= 1) {
            *s->eventPopup = 1;
            if (p->initialRank != 10) {
                o->post(o->userData, MessageAdditionalFunds);
                o->reduceProsperity(o->userData);
            } else {
                message = MessageOutOfMoney;
            }
        }
    } else if (p->debtWarningShown == 0) {
        p->debtWarningShown = 1;
        message = MessageDebt;
    }
    if (message >= 0) {
        *s->eventPopup = 1;
        o->post(o->userData, message);
    }
    p = Player(s);
    if (p->kingdomRating != 0) {
        return;
    }
    for (ScenarioEvent *e = ScenarioInvasionNext(s->events, *s->eventCount, NULL,
            false, s->invasionSearchFlag, s->currentEventIndex);
            e != NULL; e = ScenarioInvasionNext(s->events, *s->eventCount, e, false,
                s->invasionSearchFlag, s->currentEventIndex)) {
        if ((e->flags & 0x10u) == 0) {
            continue;
        }
        if ((e->flags & 4u) == 0) {
            const int16_t kind = e->itemRuntimeValue;
            e->yearValue = 0;
            e->yearMin = -1;
            e->yearMax = -1;
            o->scheduleFollowup(o->userData, e, e->id, (int16_t)(kind != 3 ? 0xb5 : 0xab));
            o->calledOff(o->userData, e);
            e->month = 0x0c;
        }
        return;
    }
}
