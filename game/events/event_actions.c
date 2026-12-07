#include "pharaoh/events/event_actions.h"
#include "pharaoh/ui/message_ids.h"

enum {
    FLAG_CHAIN_ONLY = 1, FLAG_FIRED = 4, FLAG_BY_FAVOUR = 0x10,
    RESOURCE_POTTERY = 13, RESOURCE_DEBEN = 36, RESOURCE_TROOPS = 37,
    BUILDING_CLAY_PIT = 109, BUILDING_GOLD_MINE = 161,
    TRADE_PROBLEM_MONTHS = 48, TRADE_LOW = 15, TRADE_MEDIUM = 25,
    TRADE_HIGH = 40, WAGES_MAX = 45, WAGES_MIN = 5,
    PRICE_FLOOR_BUY = 2, REMINDER_MONTHS = 6, OVERDUE_MONTHS = 24,
    IGNORED_PENALTY = 3, REQUEST_BLOCK = 18, RETURN_EARLY_MONTHS = 2,
    DEFAULT_TRAVEL_MONTHS = 12, FLOOD_BETTER = 100,
    TUTORIAL_POTTERY_REQUEST = 8, CLIMATE_LAND_PHRASES = 2,
    UNITS_PER_LOAD = 100,
    P_NONE = 0, P_FIRST = 1, P_SECOND = 2, P_MONTHS = 6, P_TEXT = 8,
    STATUS_FELL = 0, STATUS_CONQUERED = 1, STATUS_NEW_ROUTE = 2,
    STATUS_LOST_ROUTE = 3, STATUS_UNDER_SIEGE = 4,
    MESSAGE_CITY_SAVED = 0, MESSAGE_BATTLE_WON = 1, MESSAGE_SUBTYPES = 4,
    CITY_OURS = 0, CITY_PHARAOH_TRADING = 1, CITY_PHARAOH = 2,
    CITY_EGYPTIAN_TRADING = 3, CITY_EGYPTIAN = 4,
    CITY_FOREIGN_TRADING = 5, CITY_FOREIGN = 6
};

/* Phrase pairs {P_NONE, P_FIRST} of the announcement payloads. */
enum {
    PHRASE_REPUTATION_INCREASE = 0xC0, PHRASE_REPUTATION_DECREASE = 0xC4,
    PHRASE_PRICE_INCREASE = 0xC8, PHRASE_PRICE_DECREASE = 0xCC,
    PHRASE_DEMAND_INCREASE = 0xD0, PHRASE_DEMAND_DECREASE = 0xD4,
    PHRASE_SEA_TRADE_PROBLEM = 0xDC, PHRASE_LAND_TRADE_PROBLEM = 0xE0,
    PHRASE_LAND_TRADE_PROBLEM_OTHER = 0xF4,
    PHRASE_WAGE_INCREASE = 0xE4, PHRASE_WAGE_DECREASE = 0xE8,
    PHRASE_CONTAMINATED_WATER = 0xEC, PHRASE_GOLD_MINE_COLLAPSE = 0xF0
};

static uint8_t *player_cell(const PharaohEventActionContext *c, int32_t offset)
{
    return c->players + *c->current_player * PHARAOH_EVENT_PLAYER_RECORD_SIZE +
        offset;
}

static int32_t *player_int(const PharaohEventActionContext *c, int32_t offset)
{
    return (int32_t *)player_cell(c, offset);
}

static int16_t *player_short(const PharaohEventActionContext *c, int32_t offset)
{
    return (int16_t *)player_cell(c, offset);
}

static int32_t player_stored(const PharaohEventActionContext *c, int32_t resource)
{
    return player_int(c, PHARAOH_EVENT_PLAYER_STORED)[resource];
}

static bool due(PharaohEventActionContext *c, const PharaohScenarioEvent *e)
{
    return c->is_due(c->user_data, e, 0);
}

static void popup(PharaohEventActionContext *c, int32_t type, int32_t p1,
    int32_t p2, const int16_t *phrases)
{
    *c->event_popup = 1;
    c->post_message(c->user_data, type, p1, p2, phrases, 0);
}

/* p[P_NONE] = first, p[P_FIRST] = first - 1, then the event's text. */
static void announce(PharaohEventActionContext *c, const PharaohScenarioEvent *e,
    int16_t p[16], int32_t first)
{
    p[P_FIRST] = (int16_t)(first - 1);
    p[P_NONE] = (int16_t)first;
    p[P_TEXT] = c->announcement_text(c->user_data, e);
    c->build_payload(c->user_data, e, p);
}

static void chain(PharaohEventActionContext *c, PharaohScenarioEvent *e,
    int32_t target, int32_t action)
{
    if (c->is_chain_target(c->user_data, e, target)) {
        c->chain_event(c->user_data, e, target,
            c->reason_phrase(c->user_data, e, action));
    }
}

static void chain_done(PharaohEventActionContext *c, PharaohScenarioEvent *e)
{
    chain(c, e, e->on_completed, 0);
}

static int32_t request_message(const PharaohScenarioEvent *e)
{
    if (e->subtype == PHARAOH_REQUEST_FESTIVAL) return MessageFestivalRequest;
    if (e->subtype == PHARAOH_REQUEST_CONSTRUCTION) return MessageConstructionRequest;
    if (e->subtype == PHARAOH_REQUEST_FAMINE) return MessageFamine;
    return MessageRequest;
}

static int32_t request_phrase(const PharaohScenarioEvent *e, int32_t base,
    int16_t *phrase)
{
    static const int8_t blocks[PHARAOH_REQUEST_SUBTYPE_COUNT] =
        { 0, -1, -1, 1, 2, 3, 4 };
    if (e->subtype >= PHARAOH_REQUEST_SUBTYPE_COUNT || blocks[e->subtype] < 0)
        return 0;
    *phrase = (int16_t)(base - (e->sender_faction != 0u) +
        REQUEST_BLOCK * blocks[e->subtype]);
    return 1;
}

static bool starts_now(const PharaohEventActionContext *c,
    const PharaohScenarioEvent *e)
{
    return (e->flags & (FLAG_CHAIN_ONLY | FLAG_BY_FAVOUR)) == 0u &&
        *c->current_year == e->year_runtime_value + *c->scenario_start_year &&
        *c->current_month == e->month;
}

static bool can_comply(const PharaohEventActionContext *c,
    const PharaohScenarioEvent *e)
{
    if (e->item_runtime_value == RESOURCE_DEBEN)
        return *player_int(c, PHARAOH_EVENT_PLAYER_TREASURY) >= e->amount_runtime_value;
    return player_stored(c, e->item_runtime_value) >=
        e->amount_runtime_value * UNITS_PER_LOAD;
}

static void check_compliance(PharaohEventActionContext *c,
    PharaohScenarioEvent *e, int16_t p[16])
{
    uint8_t trouble;
    if (e->can_comply_shown != 0u || !can_comply(c, e)) return;
    trouble = (uint8_t)(e->subtype == PHARAOH_REQUEST_CITY_IN_TROUBLE);
    e->can_comply_shown = 1;
    *c->event_popup = 1;
    p[P_MONTHS] = e->months_left;
    if (e->item_runtime_value == RESOURCE_DEBEN) {
        p[P_NONE] = p[P_SECOND] = p[P_FIRST] = -1;
        c->post_message(c->user_data, MessageCompliancePossibleDebens, e->id, 0, p, trouble);
    } else {
        *c->current_request = e->id;
        p[P_NONE] = p[P_SECOND] = p[P_FIRST] = -1;
        c->post_message(c->user_data, MessageCompliancePossibleStorageYards, e->id, 0, p, trouble);
    }
}

static void request_active(PharaohEventActionContext *c,
    PharaohScenarioEvent *e, int16_t p[16], int32_t type)
{
    int16_t months = --e->months_left;
    if (e->state == PHARAOH_REQUEST_NORMAL) {
        if (months == REMINDER_MONTHS) {
            *c->event_popup = 1;
            p[P_MONTHS] = months;
            (void)request_phrase(e, 41, &p[P_NONE]);
            c->post_message(c->user_data, type, e->id, 0, p, 0);
        } else if (months <= 0) {
            *c->event_popup = 1;
            (void)request_phrase(e, 43, &p[P_NONE]);
            e->months_left = OVERDUE_MONTHS;
            p[P_MONTHS] = OVERDUE_MONTHS;
            e->state = PHARAOH_REQUEST_OVERDUE;
            c->post_message(c->user_data, MessageRequest, e->id, 0, p, 0);
            c->change_kingdom(c->user_data, -IGNORED_PENALTY);
            *player_int(c, PHARAOH_EVENT_PLAYER_IGNORED_REQUEST_PENALTY) =
                IGNORED_PENALTY;
        }
    } else if (e->state == PHARAOH_REQUEST_OVERDUE && months <= 0) {
        chain(c, e, e->on_refusal, 1);
        e->state = PHARAOH_REQUEST_IGNORED;
        e->is_active = 0;
    }
    check_compliance(c, e, p);
}

static void request_dispatched(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    if (--e->months_left > 0) return;
    *c->event_popup = 1;
    if (e->state == PHARAOH_REQUEST_DISPATCHED) chain(c, e, e->on_completed, 0);
    else chain(c, e, e->on_too_late, 2);
    e->state = PHARAOH_REQUEST_FINISHED;
    e->is_active = 0;
    e->flags |= FLAG_FIRED;
}

static void request_start(PharaohEventActionContext *c, PharaohScenarioEvent *e,
    int16_t p[16], int32_t type)
{
    e->is_active = 1;
    if (can_comply(c, e)) e->can_comply_shown = 1;
    e->months_left = e->months_initial;
    *c->event_popup = 1;
    (void)request_phrase(e, 39, &p[P_NONE]);
    c->post_message(c->user_data, type, e->id, 0, p, 0);
    /* The tutorial flag callee also marks the pottery tutorial as set. */
    if (*c->pottery_tutorial_set == 0u &&
        *c->mission_id == *c->pottery_tutorial_mission &&
        e->type == PHARAOH_EVENT_REQUEST &&
        e->item_runtime_value == RESOURCE_POTTERY && *c->custom_scenario == 0)
        c->set_tutorial_flag(c->user_data, TUTORIAL_POTTERY_REQUEST);
}

static void troops_returning(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t type;
    if (--e->months_left >= 1) return;
    type = e->state == PHARAOH_REQUEST_TROOPS_RETURN ?
        MessageHeroesReturn : MessageCompanyReturns;
    popup(c, type, 0, *player_int(c, PHARAOH_EVENT_PLAYER_EXIT_POINT), NULL);
    c->recall_legions(c->user_data, e->id);
    e->state = PHARAOH_REQUEST_FINISHED;
    e->is_active = 0;
}

static void troops_months_up(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int16_t left;
    *c->event_popup = 1;
    if (e->state == PHARAOH_REQUEST_NORMAL) {
        chain(c, e, e->on_refusal, 1);
        e->state = PHARAOH_REQUEST_FINISHED; e->is_active = 0; return;
    }
    if (e->state != PHARAOH_REQUEST_RECEIVED) {
        e->state = PHARAOH_REQUEST_FINISHED; e->is_active = 0; return;
    }
    if (e->months_left > RETURN_EARLY_MONTHS) {
        chain(c, e, e->on_too_late, 2);
        e->state = PHARAOH_REQUEST_TROOPS_RETURN_TOO_LATE;
        left = (int16_t)(c->travel_months(c->user_data, e) - e->months_left);
    } else if (c->troops_dispatched(c->user_data, e->id) != 0) {
        chain(c, e, e->on_completed, 0);
        e->state = PHARAOH_REQUEST_TROOPS_RETURN;
        left = (int16_t)c->travel_months(c->user_data, e);
    } else {
        chain(c, e, e->on_defeat, 3);
        e->state = PHARAOH_REQUEST_FINISHED; e->is_active = 0; return;
    }
    e->months_left = left < 1 ? 1 : left;
}

static void troops_waiting(PharaohEventActionContext *c,
    PharaohScenarioEvent *e, int16_t p[16], int32_t type, int32_t months)
{
    int16_t block = e->subtype != PHARAOH_REQUEST_TROOPS ? REQUEST_BLOCK : 0;
    int32_t pharaoh = e->sender_faction != 0u;
    int32_t travel, ahead;
    p[P_MONTHS] = (int16_t)c->months_until_due(c->user_data, e);
    if (e->is_active == 0u) {
        if (!starts_now(c, e)) return;
        e->is_active = 1; e->months_left = e->months_initial;
        *c->event_popup = 1;
        p[P_NONE] = (int16_t)(block + (pharaoh ? 2 : 3));
        c->post_message(c->user_data, type, e->id, 0, p, 0);
        return;
    }
    travel = c->travel_months(c->user_data, e);
    if (travel <= 0) travel = DEFAULT_TRAVEL_MONTHS;
    ahead = months - travel;
    if (ahead == e->months_margin) p[P_NONE] = (int16_t)(block + (pharaoh ? 4 : 5));
    else if (ahead == e->coin) p[P_NONE] = (int16_t)(block + (pharaoh ? 6 : 7));
    else return;
    c->post_message(c->user_data, MessageRequest, e->id, 0, p, 0);
}

static void plague(PharaohEventActionContext *c, PharaohScenarioEvent *e,
    void (*effect)(void *), void (*amount_effect)(void *, int32_t),
    int32_t message, bool effect_after_message)
{
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    if (!effect_after_message) {
        if (effect != NULL) effect(c->user_data);
        else amount_effect(c->user_data, e->amount_runtime_value);
    }
    popup(c, message, 0, 0, NULL);
    if (effect_after_message) effect(c->user_data);
    chain_done(c, e);
}

void pharaoh_event_process_reputation_increase(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    PharaohScenarioEvent *parent;
    int16_t p[16];
    int32_t parameter;
    if (!due(c, e)) return;
    parent = c->event_by_id(c->user_data, e->parent_id);
    parameter = e->id;
    announce(c, e, p, PHRASE_REPUTATION_INCREASE);
    if (parent != NULL) parameter = parent->id;
    popup(c, MessageTextTemplate, parameter, 0, p);
    c->change_kingdom(c->user_data, e->amount_runtime_value);
    e->flags |= FLAG_FIRED; e->is_active = 0;
    chain_done(c, e);
}

void pharaoh_event_process_reputation_decrease(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int16_t p[16];
    if (!due(c, e)) return;
    announce(c, e, p, PHRASE_REPUTATION_DECREASE);
    popup(c, MessageTextTemplate, e->id, 0, p);
    c->change_kingdom(c->user_data, -e->amount_runtime_value);
    *player_int(c, PHARAOH_EVENT_PLAYER_IGNORED_REQUEST_PENALTY) =
        e->amount_runtime_value;
    e->flags |= FLAG_FIRED; e->is_active = 0;
    chain_done(c, e);
}

void pharaoh_event_process_troops_request(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int16_t p[16];
    int32_t city_asks, type, months;
    if (e->state == PHARAOH_REQUEST_FINISHED) return;
    city_asks = e->subtype == PHARAOH_REQUEST_TROOPS;
    p[P_FIRST] = (int16_t)(e->sender_faction != 0u ?
        (city_asks ? 0 : REQUEST_BLOCK) :
        (city_asks ? 1 : REQUEST_BLOCK + 1));
    p[P_TEXT] = c->announcement_text(c->user_data, e);
    type = city_asks ? MessageTradeCityUnderSiege : MessageMilitaryRequest;
    c->build_payload(c->user_data, e, p);
    months = c->months_remaining(c->user_data, e);
    if (months == 0) { troops_months_up(c, e); return; }
    if (e->state == PHARAOH_REQUEST_NORMAL) troops_waiting(c, e, p, type, months);
    else if (e->state == PHARAOH_REQUEST_RECEIVED) {
        if (--e->months_left < 1) e->months_left = 1;
    } else if (e->state == PHARAOH_REQUEST_TROOPS_RETURN ||
        e->state == PHARAOH_REQUEST_TROOPS_RETURN_TOO_LATE) troops_returning(c, e);
}

void pharaoh_event_process_request(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int16_t p[16];
    int32_t type;
    if (e->item_runtime_value == RESOURCE_TROOPS) {
        pharaoh_event_process_troops_request(c, e); return;
    }
    if (e->state == PHARAOH_REQUEST_FINISHED || e->state == PHARAOH_REQUEST_IGNORED)
        return;
    type = request_message(e);
    (void)request_phrase(e, 37, &p[P_FIRST]);
    p[P_TEXT] = c->announcement_text(c->user_data, e);
    c->build_payload(c->user_data, e, p);
    if (e->state == PHARAOH_REQUEST_DISPATCHED ||
        e->state == PHARAOH_REQUEST_DISPATCHED_LATE) request_dispatched(c, e);
    else if (e->is_active != 0u) request_active(c, e, p, type);
    else if (starts_now(c, e)) request_start(c, e, p, type);
}

static int32_t *route_limit(const PharaohEventActionContext *c,
    const PharaohScenarioEvent *e)
{
    return &c->trade_route_limits[e->route_runtime_value *
        PHARAOH_EMPIRE_RESOURCE_COUNT + e->item_runtime_value];
}

static int32_t raised_limit(int32_t limit)
{
    return limit >= TRADE_MEDIUM ? TRADE_HIGH :
        (limit < TRADE_LOW ? TRADE_LOW : TRADE_MEDIUM);
}

static int32_t lowered_limit(int32_t limit)
{
    return limit > TRADE_MEDIUM ? TRADE_MEDIUM :
        (limit <= TRADE_LOW ? 0 : TRADE_LOW);
}

static void demand_message(PharaohEventActionContext *c, PharaohScenarioEvent *e,
    int32_t phrase, int32_t message)
{
    int16_t p[16];
    if (c->trade_route_open(c->user_data, e->route_runtime_value) == 0) return;
    announce(c, e, p, phrase);
    popup(c, message, c->city_for_trade_route(c->user_data, e->route_runtime_value),
        e->item_runtime_value, p);
}

void pharaoh_event_process_demand_increase(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t *limit;
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    limit = route_limit(c, e);
    if (*limit < TRADE_HIGH) {
        *limit = raised_limit(*limit);
        demand_message(c, e, PHRASE_DEMAND_INCREASE, MessageTradeIncreasesWithCity);
    }
    chain_done(c, e);
}

void pharaoh_event_process_demand_decrease(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t *limit;
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    limit = route_limit(c, e);
    if (*limit > 0) {
        *limit = lowered_limit(*limit);
        c->trade_status_update(c->user_data, e->item_runtime_value);
        demand_message(c, e, PHRASE_DEMAND_DECREASE, MessageTradeDecreasesWithCity);
    }
    chain_done(c, e);
}

void pharaoh_event_process_price_increase(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t *row;
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    row = &c->trade_prices[e->item_runtime_value * 2];
    row[0] += e->amount_runtime_value;
    row[1] += e->amount_runtime_value;
    announce(c, e, p, PHRASE_PRICE_INCREASE);
    popup(c, MessagePriceIncrease, e->amount_runtime_value,
        e->item_runtime_value, p);
    chain_done(c, e);
}

void pharaoh_event_process_price_decrease(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t *row;
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    row = &c->trade_prices[e->item_runtime_value * 2];
    if (row[1] <= 0) return;
    if (row[1] > e->amount_runtime_value) {
        row[0] -= e->amount_runtime_value; row[1] -= e->amount_runtime_value;
    } else { row[0] = PRICE_FLOOR_BUY; row[1] = 0; }
    announce(c, e, p, PHRASE_PRICE_DECREASE);
    popup(c, MessagePriceDecrease, e->amount_runtime_value,
        e->item_runtime_value, p);
    chain_done(c, e);
}

static void trade_problem(PharaohEventActionContext *c, PharaohScenarioEvent *e,
    bool sea)
{
    int16_t p[16];
    int32_t phrase;
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    if (*player_short(c, sea ? PHARAOH_EVENT_PLAYER_SEA_ROUTES :
            PHARAOH_EVENT_PLAYER_LAND_ROUTES) > 0) {
        *player_short(c, sea ? PHARAOH_EVENT_PLAYER_SEA_TRADE_PROBLEM :
            PHARAOH_EVENT_PLAYER_LAND_TRADE_PROBLEM) = TRADE_PROBLEM_MONTHS;
        *c->event_popup = 1;
        phrase = sea ? PHRASE_SEA_TRADE_PROBLEM :
            (*c->climate == CLIMATE_LAND_PHRASES ? PHRASE_LAND_TRADE_PROBLEM :
                PHRASE_LAND_TRADE_PROBLEM_OTHER);
        announce(c, e, p, phrase);
        c->post_message(c->user_data, sea ? MessageSeaTradeProblem : MessageLandTradeProblem,
            0, 0, p, 0);
    }
    chain_done(c, e);
}

void pharaoh_event_process_sea_trade_problem(PharaohEventActionContext *c,
    PharaohScenarioEvent *e) { trade_problem(c, e, true); }
void pharaoh_event_process_land_trade_problem(PharaohEventActionContext *c,
    PharaohScenarioEvent *e) { trade_problem(c, e, false); }

static void wage_change(PharaohEventActionContext *c, PharaohScenarioEvent *e,
    bool increase)
{
    int32_t *wages_cell;
    int32_t bonus, wages;
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    bonus = c->temple_wage_bonus(c->user_data);
    wages_cell = player_int(c, PHARAOH_EVENT_PLAYER_WAGES_KINGDOM);
    wages = *wages_cell +
        (increase ? e->amount_runtime_value : -e->amount_runtime_value);
    if ((increase && bonus + wages <= WAGES_MAX) ||
        (!increase && bonus + wages >= WAGES_MIN)) {
        *wages_cell = wages;
        announce(c, e, p, increase ? PHRASE_WAGE_INCREASE : PHRASE_WAGE_DECREASE);
        popup(c, increase ? MessagePharaohRaisesWages : MessagePharaohLowersWages, 0, 0, p);
    }
    chain_done(c, e);
}

void pharaoh_event_process_wage_increase(PharaohEventActionContext *c,
    PharaohScenarioEvent *e) { wage_change(c, e, true); }
void pharaoh_event_process_wage_decrease(PharaohEventActionContext *c,
    PharaohScenarioEvent *e) { wage_change(c, e, false); }

void pharaoh_event_process_contaminated_water(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t health;
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    health = *player_int(c, PHARAOH_EVENT_PLAYER_HEALTH);
    c->change_health(c->user_data, health > 80 ? -50 : (health > 60 ? -40 : -25));
    announce(c, e, p, PHRASE_CONTAMINATED_WATER);
    popup(c, MessageContaminatedWater, 0, 0, p);
    chain_done(c, e);
}

void pharaoh_event_process_gold_mine_collapse(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t grid;
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    grid = c->destroy_first_building(c->user_data, BUILDING_GOLD_MINE);
    if (grid != 0) {
        announce(c, e, p, PHRASE_GOLD_MINE_COLLAPSE);
        popup(c, MessageGoldMineCollapse, 0, grid, p);
    }
    chain_done(c, e);
}

void pharaoh_event_process_clay_pit_flood(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t grid;
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    grid = c->destroy_first_building(c->user_data, BUILDING_CLAY_PIT);
    if (grid != 0) popup(c, MessageFloodedClayPit, 0, grid, NULL);
    chain_done(c, e);
}

void pharaoh_event_process_locusts(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{ plague(c, e, c->start_locusts, NULL, MessagePlagueOfLocusts, false); }
void pharaoh_event_process_frogs(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{ plague(c, e, NULL, c->frog_plague, MessagePlagueOfFrogs, false); }
void pharaoh_event_process_hailstorm(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{ plague(c, e, c->hailstorm, NULL, MessageHailstorm, true); }
void pharaoh_event_process_blood_river(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{ plague(c, e, NULL, c->blood_river, MessageRiverOfBlood, false); }
void pharaoh_event_process_crime_wave(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{ plague(c, e, NULL, c->crime_wave, MessageCrimeWave, false); }
void pharaoh_event_process_mummies(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{ plague(c, e, NULL, c->mummies, MessageMummyAttacks, false); }

static int32_t new_city_type(int32_t subtype, int32_t type)
{
    switch (subtype) {
        case STATUS_FELL:
            if (type == CITY_EGYPTIAN_TRADING) return CITY_FOREIGN_TRADING;
            return type == CITY_EGYPTIAN ? CITY_FOREIGN : -1;
        case STATUS_CONQUERED:
            if (type == CITY_FOREIGN_TRADING) return CITY_EGYPTIAN_TRADING;
            return type == CITY_FOREIGN ? CITY_EGYPTIAN : -1;
        case STATUS_NEW_ROUTE:
            if (type == CITY_FOREIGN) return CITY_FOREIGN_TRADING;
            if (type == CITY_EGYPTIAN) return CITY_EGYPTIAN_TRADING;
            return type == CITY_PHARAOH ? CITY_PHARAOH_TRADING : -1;
        case STATUS_LOST_ROUTE:
        case STATUS_UNDER_SIEGE:
            if (type == CITY_FOREIGN_TRADING) return CITY_FOREIGN;
            if (type == CITY_EGYPTIAN_TRADING) return CITY_EGYPTIAN;
            return type == CITY_PHARAOH_TRADING ? CITY_PHARAOH : -1;
        default: return -1;
    }
}

static bool city_trades(int32_t type)
{
    return type == CITY_OURS || type == CITY_PHARAOH_TRADING ||
        type == CITY_EGYPTIAN_TRADING || type == CITY_FOREIGN_TRADING;
}

/* Resource 0 (none) keeps its trade flags. */
static void set_city_type(PharaohEventActionContext *c, int32_t city_id,
    int32_t object_id, int32_t type, bool closes_route)
{
    PharaohEmpireCityRecord *city = &c->cities[city_id];
    PharaohEmpireObjectRecord *object = &c->objects[object_id];
    int32_t resource;
    object->city_type = (uint8_t)type;
    object->image_id = c->object_city_image(c->user_data, object_id);
    city->kind = object->city_type;
    if (closes_route) city->is_open = 0;
    for (resource = 1; resource < PHARAOH_EMPIRE_RESOURCE_COUNT; ++resource) {
        city->sells[resource] = 0; city->buys[resource] = 0;
        if (city_trades(city->kind)) {
            if (c->object_sells_resource(c->user_data, object_id, resource) != 0)
                city->sells[resource] = 1;
            if (c->object_buys_resource(c->user_data, object_id, resource) != 0)
                city->buys[resource] = 1;
        }
        c->trade_status_update(c->user_data, resource);
    }
}

static int32_t city_status_message(int32_t subtype)
{
    if (subtype == STATUS_FELL) return MessageEgyptianCityFalls;
    if (subtype == STATUS_CONQUERED) return MessageForeignCityConquered;
    return MessageTextTemplate;
}

void pharaoh_event_process_city_status_change(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int32_t city_id, object_id, type;
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    city_id = c->city_for_trade_route(c->user_data, e->route_runtime_value);
    if (city_id != 0) {
        object_id = c->cities[city_id].map_object;
        type = new_city_type(e->subtype, c->objects[object_id].city_type);
        if (type >= 0) {
            p[P_FIRST] = (int16_t)(126 + 4 * e->subtype);
            p[P_NONE] = (int16_t)(127 + 4 * e->subtype);
            p[P_TEXT] = c->announcement_text(c->user_data, e);
            c->build_payload(c->user_data, e, p);
            set_city_type(c, city_id, object_id, type,
                e->subtype == STATUS_LOST_ROUTE || e->subtype == STATUS_UNDER_SIEGE);
            popup(c, city_status_message(e->subtype), 0, 0, p);
        }
    }
    chain_done(c, e);
}

static int32_t general_message_type(const PharaohScenarioEvent *e)
{
    if (e->subtype == MESSAGE_CITY_SAVED) return MessageEgyptianCitySaved;
    if (e->subtype == MESSAGE_BATTLE_WON) return MessageDistantBattleWon;
    return MessageTextTemplate;
}

void pharaoh_event_process_message(PharaohEventActionContext *c,
    PharaohScenarioEvent *e)
{
    int16_t p[16];
    if (!due(c, e)) return;
    e->flags |= FLAG_FIRED;
    *c->event_popup = 1;
    if (e->subtype < MESSAGE_SUBTYPES) {
        p[P_FIRST] = (int16_t)(146 + 4 * e->subtype);
        p[P_NONE] = (int16_t)(147 + 4 * e->subtype);
        p[P_TEXT] = c->announcement_text(c->user_data, e);
    } else p[P_NONE] = p[P_FIRST] = p[P_TEXT] = -1;
    c->build_payload(c->user_data, e, p);
    c->post_message(c->user_data, general_message_type(e), 0, 0, p, 0);
    chain_done(c, e);
}

void pharaoh_event_invasion_called_off(PharaohScenarioEvent *e)
{
    e->is_active = 0;
    e->flags |= FLAG_FIRED;
}

void pharaoh_event_process(PharaohEventActionContext *c, PharaohScenarioEvent *e)
{
    switch (e->type) {
        case PHARAOH_EVENT_REQUEST: pharaoh_event_process_request(c, e); break;
        case PHARAOH_EVENT_SEA_TRADE_PROBLEM: pharaoh_event_process_sea_trade_problem(c, e); break;
        case PHARAOH_EVENT_LAND_TRADE_PROBLEM: pharaoh_event_process_land_trade_problem(c, e); break;
        case PHARAOH_EVENT_WAGE_INCREASE: pharaoh_event_process_wage_increase(c, e); break;
        case PHARAOH_EVENT_WAGE_DECREASE: pharaoh_event_process_wage_decrease(c, e); break;
        case PHARAOH_EVENT_CONTAMINATED_WATER: pharaoh_event_process_contaminated_water(c, e); break;
        case PHARAOH_EVENT_GOLD_MINE_COLLAPSE: pharaoh_event_process_gold_mine_collapse(c, e); break;
        case PHARAOH_EVENT_CLAY_PIT_FLOOD: pharaoh_event_process_clay_pit_flood(c, e); break;
        case PHARAOH_EVENT_DEMAND_INCREASE: pharaoh_event_process_demand_increase(c, e); break;
        case PHARAOH_EVENT_DEMAND_DECREASE: pharaoh_event_process_demand_decrease(c, e); break;
        case PHARAOH_EVENT_PRICE_INCREASE: pharaoh_event_process_price_increase(c, e); break;
        case PHARAOH_EVENT_PRICE_DECREASE: pharaoh_event_process_price_decrease(c, e); break;
        case PHARAOH_EVENT_REPUTATION_INCREASE: pharaoh_event_process_reputation_increase(c, e); break;
        case PHARAOH_EVENT_REPUTATION_DECREASE: pharaoh_event_process_reputation_decrease(c, e); break;
        case PHARAOH_EVENT_CITY_STATUS_CHANGE: pharaoh_event_process_city_status_change(c, e); break;
        case PHARAOH_EVENT_MESSAGE: pharaoh_event_process_message(c, e); break;
        case PHARAOH_EVENT_FLOOD_WORSE: c->process_flood(c->user_data, e, 0); break;
        case PHARAOH_EVENT_FLOOD_BETTER: c->process_flood(c->user_data, e, FLOOD_BETTER); break;
        case PHARAOH_EVENT_GIFT_FROM_PHARAOH: c->process_gift(c->user_data, e); break;
        case PHARAOH_EVENT_LOCUSTS: pharaoh_event_process_locusts(c, e); break;
        case PHARAOH_EVENT_FROGS: pharaoh_event_process_frogs(c, e); break;
        case PHARAOH_EVENT_HAILSTORM: pharaoh_event_process_hailstorm(c, e); break;
        case PHARAOH_EVENT_BLOOD_RIVER: pharaoh_event_process_blood_river(c, e); break;
        case PHARAOH_EVENT_CRIME_WAVE: pharaoh_event_process_crime_wave(c, e); break;
        case PHARAOH_EVENT_MUMMY: pharaoh_event_process_mummies(c, e); break;
        default: break; /* revolt and change of pharaoh end in a no-op */
    }
}
