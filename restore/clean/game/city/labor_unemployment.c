#include "pharaoh/city/labor_unemployment.h"
#include "pharaoh/ui/message_ids.h"

enum {
    SENATE_INCREASE_LIMIT = 5,
    PERCENT_SCALE = 100,
    WORKERS_MESSAGE_DELAY = 6
};

/* 0x00459350: allocate labor, smooth the senate unemployment figure and
   announce a new worker shortage once the scenario has started. */
void pharaoh_city_labor_update_unemployment(const PharaohUnemploymentContext *context)
{
    const int32_t prior_shortage = context->cities[*context->current_player].workers_needed;
    PharaohUnemploymentCity *city;
    int32_t current, previous;

    (void)pharaoh_city_labor_allocate_categories(context->labor);
    city = &context->cities[*context->current_player];
    current = city->unemployment_percentage;
    previous = city->unemployment_percentage_for_senate;
    if (current < previous || current - SENATE_INCREASE_LIMIT < previous) {
        city->unemployment_percentage_for_senate = current;
    } else {
        city->unemployment_percentage_for_senate = previous + SENATE_INCREASE_LIMIT;
    }
    if (city->unemployment_percentage_for_senate > PERCENT_SCALE) {
        city->unemployment_percentage_for_senate = PERCENT_SCALE;
    }
    if (prior_shortage == 0 && city->workers_needed > 0 &&
        (int32_t)*context->scenario_start_year <= *context->current_year &&
        *context->workers_message_delay < 1) {
        *context->workers_message_delay = WORKERS_MESSAGE_DELAY;
        pharaoh_city_message_post(context->messages, MessageInsufficientWorkforce, 0, 0, NULL, 0);
    }
}
