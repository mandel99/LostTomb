/* Follow-up events scheduled by a parent event. */
#include "pharaoh/events/event_followup.h"

#include <string.h>
#include "pharaoh/events/event_queries.h"

static void fixed_range(const PharaohScenarioValue *value, int16_t fixed, int16_t min,
    int16_t max, int16_t *low, int16_t *high)
{
    if (fixed < 0) {
        *low = min;
        *high = max;
    } else if (pharaoh_scenario_value_choice_count(value) == 1) {
        *low = fixed;
        *high = fixed;
    } else {
        *low = -1;
        *high = -1;
    }
}

void pharaoh_event_schedule_followup(const PharaohEventFollowupContext *c,
    const PharaohEventFollowupOperations *o, const PharaohScenarioEvent *parent,
    int32_t template_id, int16_t reason)
{
    const PharaohScenarioEvent *template_event =
        pharaoh_scenario_event_by_id(c->events, (size_t)*c->event_count, template_id);
    PharaohScenarioEvent *e;
    int16_t id, low, high, delay, years;
    int32_t month;

    if (template_event == NULL) {
        return;
    }
    e = o->append(o->user_data, 0);
    if (e == NULL) {
        return;
    }
    id = e->id;
    memcpy(e, template_event, 0x7c);
    e->id = id;
    o->reset(o->user_data, e);
    e->flags = 8;
    if (pharaoh_event_uses_trade_city(e) == pharaoh_event_uses_trade_city(parent)) {
        fixed_range(&e->route, e->route_value, e->route_min, e->route_max, &low, &high);
        if (low <= parent->route_runtime_value && parent->route_runtime_value <= high) {
            e->route_runtime_value = parent->route_runtime_value;
        }
    }
    if (pharaoh_event_type_uses_resource(e) && pharaoh_event_type_uses_resource(parent)
            && o->resource_in_range(o->user_data, e, parent->item_runtime_value) != 0) {
        fixed_range(&e->item, e->item_value, e->item_min, e->item_max, &low, &high);
        if (low <= parent->item_runtime_value && parent->item_runtime_value <= high) {
            e->item_runtime_value = parent->item_runtime_value;
        }
    }
    e->parent_phrase = reason;
    e->parent_id = parent->id;
    e->parent_city = pharaoh_event_uses_trade_city(parent) ? (uint8_t)parent->route_runtime_value : 0;
    e->parent_amount = parent->amount_runtime_value;
    e->parent_item = parent->item_runtime_value;
    e->parent_phrase_variant = parent->phrase_variant;
    delay = e->year_runtime_value;
    month = (*c->month + delay) % 12;
    years = (int16_t)(delay / 12);
    e->month = (uint8_t)month;
    if ((month & 0xff) < *c->month) {
        ++years;
    }
    e->year_runtime_value = (int16_t)(*c->year - *c->start_year + years);
    if (delay == 0 && o->deferred_allows(o->user_data, e->id) == 0) {
        if (e->type == PHARAOH_EVENT_INVASION) {
            o->process_invasion(o->user_data, e);
        } else {
            o->process(o->user_data, e);
        }
    }
}
