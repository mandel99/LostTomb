/* Military advisor page and its scenario request scan. */
#include "pharaoh/ui/military_advisor.h"

#include <string.h>

enum { PLAYERS = 0x00ea1870, PLAYER_BYTES = 0x49d8, FORMATION_BYTES = 0x90, CITY_BYTES = 0x144,
    REQUEST_MILITARY = 0x25 };

static int16_t word_at(const uint8_t *p, size_t offset)
{
    int16_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

static int city_is_kind2(const uint8_t *cities, int32_t city)
{
    return city >= 0 && city < 0x32 && cities[(size_t)city * CITY_BYTES] == 2;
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
        if (r->is_enabled(r->user_data, q) == 0 || word_at(q, 4) != REQUEST_MILITARY) continue;
        city = word_at(q, 0x1c);
        if (city < 0 || city >= 0x32) continue;
        if (cities[(size_t)city * CITY_BYTES] == 2) {
            if (*first_kind2 < 0) *first_kind2 = word_at(q, 0);
            ++*count_kind2;
        } else {
            if (*first_other < 0) *first_other = word_at(q, 0);
            ++*count_other;
        }
    }
}

void pharaoh_military_requests_present(const PharaohRequestListOperations *r,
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

static int32_t player_dword(const PharaohMilitaryAdvisorContext *c, uint32_t address)
{
    int32_t v;
    memcpy(&v, c->players + (size_t)*c->current_player * PLAYER_BYTES + (address - PLAYERS), sizeof v);
    return v;
}

static uint8_t player_byte(const PharaohMilitaryAdvisorContext *c, uint32_t address)
{
    return c->players[(size_t)*c->current_player * PLAYER_BYTES + (address - PLAYERS)];
}

/* Status line: 0x0B when player +0x4644 (EA5EB4), 0x0A when +0x4634 (EA5EA4),
   then 9 during an invasion, else 8. */
static int32_t threat_entry(const PharaohMilitaryAdvisorContext *c)
{
    if (player_dword(c, 0x00ea5eb4) != 0) return 0x0b;
    if (player_dword(c, 0x00ea5ea4) != 0) return 0x0a;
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
        if (word_at(q, 4) != REQUEST_MILITARY) continue;
        kind2 = city_is_kind2(c->cities, word_at(q, 0x1c));
        state = word_at(q, 0x30);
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
    uint8_t *f = c->formations + (size_t)formation * FORMATION_BYTES;
    const int32_t on_ship = c->formation_on_ship(c->user_data, formation);
    const int32_t small = g->fonts[PHARAOH_FONT_F94];
    const int16_t type = word_at(f, 4);
    int32_t entry;
    o->sprite(u, f[2] + (on_ship == 0 ? *c->standard_image : *c->ship_standard_image), PX + 0x30,
        row + 0x52 + PY);
    o->text(u, 0x8a, f[2], PX + 100, row + 0x53 + PY, g->fonts[PHARAOH_FONT_HEADING], 0, OX, OY);
    TW = 0;
    o->number(u, f[0x28], '@', c->space_text, PX + 100, row + 100 + PY, small, 0, OX, OY);
    entry = type == 0x0d ? 0x21 : type == 0x0b ? 0x23 : 0x22;
    o->text(u, 0x8a, entry, TW + 100 + PX, row + 100 + PY, small, 0, OX, OY);
    o->centered(u, 0x8a, word_at(f, 0x2c) / 5 + 0x25, PX + 200, row + 0x5b + PY, 0x96, small, 0,
        OX, OY);
    if (word_at(f, 0x82) < 0) {
        border(c, PX + 0x1b8, row + 0x53 + PY);
        o->sprite(u, *c->button_image, PX + 0x1bb, row + 0x56 + PY);
        border(c, PX + 500, row + 0x53 + PY);
        o->sprite(u, *c->button_image + (f[3] == 0 ? 1 : 2), PX + 0x1f7, row + 0x56 + PY);
        border(c, PX + 0x230, row + 0x53 + PY);
        if ((on_ship != 0 ? any_kind2 : any_other) == 0) {
            f[0x67] = 0;
            o->sprite(u, *c->button_image + 5, PX + 0x233, row + 0x56 + PY);
        } else {
            o->sprite(u, *c->button_image + (f[0x67] == 0 ? 4 : 3), PX + 0x233, row + 0x56 + PY);
        }
    } else {
        o->text(u, 0x33, 0x1d, PX + 500, row + 0x56 + PY, small, 0, OX, OY);
    }
    border(c, PX + 0x168, row + 0x53 + PY);
    o->sprite(u, (word_at(f, 0x7a) + 10) / 0x14 + *c->morale_image, PX + 0x16b, row + 0x56 + PY);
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
        c->amount(c->user_data, 8, 0x2e, player_byte(c, 0x00ea5edf), PX + 0x46, PY + 0x15c,
            normal, 0);
        o->text(u, 0x33, 7, TW + 0x46 + PX, PY + 0x15c, normal, 0, OX, OY);
        c->amount(c->user_data, 8, 0x30, player_byte(c, 0x00ea5edc), TW + 0x46 + PX, PY + 0x15c,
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
        const uint8_t *f = c->formations + (size_t)formation * FORMATION_BYTES;
        int32_t on_ship;
        if (word_at(f, 0x82) >= 0) continue;
        o->border(u, 0, PX + 0x1b8, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus - 1, OX, OY);
        o->border(u, 0, PX + 500, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus, OX, OY);
        on_ship = c->formation_on_ship(c->user_data, formation);
        o->border(u, 0, PX + 0x230, row + 0x53 + PY, 0x1e, 0x1e,
            (on_ship != 0 ? any_kind2 : any_other) != 0 && *g->focus == focus + 1, OX, OY);
        if (f[0x67] != 0) recall = 1;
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

enum { WALKER_BYTES = 0x184, BUILDING_BYTES = 0x108 };

uint8_t pharaoh_navy_advisor_ship_is_docked(const PharaohMilitaryAdvisorContext *c,
    int32_t walker)
{
    const uint8_t *w = c->walkers + (size_t)walker * WALKER_BYTES;
    const uint8_t *b = c->buildings + (size_t)word_at(w, 0x5a) * BUILDING_BYTES;
    const int32_t saved_x = *c->water_x, saved_y = *c->water_y;
    uint8_t docked = 1;
    c->water_tile_next_to(c->user_data, word_at(b, 6), word_at(b, 8), b[3]);
    if (word_at(w, 0x24) != *c->water_x || word_at(w, 0x26) != *c->water_y) docked = 0;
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
    uint8_t *w = c->walkers + (size_t)walker * WALKER_BYTES;
    const int32_t small = g->fonts[PHARAOH_FONT_F94];
    o->sprite(u, *c->ship_image, PX + 0x30, row + 0x52 + PY);
    o->text(u, 0x33, 0x14, PX + 100, row + 0x53 + PY, g->fonts[PHARAOH_FONT_HEADING], 0, OX, OY);
    o->centered(u, 0xb8, c->crew_text(c->user_data, walker), PX + 0x8c, row + 0x5b + PY, 0x96,
        small, 0, OX, OY);
    if (word_at(w, 0x132) < 0) {
        border(c, PX + 0x1b8, row + 0x53 + PY);
        o->sprite(u, *c->button_image, PX + 0x1bb, row + 0x56 + PY);
        border(c, PX + 500, row + 0x53 + PY);
        o->sprite(u, *c->button_image +
            (pharaoh_navy_advisor_ship_is_docked(c, walker) == 0 ? 1 : 2),
            PX + 0x1f7, row + 0x56 + PY);
        border(c, PX + 0x230, row + 0x53 + PY);
        if (any_kind2 == 0) {
            w[2] = 0;
            o->sprite(u, *c->button_image + 5, PX + 0x233, row + 0x56 + PY);
        } else {
            o->sprite(u, *c->button_image + (w[2] == 0 ? 4 : 3), PX + 0x233, row + 0x56 + PY);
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
    *c->ship_count = player_byte(c, 0x00ea5ed8);
    pharaoh_military_requests_present(c->requests, c->cities, &any_other, &any_kind2);
    battles = scan_battles(c);
    if (*c->ship_count < 1) {
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x167);
        o->text(u, 0x33, threat_entry(c), PX + 0x46, PY + 0x166, normal, 0, OX, OY);
    } else {
        o->sprite(u, *c->bullet_image, PX + 0x32, PY + 0x15d);
        TW = 0;
        c->amount(c->user_data, 8, 0x32, player_byte(c, 0x00ea5ed8), PX + 0x46, PY + 0x15c,
            normal, 0);
        if (player_byte(c, 0x00ea5ed4) != 0) {
            o->text(u, 0x33, 0x20, TW + 0x46 + PX, PY + 0x15c, normal, 0, OX, OY);
            c->amount(c->user_data, 8, 0x3a, player_byte(c, 0x00ea5ed4), TW + 0x46 + PX,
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
    *c->ship_count = player_byte(c, 0x00ea5ed8);
    *g->panel_width = 0x28;
    *g->panel_height = 0x1a;
    pharaoh_military_requests_present(c->requests, c->cities, &any_other, &any_kind2);
    for (int32_t i = 0, focus = 2, row = 0; i < *c->ship_count; focus += 3, row += 0x2c) {
        const int32_t walker = c->nth_ship(c->user_data, ++i);
        const uint8_t *w = c->walkers + (size_t)walker * WALKER_BYTES;
        if (word_at(w, 0x132) >= 0) continue;
        o->border(u, 0, PX + 0x1b8, row + 0x53 + PY, 0x1e, 0x1e, *g->focus == focus - 1, OX, OY);
        if (w[2] != 0) recall = 1;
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
