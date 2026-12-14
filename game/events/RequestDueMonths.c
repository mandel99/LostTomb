/* Months left before a request has to be sent. */
#include "events/RequestDueMonths.h"

int32_t RequestMonthsUntilDue(const ScenarioEvent *event,
    const EventCalendarView *calendar, const RequestTravelContext *travel)
{
    const int32_t remaining = EventMonthsRemaining(event, calendar);
    int32_t months = RequestTravelMonths(travel, event);

    if (months < 1) {
        months = 12;
    }
    months = remaining - ((const uint8_t *)event)[0x61] - months + 6;
    return months < 1 ? 1 : months;
}
