#ifndef PHARAOH_EVENTS_EVENT_QUERIES_H
#define PHARAOH_EVENTS_EVENT_QUERIES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/commerce/empire_queries.h"

enum PharaohEventType {
    PHARAOH_EVENT_NONE = 0,
    PHARAOH_EVENT_REQUEST = 1,
    PHARAOH_EVENT_INVASION = 2,
    PHARAOH_EVENT_EARTHQUAKE = 3,
    PHARAOH_EVENT_REVOLT = 4,
    PHARAOH_EVENT_CHANGE_PHARAOH = 5,
    PHARAOH_EVENT_SEA_TRADE_PROBLEM = 6,
    PHARAOH_EVENT_LAND_TRADE_PROBLEM = 7,
    PHARAOH_EVENT_WAGE_INCREASE = 8,
    PHARAOH_EVENT_WAGE_DECREASE = 9,
    PHARAOH_EVENT_CONTAMINATED_WATER = 10,
    PHARAOH_EVENT_GOLD_MINE_COLLAPSE = 11,
    PHARAOH_EVENT_CLAY_PIT_FLOOD = 12,
    PHARAOH_EVENT_DEMAND_INCREASE = 13,
    PHARAOH_EVENT_DEMAND_DECREASE = 14,
    PHARAOH_EVENT_PRICE_INCREASE = 15,
    PHARAOH_EVENT_PRICE_DECREASE = 16,
    PHARAOH_EVENT_REPUTATION_INCREASE = 17,
    PHARAOH_EVENT_REPUTATION_DECREASE = 18,
    PHARAOH_EVENT_CITY_STATUS_CHANGE = 19,
    PHARAOH_EVENT_MESSAGE = 20,
    PHARAOH_EVENT_FLOOD_WORSE = 21,
    PHARAOH_EVENT_FLOOD_BETTER = 22,
    PHARAOH_EVENT_GIFT_FROM_PHARAOH = 23,
    PHARAOH_EVENT_LOCUSTS = 24,
    PHARAOH_EVENT_FROGS = 25,
    PHARAOH_EVENT_HAILSTORM = 26,
    PHARAOH_EVENT_BLOOD_RIVER = 27,
    PHARAOH_EVENT_CRIME_WAVE = 28,
    PHARAOH_EVENT_MUMMY = 29,
    PHARAOH_EVENT_TYPE_COUNT = 30
};

enum PharaohResource {
    PHARAOH_RESOURCE_MIN_FOOD = 1,
    PHARAOH_RESOURCE_MAX_FOOD = 9,
    PHARAOH_RESOURCE_BRICKS = 12,
    PHARAOH_RESOURCE_POTTERY = 13,
    PHARAOH_RESOURCE_BEER = 15,
    PHARAOH_RESOURCE_LINEN = 17,
    PHARAOH_RESOURCE_LUXURY_GOODS = 19,
    PHARAOH_RESOURCE_TIMBER = 20,
    PHARAOH_RESOURCE_GOLD = 21,
    PHARAOH_RESOURCE_STONE = 24,
    PHARAOH_RESOURCE_LIMESTONE = 25,
    PHARAOH_RESOURCE_GRANITE = 26,
    PHARAOH_RESOURCE_UNUSED = 27,
    PHARAOH_RESOURCE_SANDSTONE = 30,
    PHARAOH_RESOURCE_DEBEN = 36,
    PHARAOH_RESOURCE_TROOPS = 37
};

enum PharaohEventQueryLimits {
    PHARAOH_REQUEST_SUBTYPE_COUNT = 7,
    PHARAOH_EVENT_REASON_GROUP_COUNT = 54,
    PHARAOH_EVENT_REASON_COLUMN_COUNT = 36
};

typedef struct PharaohScenarioValue {
    int16_t value;
    int16_t fixed;
    int16_t min;
    int16_t max;
} PharaohScenarioValue;

void pharaoh_scenario_value_pack_range(PharaohScenarioValue *value,
    int16_t fixed, int16_t minimum, int16_t maximum);

typedef struct PharaohScenarioEarthquakeData {
    int16_t duration;
    int16_t delay;
    int16_t ticks;
    int16_t locations[8];
} PharaohScenarioEarthquakeData;

typedef struct PharaohScenarioInvasionData {
    int16_t first_formation_id;
    int16_t home_x;
    int16_t home_y;
    int16_t layout;
    int16_t destination_x;
    int16_t destination_y;
    int16_t destination_building_id;
    int16_t formation_count;
    int16_t ignore_soldiers;
    uint8_t reserved[4];
} PharaohScenarioInvasionData;

typedef struct PharaohScenarioEvent {
    int16_t id;
    uint8_t type;
    uint8_t month;
    union {
        PharaohScenarioValue item;
        struct {
            int16_t item_runtime_value;
            int16_t item_value;
            int16_t item_min;
            int16_t item_max;
        };
    };
    union {
        PharaohScenarioValue amount;
        struct {
            int16_t amount_runtime_value;
            int16_t amount_value;
            int16_t amount_min;
            int16_t amount_max;
        };
    };
    union {
        PharaohScenarioValue year;
        struct {
            int16_t year_runtime_value;
            int16_t year_value;
            int16_t year_min;
            int16_t year_max;
        };
    };
    union {
        PharaohScenarioValue route;
        struct {
            int16_t route_runtime_value;
            int16_t route_value;
            int16_t route_min;
            int16_t route_max;
        };
    };
    int16_t on_completed;
    int16_t on_refusal;
    uint32_t flags;
    int16_t months_initial;
    int16_t months_left;
    int16_t state;
    uint8_t is_active;
    uint8_t can_comply_shown;
    int16_t parent_id;
    uint8_t phrase_variant;
    uint8_t parent_phrase_variant;
    int16_t attack_target;
    union {
        PharaohScenarioEarthquakeData earthquake;
        PharaohScenarioInvasionData invasion_data;
    } data;
    int16_t earthquake_step;
    int16_t on_too_late;
    int16_t on_defeat;
    uint8_t sender_faction;
    uint8_t invasion_warnings_shown;
    PharaohScenarioValue invasion;
    uint8_t subtype;
    uint8_t months_margin;
    uint8_t coin;
    uint8_t parent_city;
    int16_t parent_phrase;
    int16_t parent_item;
    int16_t parent_amount;
    uint8_t reason[4];
    uint8_t chain_marked;
    uint8_t reserved[13];
} PharaohScenarioEvent;

typedef struct PharaohEventRandomState {
    uint32_t history[100];
    int32_t history_index;
    uint32_t iv1;
    uint32_t iv2;
    uint32_t random13bit;
    uint32_t random17bit;
    uint32_t random115bit;
    uint32_t random23bit;
    uint32_t random27bit;
    uint32_t random215bit;
} PharaohEventRandomState;

uint32_t pharaoh_scenario_value_choose(PharaohScenarioValue *value,
    uint32_t incoming_eax, PharaohEventRandomState *random);
uint32_t pharaoh_scenario_event_reset(PharaohScenarioEvent *event,
    PharaohEventRandomState *random, int16_t civic_entry_x,
    int16_t civic_entry_y);

_Static_assert(sizeof(PharaohScenarioEvent) == 0x7c,
    "scenario event must keep the native 124-byte record layout");
_Static_assert(offsetof(PharaohScenarioEvent, flags) == 0x28 &&
    offsetof(PharaohScenarioEvent, reason) == 0x6a,
    "scenario event fields must keep their native offsets");

typedef struct PharaohRequestMessageRule {
    int32_t completed[2];
    int32_t refused[2];
    int32_t too_late[2];
    int32_t defeat[2];
    int32_t completed_group;
    int32_t refused_group;
    int32_t too_late_group;
    int32_t defeat_group;
    int32_t reason_column;
} PharaohRequestMessageRule;

typedef struct PharaohEventTypeText {
    int32_t completed;
    int32_t reason_group;
    int32_t reason_column;
} PharaohEventTypeText;

typedef struct PharaohEventTypeProperty {
    int32_t resource_text_group;
} PharaohEventTypeProperty;

typedef int32_t (*PharaohEventTextFunction)(
    void *user_data, const PharaohScenarioEvent *event);
typedef int32_t (*PharaohPhraseVariantFunction)(
    void *user_data, int32_t text, int32_t variant);
typedef int32_t (*PharaohResourceBoundFunction)(
    void *user_data, const PharaohScenarioEvent *event);
typedef bool (*PharaohResourceAllowedFunction)(void *user_data, int32_t resource);

typedef struct PharaohEventQueryContext {
    const PharaohScenarioEvent *events;   /* 0x00785D74 */
    size_t event_count;                   /* 0x00785D70 */
    const PharaohRequestMessageRule *request_rules;
    const PharaohEventTypeText *type_texts;
    const PharaohEventTypeProperty *type_properties;
    const int32_t *reason_phrases;
    PharaohEventTextFunction event_message_text;
    PharaohPhraseVariantFunction phrase_variant;
    PharaohResourceBoundFunction resource_min;
    PharaohResourceBoundFunction resource_max;
    PharaohResourceAllowedFunction gift_resource_allowed;
    void *user_data;
} PharaohEventQueryContext;

typedef struct PharaohEventCalendarView {
    const int16_t *scenario_start_year;   /* 0x007848D8 */
    const int32_t *current_year;          /* 0x0078D7BC */
    const int32_t *current_month;         /* 0x0078D7C0 */
} PharaohEventCalendarView;

typedef struct PharaohEventMessagePayload {
    uint16_t caller_phrases[2];
    uint16_t optional_phrase;
    uint16_t city_slot;
    uint16_t amount;
    uint16_t item;
    uint16_t initial_months;
    uint16_t remaining_months;
    uint16_t caller_message_kind;
    uint16_t linked_city_slot;
    uint16_t unused_phrase_a;
    uint16_t unused_phrase_b;
    uint16_t linked_amount;
    uint16_t linked_item;
    uint8_t phrase_variant;
    uint8_t linked_phrase_variant;
} PharaohEventMessagePayload;

_Static_assert(sizeof(PharaohEventMessagePayload) == 30 &&
    offsetof(PharaohEventMessagePayload, city_slot) == 6 &&
    offsetof(PharaohEventMessagePayload, caller_message_kind) == 16 &&
    offsetof(PharaohEventMessagePayload, linked_amount) == 24 &&
    offsetof(PharaohEventMessagePayload, linked_phrase_variant) == 29,
    "native event message payload layout");

uint32_t pharaoh_event_is_future_result(
    const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar);
uint8_t pharaoh_event_is_running(const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar);
void pharaoh_event_build_message_payload(const PharaohScenarioEvent *event,
    PharaohEventMessagePayload *payload,
    const PharaohEmpireCityRecord cities[PHARAOH_EMPIRE_CITY_COUNT],
    const PharaohScenarioEvent *events, size_t event_count,
    const PharaohEventCalendarView *calendar);

/* Original addresses 0x0044EF60 through 0x0044FD30. */
bool pharaoh_event_parent_by_favour(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_group(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event, int32_t action);
int32_t pharaoh_event_reason_group_completed(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_group_refused(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_group_too_late(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_group_defeat(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_column(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_message_text_completed(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_message_text_refused(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_message_text_too_late(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_message_text_defeat(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_phrase(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event, int32_t action);

/* Original addresses 0x00449440 through 0x00449B30. */
/* Complete C translations of 0x00449370, 0x00449380, 0x004493C0 and
 * 0x00449620. */
bool pharaoh_event_type_uses_city(const PharaohScenarioEvent *event);
bool pharaoh_event_type_is_invasion(const PharaohScenarioEvent *event);
bool pharaoh_event_uses_trade_city(const PharaohScenarioEvent *event);
bool pharaoh_event_type_uses_resource(const PharaohScenarioEvent *event);
bool pharaoh_event_type_resource_enabled(const PharaohScenarioEvent *event);
int32_t pharaoh_event_type_resource_minimum(const PharaohScenarioEvent *event);
int32_t pharaoh_event_type_resource_maximum(const PharaohScenarioEvent *event);
uint32_t pharaoh_event_type_resource_group(const PharaohScenarioEvent *event);
bool pharaoh_event_type_has_amount(const PharaohScenarioEvent *event);
bool pharaoh_event_request_resource_allowed(
    const PharaohScenarioEvent *event, int32_t resource);
bool pharaoh_event_resource_in_range_native(
    const PharaohScenarioEvent *event, int32_t resource);
int32_t pharaoh_event_resource_list(const PharaohScenarioEvent *event,
    int32_t *resources);
bool pharaoh_event_resource_in_range(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event, int32_t resource);
int32_t pharaoh_event_resource_group(const PharaohEventQueryContext *context,
    const PharaohScenarioEvent *event);
bool pharaoh_event_has_months(const PharaohScenarioEvent *event);
bool pharaoh_event_gift_resource_allowed(int32_t resource);
bool pharaoh_event_has_followup(const PharaohScenarioEvent *event);
bool pharaoh_event_is_invasion_kind(const PharaohScenarioEvent *event);
bool pharaoh_event_type_chains(const PharaohScenarioEvent *event);
bool pharaoh_scenario_event_has_chain(const PharaohScenarioEvent *event);
bool pharaoh_editor_event_has_subtype(const PharaohScenarioEvent *event);
bool pharaoh_editor_event_has_phrase_number(const PharaohScenarioEvent *event);
bool pharaoh_editor_event_has_phrase_list(const PharaohScenarioEvent *event);
int32_t pharaoh_editor_event_subtype_count(const PharaohScenarioEvent *event);
void pharaoh_editor_event_set_type(PharaohScenarioEvent *event, int32_t type);
int32_t pharaoh_event_subtype_group(const PharaohScenarioEvent *event);
int32_t pharaoh_event_months_remaining(const PharaohScenarioEvent *event,
    const PharaohEventCalendarView *calendar);
int32_t pharaoh_scenario_value_choice_count(
    const PharaohScenarioValue *value);
uint8_t pharaoh_event_record_is_enabled_0044d4c0(
    const uint8_t *record);
const PharaohScenarioEvent *pharaoh_scenario_event_by_id(
    const PharaohScenarioEvent *events, size_t count, int32_t id);
uint32_t pharaoh_event_link_distinct_result(
    const PharaohScenarioEvent *events, size_t count,
    const PharaohScenarioEvent *event, int32_t linked_id);
PharaohScenarioEvent *pharaoh_scenario_request_next_active(
    PharaohScenarioEvent *events, int32_t count,
    const PharaohScenarioEvent *previous);
PharaohScenarioEvent *pharaoh_scenario_invasion_next(
    PharaohScenarioEvent *events, int32_t count,
    const PharaohScenarioEvent *previous, bool create,
    uint8_t *invasion_search_flag, int32_t *current_event_index);
int32_t pharaoh_scenario_event_months_left(
    const PharaohScenarioEvent *event);
bool pharaoh_scenario_earthquake_tile_free(const uint32_t *terrain,
    int32_t map_grid_start, int32_t x, int32_t y);
PharaohScenarioEvent *pharaoh_scenario_invasion_event_at(
    PharaohScenarioEvent *events, size_t count, int32_t index);
int32_t pharaoh_scenario_count_earthquake_events(
    const PharaohScenarioEvent *events, size_t count);

/* Complete C translation of Pharaoh.exe 0x0044F660. */
int32_t pharaoh_event_announcement_text(const PharaohScenarioEvent *event);
int32_t pharaoh_event_reason_text_variant(int32_t base_text, int32_t reason);

#endif
