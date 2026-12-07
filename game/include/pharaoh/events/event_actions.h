#ifndef PHARAOH_EVENTS_EVENT_ACTIONS_H
#define PHARAOH_EVENTS_EVENT_ACTIONS_H

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/events/event_queries.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum PharaohRequestState {
    PHARAOH_REQUEST_NORMAL = 0,
    PHARAOH_REQUEST_OVERDUE = 1,
    PHARAOH_REQUEST_DISPATCHED = 2,
    PHARAOH_REQUEST_DISPATCHED_LATE = 3,
    PHARAOH_REQUEST_IGNORED = 4,
    PHARAOH_REQUEST_RECEIVED = 5,
    PHARAOH_REQUEST_TROOPS_RETURN = 6,
    PHARAOH_REQUEST_TROOPS_RETURN_TOO_LATE = 7,
    PHARAOH_REQUEST_FINISHED = 8
};

enum PharaohRequestSubtype {
    PHARAOH_REQUEST_GENERIC = 0,
    PHARAOH_REQUEST_TROOPS = 1,
    PHARAOH_REQUEST_FESTIVAL = 3,
    PHARAOH_REQUEST_CONSTRUCTION = 4,
    PHARAOH_REQUEST_FAMINE = 5,
    PHARAOH_REQUEST_CITY_IN_TROUBLE = 6
};

enum PharaohEventPlayerCell {
    /* Byte offsets in the player record (stride 0x49D8). */
    PHARAOH_EVENT_PLAYER_RECORD_SIZE = 0x49D8,
    PHARAOH_EVENT_PLAYER_TREASURY = 0x000C,             /* int32 */
    PHARAOH_EVENT_PLAYER_HEALTH = 0x0018,               /* int32 */
    PHARAOH_EVENT_PLAYER_EXIT_POINT = 0x2784,           /* int32 grid offset */
    PHARAOH_EVENT_PLAYER_WAGES_KINGDOM = 0x2C0C,        /* int32 */
    PHARAOH_EVENT_PLAYER_SEA_ROUTES = 0x447C,           /* int16 */
    PHARAOH_EVENT_PLAYER_LAND_ROUTES = 0x447E,          /* int16 */
    PHARAOH_EVENT_PLAYER_SEA_TRADE_PROBLEM = 0x4480,    /* int16 months */
    PHARAOH_EVENT_PLAYER_LAND_TRADE_PROBLEM = 0x4482,   /* int16 months */
    PHARAOH_EVENT_PLAYER_IGNORED_REQUEST_PENALTY = 0x4588, /* int32 */
    PHARAOH_EVENT_PLAYER_STORED = 0x48F0                /* int32[36] */
};

/* The native actions are thiscall methods of the event record; every
 * callback below is the one native callee it names. Thiscall callees
 * take the event as their first C argument. */
typedef struct PharaohEventActionContext {
    uint8_t *players;                      /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player;         /* 0x00EAAC28 */
    int32_t *event_popup;                  /* 0x00E950DC */
    const int32_t *current_year;           /* 0x0078D7BC */
    const int32_t *current_month;          /* 0x0078D7C0 */
    const int16_t *scenario_start_year;    /* 0x007848D8 */
    int32_t *current_request;              /* 0x006057E4 */
    int32_t *trade_prices;                 /* 0x005D2C48, {buy, sell} rows */
    int32_t *trade_route_limits;           /* 0x0077646C, [route * 36 + resource] */
    PharaohEmpireCityRecord *cities;       /* 0x0077DE00 */
    PharaohEmpireObjectRecord *objects;    /* 0x0077F748 */
    const uint8_t *climate;                /* 0x00784CB0, low BYTE */
    const uint8_t *pottery_tutorial_set;   /* 0x007027C0 */
    const int8_t *mission_id;              /* 0x00E38EA8 */
    const int32_t *pottery_tutorial_mission; /* 0x00579590 */
    const int32_t *custom_scenario;        /* 0x00E38EBC */
    bool (*is_due)(void *user_data, const PharaohScenarioEvent *event,
        int32_t any);                                              /* 0x0044D680 */
    PharaohScenarioEvent *(*event_by_id)(void *user_data,
        int32_t event_id);                                         /* 0x0044C0D0 */
    int16_t (*announcement_text)(void *user_data,
        const PharaohScenarioEvent *event);                        /* 0x0044F660 */
    void (*build_payload)(void *user_data, const PharaohScenarioEvent *event,
        int16_t *phrases);                                         /* 0x0044E6F0 */
    void (*post_message)(void *user_data, int32_t type, int32_t parameter1,
        int32_t parameter2, const int16_t *phrases, uint8_t force_popup); /* 0x004E0CF0 */
    bool (*is_chain_target)(void *user_data, const PharaohScenarioEvent *event,
        int32_t target_id);                                        /* 0x004496D0 */
    int32_t (*reason_phrase)(void *user_data,
        const PharaohScenarioEvent *event, int32_t action);         /* 0x0044FD30 */
    void (*chain_event)(void *user_data, PharaohScenarioEvent *event,
        int32_t target_id, int32_t phrase);                        /* 0x0044C490 */
    int32_t (*months_remaining)(void *user_data,
        const PharaohScenarioEvent *event);                        /* 0x0044D750 */
    int32_t (*months_until_due)(void *user_data,
        const PharaohScenarioEvent *event);                        /* 0x0044C9A0 */
    int32_t (*travel_months)(void *user_data,
        const PharaohScenarioEvent *event);                        /* 0x0044C110 */
    int32_t (*troops_dispatched)(void *user_data, int32_t event_id); /* 0x00446260 */
    void (*recall_legions)(void *user_data, int32_t event_id);     /* 0x004B8690 */
    void (*change_kingdom)(void *user_data, int32_t amount);       /* 0x004E96C0 */
    void (*change_health)(void *user_data, int32_t amount);        /* 0x004E85D0 */
    int32_t (*temple_wage_bonus)(void *user_data);                 /* 0x004C38F0 */
    void (*set_tutorial_flag)(void *user_data, int32_t flag);      /* 0x00417AE0 */
    int32_t (*destroy_first_building)(void *user_data,
        int32_t building_type);                                    /* 0x00469F80 */
    int32_t (*city_for_trade_route)(void *user_data, int32_t route); /* 0x004449D0 */
    int32_t (*trade_route_open)(void *user_data, int32_t route);   /* 0x00444980 */
    uint16_t (*object_city_image)(void *user_data, int32_t object); /* 0x004425C0 */
    int32_t (*object_sells_resource)(void *user_data, int32_t object,
        int32_t resource);                                         /* 0x00443000 */
    int32_t (*object_buys_resource)(void *user_data, int32_t object,
        int32_t resource);                                         /* 0x00443040 */
    void (*trade_status_update)(void *user_data, int32_t resource); /* 0x005599C0 */
    void (*start_locusts)(void *user_data);                        /* 0x004E6EB0 */
    void (*frog_plague)(void *user_data, int32_t amount);          /* 0x004E70B0 */
    void (*hailstorm)(void *user_data);                            /* 0x004E6ED0 */
    void (*blood_river)(void *user_data, int32_t amount);          /* 0x004E7200 */
    void (*crime_wave)(void *user_data, int32_t amount);           /* 0x00469C60 */
    void (*mummies)(void *user_data, int32_t amount);              /* 0x004E7AC0 */
    void (*process_flood)(void *user_data, PharaohScenarioEvent *event,
        int32_t quality);                                          /* 0x0044E7B0 */
    void (*process_gift)(void *user_data, PharaohScenarioEvent *event); /* 0x0044E890 */
    void *user_data;
} PharaohEventActionContext;

void pharaoh_event_process(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_reputation_increase(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_reputation_decrease(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_troops_request(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_request(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_demand_increase(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_demand_decrease(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_price_increase(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_price_decrease(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_sea_trade_problem(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_land_trade_problem(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_wage_increase(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_wage_decrease(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_contaminated_water(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_gold_mine_collapse(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_clay_pit_flood(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_locusts(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_frogs(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_hailstorm(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_blood_river(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_crime_wave(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_mummies(PharaohEventActionContext *context,
    PharaohScenarioEvent *event); /* 0x0044E230 */
void pharaoh_event_process_city_status_change(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_process_message(PharaohEventActionContext *context,
    PharaohScenarioEvent *event);
void pharaoh_event_invasion_called_off(PharaohScenarioEvent *event);

#endif
