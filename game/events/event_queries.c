#include "pharaoh/events/event_queries.h"

#include <stdlib.h>

static void event_random_remember(PharaohEventRandomState *random)
{
    random->history[random->history_index++] = random->random17bit;
    if (random->history_index >= 100) random->history_index = 0;
}

static void event_random_shift(PharaohEventRandomState *random)
{
    int32_t step;
    for (step = 0; step < 31; ++step) {
        uint32_t feedback1 = ((random->iv1 >> 4) ^ random->iv1) & 1u;
        uint32_t feedback2 = ((random->iv2 >> 4) ^ random->iv2) & 1u;
        random->iv1 >>= 1;
        random->iv2 >>= 1;
        if (feedback1 != 0u) random->iv1 |= UINT32_C(0x40000000);
        if (feedback2 != 0u) random->iv2 |= UINT32_C(0x40000000);
    }
}

static void event_random_refresh(PharaohEventRandomState *random)
{
    random->random13bit = random->iv1 & 7u;
    random->random215bit = random->iv2 & UINT32_C(0x7fff);
    random->random115bit = random->iv1 & UINT32_C(0x7fff);
    random->random17bit = random->iv1 & UINT32_C(0x7f);
    random->random27bit = random->iv2 & UINT32_C(0x7f);
    random->random23bit = random->iv2 & 7u;
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x004487F0. */
uint32_t pharaoh_scenario_value_choose(PharaohScenarioValue *value,
    uint32_t incoming_eax, PharaohEventRandomState *random)
{
    int32_t fixed = value->fixed;
    int32_t minimum;
    int32_t maximum;
    int32_t divisor;
    uint32_t result = incoming_eax;
    if (fixed >= 0) {
        if (value->min < 0) {
            value->value = (int16_t)fixed;
            return result;
        }
    } else {
        minimum = value->min;
        maximum = value->max;
        if (minimum >= 0 && maximum >= 0 && maximum == minimum) {
            value->value = (int16_t)fixed;
            return 1;
        }
    }
    event_random_remember(random);
    event_random_shift(random);
    event_random_refresh(random);
    fixed = value->fixed;
    if (fixed < 0) {
        minimum = value->min;
        maximum = value->max;
        divisor = maximum - minimum;
        if (divisor == 0) abort();
        result = (uint32_t)((int32_t)random->random115bit / divisor);
        value->value = (int16_t)((int32_t)random->random115bit % divisor +
            minimum);
        return result;
    }
    minimum = value->min;
    divisor = minimum < 0 ? 1 : (value->max >= 0 ? 3 : 2);
    result = random->random115bit / (uint32_t)divisor;
    switch (random->random115bit % (uint32_t)divisor) {
        case 0:
            value->value = (int16_t)fixed;
            break;
        case 1:
            value->value = (int16_t)minimum;
            break;
        default:
            result = (uint32_t)(uint16_t)value->max;
            value->value = (int16_t)result;
            break;
    }
    return result;
}

/* Complete five-callee C translation of Pharaoh.exe 0x00448A90. */
uint32_t pharaoh_scenario_event_reset(PharaohScenarioEvent *event,
    PharaohEventRandomState *random, int16_t civic_entry_x,
    int16_t civic_entry_y)
{
    int32_t front;
    event->flags &= ~UINT32_C(4);
    (void)pharaoh_scenario_value_choose(&event->item, 0, random);
    (void)pharaoh_scenario_value_choose(&event->amount, 0, random);
    (void)pharaoh_scenario_value_choose(&event->year, 0, random);
    (void)pharaoh_scenario_value_choose(&event->route, 0, random);
    (void)pharaoh_scenario_value_choose(&event->invasion, 0, random);
    event->invasion_warnings_shown = 0;
    event->state = 0;
    event->months_left = (int16_t)((uint16_t)event->month +
        (uint16_t)event->year.value);
    event->parent_id = -1;
    event->parent_phrase = -1;
    event->is_active = 0;
    event->can_comply_shown = 0;
    event->parent_city = 0;
    if (event->type == PHARAOH_EVENT_EARTHQUAKE) {
        for (front = 0; front < 4; ++front) {
            event->data.earthquake.locations[front * 2] = civic_entry_x;
            event->data.earthquake.locations[front * 2 + 1] = civic_entry_y;
        }
    }
    event_random_remember(random);
    event_random_shift(random);
    random->random17bit = random->iv1 & UINT32_C(0x7f);
    event->months_margin = (uint8_t)((random->iv1 & UINT32_C(0x7fff)) % 5u + 4u);
    event_random_remember(random);
    event_random_shift(random);
    event_random_refresh(random);
    event->coin = (uint8_t)(random->iv1 & 1u);
    return random->random23bit;
}

enum {
    EVENT_FLAG_BY_FAVOUR = 0x10,
    EVENT_INVADER_ENEMY = 1,
    EVENT_INVADER_EGYPT = 2,
    EVENT_INVADER_PHARAOH = 3,
    EVENT_INVADER_BEDOUINS = 4,
    EVENT_CITY_STATUS_SUBTYPE_COUNT = 5,
    EVENT_MESSAGE_SUBTYPE_COUNT = 4,
    EVENT_REQUEST_FESTIVAL_SUBTYPE = 3,
    EVENT_INVASION_PHRASE_FIRST_ROUTE = 9,
    LANG_GROUP_CITY_STATUS_EVENTS = 35,
    LANG_GROUP_REQUEST_KINDS = 149,
    LANG_GROUP_MESSAGE_EVENTS = 150
};

/* Native event-type property bytes at 0x005D9C18, 0x005D9C38,
 * 0x005D9C78 and 0x005D9E00. The four accessors below are complete C
 * translations of Pharaoh.exe 0x00449370, 0x00449380, 0x004493C0 and
 * 0x00449620 respectively. Native callers supply an event type in 0..29. */
static const uint8_t event_type_uses_city[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 1, 1,
    0, 0, 1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

static const uint8_t event_type_is_invasion[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static const uint8_t event_type_uses_resource[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

/* Native resource editor tables at 0x005D9C58, 0x005D9C98 and
 * 0x005D9D10. These are distinct from the property byte at 0x005D9C78. */
static const uint8_t event_type_resource_enabled[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

static const int32_t event_type_resource_minimum[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
    1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};

static const int32_t event_type_resource_maximum[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 38, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 36, 36,
    36, 36, 0, 0, 0, 0, 0, 0, 38, 0, 0, 0, 0, 0, 0
};

static const uint32_t event_type_resource_group[PHARAOH_EVENT_TYPE_COUNT] = {
    UINT32_MAX, 23, 34, UINT32_MAX, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, 23, 23,
    23, 23, UINT32_MAX, UINT32_MAX, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, 23, UINT32_MAX,
    UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX, UINT32_MAX
};

static const uint8_t event_type_has_amount[PHARAOH_EVENT_TYPE_COUNT] = {
    0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 1, 1, 1
};

bool pharaoh_event_type_uses_city(const PharaohScenarioEvent *event)
{
    return event_type_uses_city[event->type] != 0u;
}

bool pharaoh_event_type_is_invasion(const PharaohScenarioEvent *event)
{
    return event_type_is_invasion[event->type] != 0u;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00449390. */
bool pharaoh_event_uses_trade_city(const PharaohScenarioEvent *event)
{
    return pharaoh_event_type_uses_city(event) &&
        !pharaoh_event_type_is_invasion(event);
}

bool pharaoh_event_type_uses_resource(const PharaohScenarioEvent *event)
{
    return event_type_uses_resource[event->type] != 0u;
}

/* Complete C translations of Pharaoh.exe 0x004493B0, 0x004493D0 and
 * 0x004493E0. Native callers supply an event type in 0..29. */
bool pharaoh_event_type_resource_enabled(const PharaohScenarioEvent *event)
{
    return event_type_resource_enabled[event->type] != 0u;
}

int32_t pharaoh_event_type_resource_minimum(const PharaohScenarioEvent *event)
{
    return event_type_resource_minimum[event->type];
}

int32_t pharaoh_event_type_resource_maximum(const PharaohScenarioEvent *event)
{
    return event_type_resource_maximum[event->type];
}

/* Complete C translation of Pharaoh.exe 0x004495C0. */
uint32_t pharaoh_event_type_resource_group(const PharaohScenarioEvent *event)
{
    return event_type_resource_group[event->type];
}

bool pharaoh_event_type_has_amount(const PharaohScenarioEvent *event)
{
    return event_type_has_amount[event->type] != 0u;
}

static int32_t subtype_text(const PharaohScenarioEvent *event,
    uint8_t subtype_count, int32_t first, int32_t step)
{
    if (event->subtype >= subtype_count) {
        return -1;
    }
    return first + step * event->subtype;
}

static size_t sender_index(const PharaohScenarioEvent *event)
{
    return event->sender_faction != 0u ? 1u : 0u;
}

int32_t pharaoh_event_announcement_text(const PharaohScenarioEvent *event)
{
    static const int32_t request_text[PHARAOH_REQUEST_SUBTYPE_COUNT] = {
        0x35, 0x11, 0x23, 0x47, 0x59, 0x6b, 0x7d
    };
    static const int32_t invasion_text[4] = { 0xbe, 0xb4, 0xaa, 0x107 };

    switch (event->type) {
    case PHARAOH_EVENT_REQUEST:
        if (event->subtype < PHARAOH_REQUEST_SUBTYPE_COUNT)
            return request_text[event->subtype] -
                (event->sender_faction != 0u ? 1 : 0);
        break;
    case PHARAOH_EVENT_INVASION:
        if (event->item.value >= 1 && event->item.value <= 4)
            return invasion_text[event->item.value - 1];
        break;
    case PHARAOH_EVENT_EARTHQUAKE: return 0xda;
    case PHARAOH_EVENT_SEA_TRADE_PROBLEM: return 0xde;
    case PHARAOH_EVENT_LAND_TRADE_PROBLEM: return 0xe2;
    case PHARAOH_EVENT_WAGE_INCREASE: return 0xe6;
    case PHARAOH_EVENT_WAGE_DECREASE: return 0xea;
    case PHARAOH_EVENT_CONTAMINATED_WATER: return 0xee;
    case PHARAOH_EVENT_GOLD_MINE_COLLAPSE: return 0xf2;
    case PHARAOH_EVENT_DEMAND_INCREASE: return 0xd2;
    case PHARAOH_EVENT_DEMAND_DECREASE: return 0xd6;
    case PHARAOH_EVENT_PRICE_INCREASE: return 0xca;
    case PHARAOH_EVENT_PRICE_DECREASE: return 0xce;
    case PHARAOH_EVENT_REPUTATION_INCREASE: return 0xc2;
    case PHARAOH_EVENT_REPUTATION_DECREASE: return 0xc6;
    case PHARAOH_EVENT_CITY_STATUS_CHANGE:
        if (event->subtype < EVENT_CITY_STATUS_SUBTYPE_COUNT)
            return 0x81 + 4 * event->subtype;
        break;
    case PHARAOH_EVENT_MESSAGE:
        if (event->subtype < EVENT_MESSAGE_SUBTYPE_COUNT)
            return 0x95 + 4 * event->subtype;
        break;
    case PHARAOH_EVENT_FLOOD_WORSE: return 0xfa;
    case PHARAOH_EVENT_FLOOD_BETTER: return 0xfe;
    case PHARAOH_EVENT_GIFT_FROM_PHARAOH:
        return 0x125 - (event->sender_faction != 0u ? 1 : 0);
    default:
        break;
    }
    return -1;
}

static const PharaohRequestMessageRule *request_rule(
    const PharaohEventQueryContext *context, const PharaohScenarioEvent *event)
{
    if (context->request_rules == NULL ||
        event->subtype >= PHARAOH_REQUEST_SUBTYPE_COUNT) {
        return NULL;
    }
    return &context->request_rules[event->subtype];
}

static const PharaohRequestMessageRule *followup_request_rule(
    const PharaohEventQueryContext *context, const PharaohScenarioEvent *event)
{
    if (event->type != PHARAOH_EVENT_REQUEST) {
        return NULL;
    }
    return request_rule(context, event);
}

static const PharaohEventTypeText *type_text(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    if (context->type_texts == NULL || event->type >= PHARAOH_EVENT_TYPE_COUNT) {
        return NULL;
    }
    return &context->type_texts[event->type];
}

static int32_t invader_text(const PharaohScenarioEvent *event, int32_t enemy,
    int32_t egypt, int32_t pharaoh, int32_t bedouins)
{
    switch ((uint16_t)event->item_value) {
        case EVENT_INVADER_ENEMY:
            return enemy;
        case EVENT_INVADER_EGYPT:
            return egypt;
        case EVENT_INVADER_PHARAOH:
            return pharaoh;
        case EVENT_INVADER_BEDOUINS:
            return bedouins;
        default:
            return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0044C0D0. */
const PharaohScenarioEvent *pharaoh_scenario_event_by_id(
    const PharaohScenarioEvent *events, size_t count, int32_t id)
{
    /* The native compares the stored count as a signed int32_t. */
    if (id < 0 || id >= (int32_t)count || events == NULL) {
        return NULL;
    }
    return &events[id];
}

/* Complete full-EAX one-callee C translation of Pharaoh.exe 0x004496D0. */
uint32_t pharaoh_event_link_distinct_result(
    const PharaohScenarioEvent *events, size_t count,
    const PharaohScenarioEvent *event, int32_t linked_id)
{
    const PharaohScenarioEvent *linked =
        pharaoh_scenario_event_by_id(events, count, linked_id);
    if (linked == NULL) return 0;
    if ((linked->flags & 1u) == 0u)
        return (uint32_t)(uintptr_t)linked & UINT32_C(0xffffff00);
    return ((uint32_t)(int32_t)event->id & UINT32_C(0xffffff00)) |
        (uint32_t)(linked_id != event->id);
}

/* Complete C translation of Pharaoh.exe 0x0044BB90. */
PharaohScenarioEvent *pharaoh_scenario_invasion_next(
    PharaohScenarioEvent *events, int32_t count,
    const PharaohScenarioEvent *previous, bool create,
    uint8_t *invasion_search_flag, int32_t *current_event_index)
{
    const int32_t first = previous != NULL ? previous->id + 1 : 0;
    int32_t index = first;

    *invasion_search_flag = 1;
    while (index < count) {
        PharaohScenarioEvent *event = &events[index];
        if (event->type == PHARAOH_EVENT_INVASION) {
            event->id = (int16_t)index;
            *current_event_index = index;
            return event;
        }
        ++index;
    }
    if (create && first < 140) {
        events[index].id = (int16_t)index;
        *current_event_index = index;
        return &events[140];
    }
    --*current_event_index;
    return NULL;
}

/* Complete C translation of Pharaoh.exe 0x0044C100. */
int32_t pharaoh_scenario_event_months_left(
    const PharaohScenarioEvent *event)
{
    return event->months_left;
}

/* Complete C translation of Pharaoh.exe 0x0044BD20. */
bool pharaoh_scenario_earthquake_tile_free(const uint32_t *terrain,
    int32_t map_grid_start, int32_t x, int32_t y)
{
    return (terrain[map_grid_start + y * 228 + x] & 0x206u) == 0u;
}

/* Complete C translation of Pharaoh.exe 0x0044BB40. The native event store
 * reserves record 140 as a directly addressable invasion slot. */
PharaohScenarioEvent *pharaoh_scenario_invasion_event_at(
    PharaohScenarioEvent *events, size_t count, int32_t index)
{
    if (index == 140) return &events[140];
    if (index < 0 || (size_t)index >= count) return NULL;
    return events[index].type == PHARAOH_EVENT_INVASION ? &events[index] : NULL;
}

/* Complete C translation of Pharaoh.exe 0x0044BD00. */
int32_t pharaoh_scenario_count_earthquake_events(
    const PharaohScenarioEvent *events, size_t count)
{
    size_t index;
    int32_t result = 0;
    for (index = 0; index < count; ++index)
        if (events[index].type == PHARAOH_EVENT_EARTHQUAKE) ++result;
    return result;
}

static const PharaohScenarioEvent *event_by_id(
    const PharaohEventQueryContext *context, int32_t id)
{
    return pharaoh_scenario_event_by_id(
        context->events, context->event_count, id);
}

bool pharaoh_event_parent_by_favour(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohScenarioEvent *parent = event_by_id(context, event->parent_id);
    return parent != NULL && (parent->flags & EVENT_FLAG_BY_FAVOUR) != 0u;
}

int32_t pharaoh_event_reason_group(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event, int32_t action)
{
    switch (action) {
        case 0:
            return pharaoh_event_reason_group_completed(context, event);
        case 1:
            return pharaoh_event_reason_group_refused(context, event);
        case 2:
            return pharaoh_event_reason_group_too_late(context, event);
        case 3:
            return pharaoh_event_reason_group_defeat(context, event);
        default:
            return -1;
    }
}

int32_t pharaoh_event_reason_group_completed(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = request_rule(context, event);
    const PharaohEventTypeText *text = type_text(context, event);
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return rule != NULL ? rule->completed_group : -1;
        case PHARAOH_EVENT_INVASION:
            return invader_text(event, 32, 33, 34, 50);
        case PHARAOH_EVENT_CITY_STATUS_CHANGE:
            return subtype_text(event, EVENT_CITY_STATUS_SUBTYPE_COUNT, 23, 1);
        case PHARAOH_EVENT_MESSAGE:
            return subtype_text(event, EVENT_MESSAGE_SUBTYPE_COUNT, 28, 1);
        default:
            return text != NULL ? text->reason_group : -1;
    }
}

int32_t pharaoh_event_reason_group_refused(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = followup_request_rule(context, event);
    if (rule != NULL) {
        return rule->refused_group;
    }
    return event->type == PHARAOH_EVENT_GIFT_FROM_PHARAOH ? 51 : -1;
}

int32_t pharaoh_event_reason_group_too_late(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = followup_request_rule(context, event);
    if (rule != NULL) {
        return rule->too_late_group;
    }
    return event->type == PHARAOH_EVENT_GIFT_FROM_PHARAOH ? 52 : -1;
}

int32_t pharaoh_event_reason_group_defeat(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = followup_request_rule(context, event);
    return rule != NULL ? rule->defeat_group : -1;
}

int32_t pharaoh_event_reason_column(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = request_rule(context, event);
    const PharaohEventTypeText *text = type_text(context, event);
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return rule != NULL ? rule->reason_column : -1;
        case PHARAOH_EVENT_INVASION:
            return invader_text(event, 16, 17, 18, 34);
        case PHARAOH_EVENT_CITY_STATUS_CHANGE:
            return subtype_text(event, EVENT_CITY_STATUS_SUBTYPE_COUNT, 7, 1);
        case PHARAOH_EVENT_MESSAGE:
            return subtype_text(event, EVENT_MESSAGE_SUBTYPE_COUNT, 12, 1);
        default:
            return text != NULL ? text->reason_column : -1;
    }
}

int32_t pharaoh_event_message_text_completed(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = request_rule(context, event);
    const PharaohEventTypeText *text = type_text(context, event);
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return rule != NULL ? rule->completed[sender_index(event)] : -1;
        case PHARAOH_EVENT_INVASION:
            return invader_text(event, 189, 179, 169, 262);
        case PHARAOH_EVENT_CITY_STATUS_CHANGE:
            return subtype_text(event, EVENT_CITY_STATUS_SUBTYPE_COUNT, 128, 4);
        case PHARAOH_EVENT_MESSAGE:
            return subtype_text(event, EVENT_MESSAGE_SUBTYPE_COUNT, 148, 4);
        case PHARAOH_EVENT_GIFT_FROM_PHARAOH:
            return 287 - (int32_t)sender_index(event);
        default:
            return text != NULL ? text->completed : -1;
    }
}

int32_t pharaoh_event_message_text_refused(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = followup_request_rule(context, event);
    if (rule != NULL) {
        return rule->refused[sender_index(event)];
    }
    return event->type == PHARAOH_EVENT_GIFT_FROM_PHARAOH
        ? 291 - (int32_t)sender_index(event) : -1;
}

int32_t pharaoh_event_message_text_too_late(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = followup_request_rule(context, event);
    if (rule != NULL) {
        return rule->too_late[sender_index(event)];
    }
    return event->type == PHARAOH_EVENT_GIFT_FROM_PHARAOH
        ? 289 - (int32_t)sender_index(event) : -1;
}

int32_t pharaoh_event_message_text_defeat(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    const PharaohRequestMessageRule *rule = followup_request_rule(context, event);
    return rule != NULL ? rule->defeat[sender_index(event)] : -1;
}

int32_t pharaoh_event_reason_phrase(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event, int32_t action)
{
    int32_t id;
    int32_t variant;
    bool use_action_text = false;
    const PharaohScenarioEvent *next;

    switch (action) {
        case 0: id = event->on_completed; variant = event->reason[0]; break;
        case 1: id = event->on_refusal; variant = event->reason[1]; break;
        case 2: id = event->on_too_late; variant = event->reason[2]; break;
        case 3: id = event->on_defeat; variant = event->reason[3]; break;
        default: return -1;
    }
    next = event_by_id(context, id);
    if (variant >= 6) {
        int32_t group;
        int32_t column;
        if (next == NULL) {
            return -1;
        }
        group = pharaoh_event_reason_group(context, event, action);
        column = pharaoh_event_reason_column(context, next);
        if (group < 0 || group >= PHARAOH_EVENT_REASON_GROUP_COUNT ||
            column < 0 || column >= PHARAOH_EVENT_REASON_COLUMN_COUNT ||
            context->reason_phrases == NULL) {
            variant = 0;
            use_action_text = true;
        } else {
            variant = context->reason_phrases[
                group * PHARAOH_EVENT_REASON_COLUMN_COUNT + column];
        }
    }
    if (!use_action_text) {
        if (variant >= 3 && variant <= 5 && next != NULL &&
            context->event_message_text != NULL && context->phrase_variant != NULL) {
            return context->phrase_variant(context->user_data,
                context->event_message_text(context->user_data, next), variant);
        }
        if (variant >= 6) {
            return -1;
        }
    }
    if (context->phrase_variant == NULL) {
        return -1;
    }
    switch (action) {
        case 0:
            return context->phrase_variant(context->user_data,
                pharaoh_event_message_text_completed(context, event), variant);
        case 1:
            return context->phrase_variant(context->user_data,
                pharaoh_event_message_text_refused(context, event), variant);
        case 2:
            return context->phrase_variant(context->user_data,
                pharaoh_event_message_text_too_late(context, event), variant);
        default:
            return context->phrase_variant(context->user_data,
                pharaoh_event_message_text_defeat(context, event), variant);
    }
}

static bool is_festival_supply(int32_t resource)
{
    if (resource >= PHARAOH_RESOURCE_MIN_FOOD &&
        resource < PHARAOH_RESOURCE_MAX_FOOD) {
        return true;
    }
    return resource == PHARAOH_RESOURCE_BEER || resource == PHARAOH_RESOURCE_LINEN ||
        resource == PHARAOH_RESOURCE_LUXURY_GOODS ||
        resource == PHARAOH_RESOURCE_DEBEN;
}

static bool is_building_material(int32_t resource)
{
    return resource == PHARAOH_RESOURCE_BRICKS ||
        resource == PHARAOH_RESOURCE_TIMBER || resource == PHARAOH_RESOURCE_STONE ||
        resource == PHARAOH_RESOURCE_LIMESTONE ||
        resource == PHARAOH_RESOURCE_GRANITE ||
        resource == PHARAOH_RESOURCE_SANDSTONE || resource == PHARAOH_RESOURCE_DEBEN;
}

/* Complete C translation of Pharaoh.exe 0x00449440. */
bool pharaoh_event_request_resource_allowed(
    const PharaohScenarioEvent *event, int32_t resource)
{
    switch (event->subtype) {
        case 0:
        case 6:
            return resource != PHARAOH_RESOURCE_TROOPS &&
                resource != PHARAOH_RESOURCE_GOLD && resource != PHARAOH_RESOURCE_UNUSED;
        case 1:
        case 2:
            return resource == PHARAOH_RESOURCE_TROOPS;
        case 3:
            return is_festival_supply(resource);
        case 4:
            return is_building_material(resource);
        case 5:
            return resource >= PHARAOH_RESOURCE_MIN_FOOD &&
                resource < PHARAOH_RESOURCE_MAX_FOOD;
        default:
            return false;
    }
}

/* Complete C translation of Pharaoh.exe 0x00449550. */
bool pharaoh_event_resource_in_range_native(
    const PharaohScenarioEvent *event, int32_t resource)
{
    if (resource < pharaoh_event_type_resource_minimum(event) ||
        resource >= pharaoh_event_type_resource_maximum(event)) {
        return false;
    }
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return pharaoh_event_request_resource_allowed(event, resource);
        case PHARAOH_EVENT_GIFT_FROM_PHARAOH:
            return pharaoh_event_gift_resource_allowed(resource);
        case PHARAOH_EVENT_DEMAND_INCREASE:
        case PHARAOH_EVENT_DEMAND_DECREASE:
        case PHARAOH_EVENT_PRICE_INCREASE:
        case PHARAOH_EVENT_PRICE_DECREASE:
            return resource != PHARAOH_RESOURCE_UNUSED &&
                resource != PHARAOH_RESOURCE_GOLD;
        default:
            return true;
    }
}

/* Complete C translation of Pharaoh.exe 0x004493F0. */
int32_t pharaoh_event_resource_list(const PharaohScenarioEvent *event,
    int32_t *resources)
{
    int32_t count = 0;
    for (int32_t resource = pharaoh_event_type_resource_minimum(event);
         resource < pharaoh_event_type_resource_maximum(event); ++resource) {
        if (pharaoh_event_resource_in_range_native(event, resource)) {
            resources[count++] = resource;
        }
    }
    return count;
}

bool pharaoh_event_resource_in_range(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event, int32_t resource)
{
    if (context->resource_min == NULL || context->resource_max == NULL ||
        resource < context->resource_min(context->user_data, event) ||
        resource >= context->resource_max(context->user_data, event)) {
        return false;
    }
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return pharaoh_event_request_resource_allowed(event, resource);
        case PHARAOH_EVENT_GIFT_FROM_PHARAOH:
            return context->gift_resource_allowed != NULL &&
                context->gift_resource_allowed(context->user_data, resource);
        case PHARAOH_EVENT_DEMAND_INCREASE:
        case PHARAOH_EVENT_DEMAND_DECREASE:
        case PHARAOH_EVENT_PRICE_INCREASE:
        case PHARAOH_EVENT_PRICE_DECREASE:
            return resource != PHARAOH_RESOURCE_UNUSED &&
                resource != PHARAOH_RESOURCE_GOLD;
        default:
            return true;
    }
}

int32_t pharaoh_event_resource_group(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event)
{
    if (context->type_properties == NULL || event->type >= PHARAOH_EVENT_TYPE_COUNT) {
        return -1;
    }
    return context->type_properties[event->type].resource_text_group;
}

/* Complete C translation of Pharaoh.exe 0x004495D0. */
bool pharaoh_event_has_months(const PharaohScenarioEvent *event)
{
    return event->type == PHARAOH_EVENT_REQUEST || event->type == PHARAOH_EVENT_INVASION;
}

/* Complete C translation of Pharaoh.exe 0x00449530. */
bool pharaoh_event_gift_resource_allowed(int32_t resource)
{
    return resource != PHARAOH_RESOURCE_TROOPS &&
        resource != PHARAOH_RESOURCE_UNUSED;
}

/* Complete C translation of Pharaoh.exe 0x00449600. */
bool pharaoh_event_has_followup(const PharaohScenarioEvent *event)
{
    return event->type == PHARAOH_EVENT_REQUEST && event->subtype != 0u &&
        event->subtype <= 2u;
}

/* Complete C translation of Pharaoh.exe 0x00449630. */
bool pharaoh_event_is_invasion_kind(const PharaohScenarioEvent *event)
{
    return event->type == PHARAOH_EVENT_INVASION;
}

/* Complete C translation of Pharaoh.exe 0x00449640. */
bool pharaoh_editor_event_has_subtype(const PharaohScenarioEvent *event)
{
    return event->type == PHARAOH_EVENT_REQUEST ||
        event->type == PHARAOH_EVENT_CITY_STATUS_CHANGE ||
        event->type == PHARAOH_EVENT_MESSAGE;
}

/* Complete logical-byte translation of Pharaoh.exe 0x00449660. */
bool pharaoh_editor_event_has_phrase_number(const PharaohScenarioEvent *event)
{
    int16_t route;
    if (event->type != PHARAOH_EVENT_INVASION) {
        return false;
    }
    if (event->route.fixed < 0) {
        route = event->route.max;
    } else if (event->route.min < 0) {
        route = event->route.fixed;
    } else {
        return false;
    }
    return route >= EVENT_INVASION_PHRASE_FIRST_ROUTE;
}

/* Complete C translation of Pharaoh.exe 0x00449690. */
bool pharaoh_editor_event_has_phrase_list(const PharaohScenarioEvent *event)
{
    return event->type == PHARAOH_EVENT_REQUEST &&
        event->subtype == EVENT_REQUEST_FESTIVAL_SUBTYPE;
}

/* Complete C translation of Pharaoh.exe 0x00449B00. */
int32_t pharaoh_editor_event_subtype_count(const PharaohScenarioEvent *event)
{
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return PHARAOH_REQUEST_SUBTYPE_COUNT;
        case PHARAOH_EVENT_CITY_STATUS_CHANGE:
            return EVENT_CITY_STATUS_SUBTYPE_COUNT;
        case PHARAOH_EVENT_MESSAGE:
            return EVENT_MESSAGE_SUBTYPE_COUNT;
        default:
            return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x00449710. */
void pharaoh_editor_event_set_type(PharaohScenarioEvent *event, int32_t type)
{
    const uint8_t next = (uint8_t)type;
    if (event->type == next) {
        return;
    }
    event->type = next;
    event->item.fixed = 1;
    event->item.min = -1;
    event->item.max = -1;
    if ((event->flags & EVENT_FLAG_BY_FAVOUR) != 0u &&
        next != PHARAOH_EVENT_INVASION) {
        event->flags = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004496B0. */
bool pharaoh_event_type_chains(const PharaohScenarioEvent *event)
{
    return event->type == PHARAOH_EVENT_REQUEST ||
        event->type == PHARAOH_EVENT_GIFT_FROM_PHARAOH;
}

/* Complete C translation of Pharaoh.exe 0x004495F0. The native entry ignores
 * its ECX receiver and writes only the logical true result. */
bool pharaoh_scenario_event_has_chain(const PharaohScenarioEvent *event)
{
    (void)event;
    return true;
}

/* Complete C translation of Pharaoh.exe 0x00449B30. */
int32_t pharaoh_event_subtype_group(const PharaohScenarioEvent *event)
{
    switch (event->type) {
        case PHARAOH_EVENT_REQUEST:
            return LANG_GROUP_REQUEST_KINDS;
        case PHARAOH_EVENT_CITY_STATUS_CHANGE:
            return LANG_GROUP_CITY_STATUS_EVENTS;
        case PHARAOH_EVENT_MESSAGE:
            return LANG_GROUP_MESSAGE_EVENTS;
        default:
            return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0044D750. Unsigned intermediates
 * preserve native 32-bit wraparound. */
int32_t pharaoh_event_months_remaining(const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar)
{
    const uint32_t event_year = (uint32_t)(int32_t)event->year.value;
    const uint32_t start_year = (uint32_t)(int32_t)*calendar->scenario_start_year;
    const uint32_t current_year = (uint32_t)*calendar->current_year;
    const uint32_t initial_months = (uint32_t)(int32_t)event->months_initial;
    const uint32_t event_month = event->month;
    const uint32_t current_month = (uint32_t)*calendar->current_month;
    return (int32_t)(initial_months +
        (event_year + start_year - current_year) * 12u +
        event_month - current_month);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x0044D6D0. */
uint32_t pharaoh_event_is_future_result(
    const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar)
{
    const uint32_t event_year =
        (uint32_t)(int32_t)event->year.value +
        (uint32_t)(int32_t)*calendar->scenario_start_year;
    const int32_t current_year = *calendar->current_year;

    if (current_year < (int32_t)event_year) {
        return (event_year & UINT32_C(0xFFFFFF00)) | UINT32_C(1);
    }
    if (current_year > (int32_t)event_year) {
        return event_year & UINT32_C(0xFFFFFF00);
    }
    return (uint32_t)(*calendar->current_month < (int32_t)event->month);
}

/* Complete logical-byte one-callee translation of Pharaoh.exe 0x0044D700.
 * Native consumers test AL; upper EAX bits are inherited register state. */
uint8_t pharaoh_event_is_running(const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar)
{
    uint32_t elapsed;
    if ((event->flags & UINT32_C(0x11)) != 0u) return 0;
    if ((uint8_t)pharaoh_event_is_future_result(event, calendar) != 0u)
        return 0;
    elapsed = (uint32_t)*calendar->current_year -
        (uint32_t)(int32_t)event->year.value -
        (uint32_t)(int32_t)*calendar->scenario_start_year;
    elapsed = elapsed * 12u - (uint32_t)event->month +
        (uint32_t)*calendar->current_month;
    return (uint8_t)((int32_t)elapsed <= (int32_t)event->months_initial);
}

/* Complete four-callee C translation of Pharaoh.exe 0x0044E6F0. */
void pharaoh_event_build_message_payload(const PharaohScenarioEvent *event,
    PharaohEventMessagePayload *payload,
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohScenarioEvent *events, size_t event_count,
    const PharaohEventCalendarView *calendar)
{
    uint16_t city_slot = (uint16_t)pharaoh_empire_city_for_trade_route(
        cities, (uint32_t)(int32_t)event->route.value);
    payload->city_slot = city_slot;
    payload->linked_city_slot = city_slot;
    payload->linked_amount = (uint16_t)event->amount.value;
    payload->linked_item = (uint16_t)event->item.value;
    payload->linked_phrase_variant = event->phrase_variant;
    if (pharaoh_scenario_event_by_id(
        events, event_count, event->parent_id) != NULL) {
        int16_t parent_phrase = event->parent_phrase;
        if (parent_phrase >= 0)
            payload->caller_message_kind = (uint16_t)parent_phrase;
        if (event->parent_city != 0u) {
            payload->linked_city_slot =
                (uint16_t)pharaoh_empire_city_for_trade_route(
                    cities, (uint32_t)event->parent_city);
        }
        payload->linked_amount = (uint16_t)event->parent_amount;
        payload->linked_item = (uint16_t)event->parent_item;
        payload->linked_phrase_variant = event->parent_phrase_variant;
    }
    payload->optional_phrase = UINT16_MAX;
    payload->amount = (uint16_t)event->amount.value;
    payload->item = (uint16_t)event->item.value;
    payload->initial_months = (uint16_t)event->months_initial;
    payload->remaining_months =
        (uint16_t)pharaoh_event_months_remaining(event, calendar);
    payload->unused_phrase_a = 0;
    city_slot = event->phrase_variant;
    payload->unused_phrase_b = 0;
    payload->phrase_variant = (uint8_t)city_slot;
}

/* Complete C translation of Pharaoh.exe 0x0044C960. */
int32_t pharaoh_scenario_value_choice_count(
    const PharaohScenarioValue *value)
{
    if (value->fixed >= 0) {
        if (value->min < 0) return 1;
        return (value->max >= 0) + 2;
    }
    if (value->min >= 0 && value->max >= 0)
        return (int32_t)value->max - (int32_t)value->min + 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0044FEC0. These are the 126
 * switch keys in native order; alternatives occupy IDs 298..549. */
int32_t pharaoh_event_reason_text_variant(int32_t base_text, int32_t reason)
{
    static const uint16_t base_texts[126] = {
        8,9,10,11,12,13,14,15,16,17,26,27,28,29,30,31,32,33,34,35,
        46,47,48,49,50,51,52,53,64,65,66,67,68,69,70,71,
        82,83,84,85,86,87,88,89,100,101,102,103,104,105,106,107,
        118,119,120,121,122,123,124,125,128,129,132,133,136,137,
        140,141,144,145,148,149,152,153,156,157,160,161,
        169,170,179,180,189,190,193,194,197,198,201,202,205,206,
        209,210,213,214,217,218,221,222,225,226,229,230,233,234,
        237,238,241,242,245,246,249,250,253,254,262,263,
        286,287,288,289,290,291,292,293
    };
    int32_t variant = reason % 3;
    size_t first = 0;
    size_t end = 126;
    if (variant < 0) return -1;
    while (first < end) {
        const size_t middle = first + (end - first) / 2;
        if (base_text < base_texts[middle]) end = middle;
        else if (base_text > base_texts[middle]) first = middle + 1;
        else return variant == 0 ? base_text :
            298 + 2 * (int32_t)middle + variant - 1;
    }
    return -1;
}
/* Complete C translation of Pharaoh.exe 0x0044C780. */
void pharaoh_scenario_value_pack_range(PharaohScenarioValue *value,
    int16_t fixed, int16_t minimum, int16_t maximum)
{
    if (fixed < 0) {
        if (minimum >= 0) {
            fixed = minimum;
            minimum = -1;
        } else if (maximum >= 0) {
            fixed = maximum;
            maximum = -1;
        }
    }
    if (minimum < 0 && maximum >= 0) {
        minimum = maximum;
        maximum = -1;
    }
    value->fixed = fixed;
    value->min = minimum;
    value->max = maximum;
}

