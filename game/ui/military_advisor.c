/* Military advisor page and its scenario request scan. */
#include "pharaoh/ui/military_advisor.h"

#include <stddef.h>

#include <string.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/walker_type_ids.h"

enum { REQUEST_MILITARY = 0x25 };

/* Route records 0x007770F0: the advisors read only the kind BYTE. */
typedef struct MilitaryRouteRecord {
    uint8_t kind;
    uint8_t reserved_001[0x143];
} MilitaryRouteRecord;

/* The legion fields the advisor pages read (records 0x00BCB9C8). */
typedef struct MilitaryAdvisorLegion {
    uint8_t state;
    uint8_t reserved_001;
    uint8_t legion_id;          /* standard image and name */
    uint8_t deployment_blocked;
    int16_t walker_type;
    uint8_t reserved_006[0x22];
    uint8_t member_count;
    uint8_t reserved_029[3];
    int16_t morale;
    uint8_t reserved_02e[0x39];
    uint8_t empire_service;
    uint8_t reserved_068[0x12];
    int16_t strength;
    uint8_t reserved_07c[6];
    int16_t deployment_status;  /* negative while the legion is at home */
    uint8_t reserved_084[0x0c];
} MilitaryAdvisorLegion;

_Static_assert(sizeof(MilitaryRouteRecord) == 0x144, "route record stride");
_Static_assert(sizeof(MilitaryAdvisorLegion) == 0x90 &&
    offsetof(MilitaryAdvisorLegion, legion_id) == 0x02 &&
    offsetof(MilitaryAdvisorLegion, walker_type) == 0x04 &&
    offsetof(MilitaryAdvisorLegion, member_count) == 0x28 &&
    offsetof(MilitaryAdvisorLegion, morale) == 0x2c &&
    offsetof(MilitaryAdvisorLegion, empire_service) == 0x67 &&
    offsetof(MilitaryAdvisorLegion, strength) == 0x7a &&
    offsetof(MilitaryAdvisorLegion, deployment_status) == 0x82,
    "legion fields keep their native offsets");

static const PharaohScenarioEvent *request_record(const uint8_t *q)
{
    return (const PharaohScenarioEvent *)(const void *)q;
}


static int city_is_kind2(const uint8_t *cities, int32_t city)
{
    return city >= 0 && city < 0x32 &&
        ((const MilitaryRouteRecord *)(const void *)cities)[city].kind == 2;
}

/* A separate native procedure that 0x00521A60 calls. */
__declspec(noinline) void pharaoh_military_requests_scan(const PharaohRequestListOperations *r,
    const uint8_t *cities, int32_t *first_other, int32_t *first_kind2,
    int32_t *count_other, int32_t *count_kind2)
{
    *first_other = -1;
    *first_kind2 = -1;
    *count_other = 0;
    *count_kind2 = 0;
    for (const uint8_t *q = r->next(r->user_data, 0); q != 0; q = r->next(r->user_data, q)) {
        int32_t city;
        if (r->is_enabled(r->user_data, q) == 0 ||
            request_record(q)->item_runtime_value != REQUEST_MILITARY) continue;
        city = request_record(q)->route_runtime_value;
        if (city < 0 || city >= 0x32) continue;
        if (((const MilitaryRouteRecord *)(const void *)cities)[city].kind == 2) {
            if (*first_kind2 < 0) *first_kind2 = request_record(q)->id;
            ++*count_kind2;
        } else {
            if (*first_other < 0) *first_other = request_record(q)->id;
            ++*count_other;
        }
    }
}

__declspec(noinline) void pharaoh_military_requests_present(const PharaohRequestListOperations *r,
    const uint8_t *cities, uint8_t *any_other, uint8_t *any_kind2)
{
    int32_t first_other, first_kind2, count_other, count_kind2;
    pharaoh_military_requests_scan(r, cities, &first_other, &first_kind2, &count_other,
        &count_kind2);
    *any_other = count_other > 0;
    *any_kind2 = count_kind2 > 0;
}

#define OX (*g->origin_x)
#define OY (*g->origin_y)
#define PX (*g->panel_x)
#define PY (*g->panel_y)
#define TW (*g->text_width)

static const PharaohScenarioPlayerRuntime *player(const PharaohMilitaryAdvisorContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

/* Status line: 0x0B when player +0x4644 (EA5EB4), 0x0A when +0x4634 (EA5EA4),
   then 9 during an invasion, else 8. */
static int32_t threat_entry(const PharaohMilitaryAdvisorContext *c)
{
    if (player(c)->kingdom_soldiers_present != 0) return 0x0b;
    if (player(c)->enemy_presence_ticks != 0) return 0x0a;
    return c->invasion_running(c->user_data) != 0 ? 9 : 8;
}

static void border(const PharaohMilitaryAdvisorContext *c, int32_t x, int32_t y)
{
    const PharaohWindowGlobals *g = c->g;
    c->o->border(c->o->user_data, 0, x, y, 0x1e, 0x1e, 0, OX, OY);
}

typedef struct MilitaryBattleFlags {
    uint8_t fight_other, fight_kind2, siege_other, siege_kind2;
} MilitaryBattleFlags;

/* Unfiltered request scan right after 0x00521A60: state 5 = battle, 6/7 =
   siege, split by city kind. */
static MilitaryBattleFlags scan_battles(const PharaohMilitaryAdvisorContext *c)
{
    uint8_t fight_other = 0, fight_kind2 = 0, siege_other = 0, siege_kind2 = 0;
    MilitaryBattleFlags flags;
    for (const uint8_t *q = c->requests->next(c->requests->user_data, 0); q != 0;
         q = c->requests->next(c->requests->user_data, q)) {
        int kind2;
        int16_t state;
        if (request_record(q)->item_runtime_value != REQUEST_MILITARY) continue;
        kind2 = city_is_kind2(c->cities, request_record(q)->route_runtime_value);
        state = request_record(q)->state;
        if (state == 5) {
            if (kind2) fight_kind2 = 1; else fight_other = 1;
        }
        if (state == 6 || state == 7) {
            if (kind2) siege_kind2 = 1; else siege_other = 1;
        }
    }
    flags.fight_other = fight_other;
    flags.fight_kind2 = fight_kind2;
    flags.siege_other = siege_other;
    flags.siege_kind2 = siege_kind2;
    return flags;
}

/* The battle line at y+0x184. */
static void draw_battle_line(const PharaohMilitaryAdvisorContext *c,
    MilitaryBattleFlags f, uint8_t any_other, uint8_t any_kind2)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    const uint8_t fight_other = f.fight_other, fight_kind2 = f.fight_kind2;
    const uint8_t siege_other = f.siege_other, siege_kind2 = f.siege_kind2;
    int32_t entry;
    o->sprite(o->user_data, *c->bullet_image, PX + 0x32, PY + 0x185);
    entry = siege_other ? 0x0f : siege_kind2 ? 0x1c : fight_other ? 0x0e : fight_kind2 ? 0x1b :
        any_other ? 0x0d : any_kind2 ? 0x1a : 0x0c;
    o->text(o->user_data, 0x33, entry, PX + 0x46, PY + 0x184, g->fonts[PHARAOH_FONT_NORMAL], 0,
        OX, OY);
}

static void draw_formation_row(const PharaohMilitaryAdvisorContext *c, int32_t formation,
    int32_t row, uint8_t any_other, uint8_t any_kind2)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    MilitaryAdvisorLegion *const f = (MilitaryAdvisorLegion *)(void *)c->formations + formation;
    const int32_t on_ship = c->formation_on_ship(c->user_data, formation);
    const int32_t small = g->fonts[PHARAOH_FONT_F94];
    const int16_t type = f->walker_type;
    int32_t entry;
    o->sprite(u, f->legion_id + (on_ship == 0 ? *c->standard_image : *c->ship_standard_image), PX + 0x30,
        row + 0x52 + PY);
    o->text(u, 0x8a, f->legion_id, PX + 100, row + 0x53 + PY, g->fonts[PHARAOH_FONT_HEADING], 0, OX, OY);
    TW = 0;
    o->number(u, f->member_count, '@', c->space_text, PX + 100, row + 100 + PY, small, 0, OX, OY);
    entry = type == WalkerTypeCharioteer ? 0x21 : type == WalkerTypeArcher ? 0x23 : 0x22;
    o->text(u, 0x8a, entry, TW + 100 + PX, row + 100 + PY, small, 0, OX, OY);
    o->centered(u, 0x8a, f->morale / 5 + 0x25, PX + 200, row + 0x5b + PY, 0x96, small, 0,
        OX, OY);
    if (f->deployment_status < 0) {
        border(c, PX + 0x1b8, row + 0x53 + PY);
        o->sprite(u, *c->button_image, PX + 0x1bb, row + 0x56 + PY);
        border(c, PX + 500, row + 0x53 + PY);
        o->sprite(u, *c->button_image + (f->deployment_blocked == 0 ? 1 : 2), PX + 0x1f7, row + 0x56 + PY);
        border(c, PX + 0x230, row + 0x53 + PY);
        if ((on_ship != 0 ? any_kind2 : any_other) == 0) {
            f->empire_service = 0;
            o->sprite(u, *c->button_image + 5, PX + 0x233, row + 0x56 + PY);
        } else {
            o->sprite(u, *c->button_image + (f->empire_service == 0 ? 4 : 3), PX + 0x233, row + 0x56 + PY);
        }
    } else {
        o->text(u, 0x33, 0x1d, PX + 500, row + 0x56 + PY, small, 0, OX, OY);
    }
    border(c, PX + 0x168, row + 0x53 + PY);
    o->sprite(u, (f->strength + 10) / 0x14 + *c->morale_image, PX + 0x16b, row + 0x56 + PY);
}

void pharaoh_military_advisor_draw(const PharaohMilitaryAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    const int32_t normal = g->fonts[PHARAOH_FONT_NORMAL];
    const int32_t step = 5 - *g->open_ticks;
    uint8_t any_other, any_kind2;
    MilitaryBattleFlags battles;
    int32_t line;
    PX = OX;
    PY = OY;
    *g->panel_width = 0x28;
    *g->panel_height = 0x1a;
    if (step > 4) return;
    if (step > 0) {
        o->rect(u, step * 0x10 + OX, OY + step * 8, (0x28 - step * 2) * 0x10,
            (0x1a - step * 2) * 0x10, 0);
        return;
    }
    o->panel(u, OX, OY, 0x28, 0x1a);
    o->sprite(u, *c->portrait_image + 1, PX + 10, PY + 10);
    o->text(u, 0x33, 0, PX + 0x3c, PY + 0x0c, g->fonts[PHARAOH_FONT_TITLE], 0, OX, OY);
    o->text(u, 0x33, 1, PX + 0x1a9, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 2, PX + 0x1a9, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 3, PX + 0x1ea, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 4, PX + 0x1ea, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 0x11, PX + 0x15e, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x12, PX + 0x14a, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x8a, 0x24, PX + 0xfa, PY + 0x3a, normal, 0, OX, OY);
    *c->formation_count = c->active_formation_count(c->user_data);
    pharaoh_military_requests_present(c->requests, c->cities, &any_other, &any_kind2);
    battles = scan_battles(c);
    if (*c->formation_count < 1) {
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x167);
        o->text(u, 0x33, threat_entry(c), PX + 0x46, PY + 0x166, normal, 0, OX, OY);
    } else {
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x15d);
        TW = 0;
        c->amount(c->user_data, 8, 0x2e, player(c)->military_counts[PHARAOH_PLAYER_COUNT_SOLDIERS], PX + 0x46, PY + 0x15c,
            normal, 0);
        o->text(u, 0x33, 7, TW + 0x46 + PX, PY + 0x15c, normal, 0, OX, OY);
        c->amount(c->user_data, 8, 0x30, player(c)->military_counts[PHARAOH_PLAYER_COUNT_LEGIONS], TW + 0x46 + PX, PY + 0x15c,
            normal, 0);
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x171);
        o->text(u, 0x33, threat_entry(c), PX + 0x46, PY + 0x170, normal, 0, OX, OY);
    }
    draw_battle_line(c, battles, any_other, any_kind2);
    o->inner_panel(u, PX + 0x20, PY + 0x46, 0x24, 0x11, OX, OY);
    if (*c->formation_count < 1) {
        c->multiline(c->user_data, 0x33, 0x10, PX + 0x40, PY + 200, 0x1f0,
            g->fonts[PHARAOH_FONT_F94], 0, OX, OY);
    } else {
        line = 0;
        for (int32_t i = 0; i < *c->formation_count; line += 0x2c)
            draw_formation_row(c, c->nth_active_formation(c->user_data, ++i), line, any_other,
                any_kind2);
    }
    o->sprite(u, *c->footer_image + 1, PX + 0x214, PY + 0x15b);
}

void pharaoh_military_advisor_draw_foreground(const PharaohMilitaryAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    const int32_t normal = g->fonts[PHARAOH_FONT_NORMAL];
    uint8_t any_other, any_kind2, recall = 0;
    if (5 - *g->open_ticks > 0) return;
    PX = OX;
    PY = OY;
    *g->panel_width = 0x28;
    *g->panel_height = 0x1a;
    *c->formation_count = c->active_formation_count(c->user_data);
    pharaoh_military_requests_present(c->requests, c->cities, &any_other, &any_kind2);
    for (int32_t i = 0, focus = 2, row = 0; i < *c->formation_count; focus += 3, row += 0x2c) {
        const int32_t formation = c->nth_active_formation(c->user_data, ++i);
        const MilitaryAdvisorLegion *f = (const MilitaryAdvisorLegion *)(const void *)c->formations +
            formation;
        int32_t on_ship;
        if (f->deployment_status >= 0) continue;
        o->border(u, 0, PX + 0x1b8, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus - 1, OX, OY);
        o->border(u, 0, PX + 500, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus, OX, OY);
        on_ship = c->formation_on_ship(c->user_data, formation);
        o->border(u, 0, PX + 0x230, row + 0x53 + PY, 0x1e, 0x1e,
            (on_ship != 0 ? any_kind2 : any_other) != 0 && *g->focus == focus + 1, OX, OY);
        if (f->empire_service != 0) recall = 1;
    }
    o->border_rect(u, 0, c->return_rect, *g->focus == 0x13, 0, 0);
    if (recall) {
        o->border_rect(u, 0, c->recall_rect, *g->focus == 0x14, 0, 0);
        o->text(u, 0x33, 0x1e, PX + 0x226, PY + 0x28, normal, 0, OX, OY);
        o->text(u, 0x33, 0x1f, PX + 0x226, PY + 0x36, normal, 0, OX, OY);
        *c->recall_shown = 1;
        return;
    }
    o->text(u, 0x33, 5, PX + 0x226, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 6, PX + 0x226, PY + 0x3a, normal, 0, OX, OY);
    *c->recall_shown = 0;
}


uint8_t pharaoh_navy_advisor_ship_is_docked(const PharaohMilitaryAdvisorContext *c,
    int32_t walker)
{
    const PharaohWalkerQueryRecord *w = (const PharaohWalkerQueryRecord *)(const void *)c->walkers + walker;
    const PharaohBuildingTypeRecord *b =
        (const PharaohBuildingTypeRecord *)(const void *)c->buildings + w->building_id;
    const int32_t saved_x = *c->water_x, saved_y = *c->water_y;
    uint8_t docked = 1;
    c->water_tile_next_to(c->user_data, b->x, b->y, b->size);
    if (w->destination_x != *c->water_x || w->destination_y != *c->water_y) docked = 0;
    *c->water_x = saved_x;
    *c->water_y = saved_y;
    return docked;
}

static void draw_ship_row(const PharaohMilitaryAdvisorContext *c, int32_t walker, int32_t row,
    uint8_t any_kind2)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    PharaohWalkerQueryRecord *const w = (PharaohWalkerQueryRecord *)(void *)c->walkers + walker;
    const int32_t small = g->fonts[PHARAOH_FONT_F94];
    o->sprite(u, *c->ship_image, PX + 0x30, row + 0x52 + PY);
    o->text(u, 0x33, 0x14, PX + 100, row + 0x53 + PY, g->fonts[PHARAOH_FONT_HEADING], 0, OX, OY);
    o->centered(u, 0xb8, c->crew_text(c->user_data, walker), PX + 0x8c, row + 0x5b + PY, 0x96,
        small, 0, OX, OY);
    if (w->request_event_id < 0) {
        border(c, PX + 0x1b8, row + 0x53 + PY);
        o->sprite(u, *c->button_image, PX + 0x1bb, row + 0x56 + PY);
        border(c, PX + 500, row + 0x53 + PY);
        o->sprite(u, *c->button_image +
            (pharaoh_navy_advisor_ship_is_docked(c, walker) == 0 ? 1 : 2),
            PX + 0x1f7, row + 0x56 + PY);
        border(c, PX + 0x230, row + 0x53 + PY);
        if (any_kind2 == 0) {
            w->kingdom_service = 0;
            o->sprite(u, *c->button_image + 5, PX + 0x233, row + 0x56 + PY);
        } else {
            o->sprite(u, *c->button_image + (w->kingdom_service == 0 ? 4 : 3), PX + 0x233, row + 0x56 + PY);
        }
    } else {
        o->text(u, 0x33, 0x1d, PX + 500, row + 0x56 + PY, small, 0, OX, OY);
    }
    o->centered(u, 0xb8, c->hull_text(c->user_data, walker), PX + 0x111, row + 0x5b + PY, 0x96,
        small, 0, OX, OY);
}

void pharaoh_navy_advisor_draw(const PharaohMilitaryAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    const int32_t normal = g->fonts[PHARAOH_FONT_NORMAL];
    const int32_t step = 5 - *g->open_ticks;
    uint8_t any_other, any_kind2;
    MilitaryBattleFlags battles;
    PX = OX;
    PY = OY;
    *g->panel_width = 0x28;
    *g->panel_height = 0x1a;
    if (step > 4) return;
    if (step > 0) {
        o->rect(u, step * 0x10 + OX, OY + step * 8, (0x28 - step * 2) * 0x10,
            (0x1a - step * 2) * 0x10, 0);
        return;
    }
    o->panel(u, OX, OY, 0x28, 0x1a);
    o->sprite(u, *c->portrait_image + 1, PX + 10, PY + 10);
    o->text(u, 0x33, 0x13, PX + 0x3c, PY + 0x0c, g->fonts[PHARAOH_FONT_TITLE], 0, OX, OY);
    o->text(u, 0x33, 1, PX + 0x1a7, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x14, PX + 0x1a7, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 3, PX + 0x1e0, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x15, PX + 0x1e0, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 0x16, PX + 0x13b, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 0x17, PX + 300, PY + 0x3a, normal, 0, OX, OY);
    o->text(u, 0x33, 0x18, PX + 0xaa, PY + 0x3a, normal, 0, OX, OY);
    *c->ship_count = player(c)->military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS];
    pharaoh_military_requests_present(c->requests, c->cities, &any_other, &any_kind2);
    battles = scan_battles(c);
    if (*c->ship_count < 1) {
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x167);
        o->text(u, 0x33, threat_entry(c), PX + 0x46, PY + 0x166, normal, 0, OX, OY);
    } else {
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x15d);
        TW = 0;
        c->amount(c->user_data, 8, 0x32, player(c)->military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS], PX + 0x46, PY + 0x15c,
            normal, 0);
        if (player(c)->transport_ships != 0) {
            o->text(u, 0x33, 0x20, TW + 0x46 + PX, PY + 0x15c, normal, 0, OX, OY);
            c->amount(c->user_data, 8, 0x3a, player(c)->transport_ships, TW + 0x46 + PX,
                PY + 0x15c, normal, 0);
        }
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x171);
        o->text(u, 0x33, threat_entry(c), PX + 0x46, PY + 0x170, normal, 0, OX, OY);
    }
    draw_battle_line(c, battles, any_other, any_kind2);
    o->inner_panel(u, PX + 0x20, PY + 0x46, 0x24, 0x11, OX, OY);
    if (*c->ship_count < 1) {
        c->multiline(c->user_data, 0x33, 0x19, PX + 0x40, PY + 200, 0x1f0,
            g->fonts[PHARAOH_FONT_F94], 0, OX, OY);
    } else {
        for (int32_t i = 0, row = 0; i < *c->ship_count; row += 0x2c)
            draw_ship_row(c, c->nth_ship(c->user_data, ++i), row, any_kind2);
    }
    o->sprite(u, *c->footer_image, PX + 0x214, PY + 0x15b);
}

void pharaoh_navy_advisor_draw_foreground(const PharaohMilitaryAdvisorContext *c)
{
    const PharaohWindowGlobals *g = c->g;
    const PharaohWindowDrawOperations *o = c->o;
    void *u = o->user_data;
    const int32_t normal = g->fonts[PHARAOH_FONT_NORMAL];
    uint8_t any_other, any_kind2, recall = 0;
    if (5 - *g->open_ticks > 0) return;
    PX = OX;
    PY = OY;
    *c->ship_count = player(c)->military_counts[PHARAOH_PLAYER_COUNT_WARSHIPS];
    *g->panel_width = 0x28;
    *g->panel_height = 0x1a;
    pharaoh_military_requests_present(c->requests, c->cities, &any_other, &any_kind2);
    for (int32_t i = 0, focus = 2, row = 0; i < *c->ship_count; focus += 3, row += 0x2c) {
        const int32_t walker = c->nth_ship(c->user_data, ++i);
        const PharaohWalkerQueryRecord *w = (const PharaohWalkerQueryRecord *)(const void *)c->walkers +
            walker;
        if (w->request_event_id >= 0) continue;
        o->border(u, 0, PX + 0x1b8, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus - 1, OX, OY);
        if (w->kingdom_service != 0) recall = 1;
        o->border(u, 0, PX + 500, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus, OX, OY);
        o->border(u, 0, PX + 0x230, row + 0x53 + PY, 0x1e, 0x1e,
            any_kind2 != 0 && *g->focus == focus + 1, OX, OY);
    }
    o->border_rect(u, 0, c->navy_return_rect, *g->focus == 0x13, 0, 0);
    if (recall) {
        o->border_rect(u, 0, c->navy_recall_rect, *g->focus == 0x14, 0, 0);
        o->text(u, 0x33, 0x1e, PX + 0x226, PY + 0x28, normal, 0, OX, OY);
        o->text(u, 0x33, 0x1f, PX + 0x226, PY + 0x36, normal, 0, OX, OY);
        *c->recall_shown = 1;
        return;
    }
    o->text(u, 0x33, 5, PX + 0x226, PY + 0x2b, normal, 0, OX, OY);
    o->text(u, 0x33, 6, PX + 0x226, PY + 0x3a, normal, 0, OX, OY);
    *c->recall_shown = 0;
}
