/* Months left before a request has to be sent. */
#include "pharaoh/events/request_due_months.h"

int32_t pharaoh_request_months_until_due(const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar, const PharaohRequestTravelContext *travel)
{
    const int32_t remaining = pharaoh_event_months_remaining(event, calendar);
    int32_t months = pharaoh_request_travel_months(travel, event);

    if (months < 1) {
        months = 12;
    }
    months = remaining - ((const uint8_t *)event)[0x61] - months + 6;
    return months < 1 ? 1 : months;
}
