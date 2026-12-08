#include "pharaoh/walker/marker_walkers_live.h"

enum { WalkerDead = 2, GridWidth = 228 };

/* Map flag group indexes (0x00F55BB4 + index * 8). */
enum {
    FlagAnimationGroup = 408, /* 0x00F56874 */
    PointFlagGroup = 409,     /* 0x00F5687C */
    HerdFlagGroup = 396,      /* 0x00F56814 */
    RiverFlagGroup = 446,     /* 0x00F569A4 */
    OtherFlagGroup = 348,     /* 0x00F56694 */
    FishingFlagGroup = 713    /* 0x00F571FC */
};

/* Scenario metadata offsets (0x007848D8 + offset), each point a byte pair. */
enum {
    EntryPoint = 0x388,        /* 0x00784C60 */
    ExitPoint = 0x38C,         /* 0x00784C64 */
    RiverEntryPoint = 0x390,   /* 0x00784C68 */
    BoatEntryPoint = 0x3B4,    /* 0x00784C8C */
    BoatExitPoint = 0x3B8,     /* 0x00784C90 */
    FishingX = 0x280,          /* 0x00784B58 */
    FishingY = 0x290,          /* 0x00784B68 */
    HerdX = 0x260,             /* 0x00784B38 */
    HerdY = 0x268,             /* 0x00784B40 */
    PreyX = 0x380,             /* 0x00784C58 */
    PreyY = 0x390,             /* 0x00784C68 */
    DisembarkX = 0x474,        /* 0x00784D4C */
    DisembarkY = 0x480,        /* 0x00784D58 */
    InvasionX = 0x284,         /* 0x00784B5C */
    InvasionY = 0x2A4          /* 0x00784B7C */
};

static int32_t group(const int32_t (*groups)[2], int32_t index)
{
    return groups[index][0];
}

static void place_on_tile(PharaohWalkerQueryRecord *w, int32_t grid_origin)
{
    w->grid_offset = grid_origin + w->x + w->y * GridWidth;
    w->cross_country_x = (int16_t)(w->cross_country_x + 7);
    w->cross_country_y = (int16_t)(w->cross_country_y + 7);
}

void pharaoh_walker_map_flag_action_live(const PharaohMapFlagLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const uint8_t *m = c->scenario;
    const uint32_t r = w->resource_id;
    int32_t image;

    if (++w->animation_frame >= 8) w->animation_frame = 0;
    w->image_id = w->animation_frame + group(c->image_groups, FlagAnimationGroup);
    c->detach_from_tile(c->user_data, id);
    w = &c->walkers[id];
    if (r == 1) {
        w->x = m[EntryPoint]; w->y = m[EntryPoint + 2];
        image = group(c->image_groups, PointFlagGroup);
    } else if (r == 2) {
        w->x = m[ExitPoint]; w->y = m[ExitPoint + 2];
        image = group(c->image_groups, PointFlagGroup) + 2;
    } else if (r == 3) {
        w->x = m[RiverEntryPoint]; w->y = m[RiverEntryPoint + 2];
        image = group(c->image_groups, PointFlagGroup) + 3;
    } else if (r == 12) {
        w->x = m[BoatEntryPoint]; w->y = m[BoatEntryPoint + 2];
        image = group(c->image_groups, PointFlagGroup) + 4;
    } else if (r == 13) {
        w->x = m[BoatExitPoint]; w->y = m[BoatExitPoint + 2];
        image = group(c->image_groups, PointFlagGroup) + 5;
    } else if (r >= 14 && r <= 21) {
        w->x = m[FishingX + r * 2]; w->y = m[FishingY + r * 2];
        image = group(c->image_groups, FishingFlagGroup) + 7;
    } else if (r >= 22 && r <= 25) {
        w->x = m[HerdX + r * 2]; w->y = m[HerdY + r * 2];
        image = group(c->image_groups, HerdFlagGroup) + 1;
    } else if (r >= 26 && r <= 29) {
        w->x = m[PreyX + r * 4]; w->y = m[PreyY + r * 4];
        image = group(c->image_groups, HerdFlagGroup) + 5;
    } else if (r >= 30 && r <= 32) {
        w->x = m[DisembarkX + r * 4]; w->y = m[DisembarkY + r * 4];
        image = group(c->image_groups, RiverFlagGroup);
    } else {
        w->x = m[InvasionX + r * 2]; w->y = m[InvasionY + r * 2];
        image = (int32_t)r - 50 < 8 ? group(c->image_groups, PointFlagGroup) + 1
                                    : group(c->image_groups, OtherFlagGroup);
    }
    w->cart_image_id = image;
    w->cross_country_x = (int16_t)(w->x * 15);
    w->cross_country_y = (int16_t)(w->y * 15);
    place_on_tile(w, *c->grid_origin);
    c->attach_to_tile(c->user_data, id);
}

void pharaoh_walker_water_drift_action_live(const PharaohWaterDriftLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];

    w->is_ghost = 0;
    w->high_layer_077 = 0;
    w->is_boat = 1;
    if (++w->animation_frame >= 36) w->state = WalkerDead;
    if (w->wait_ticks < 1000) {
        c->detach_from_tile(c->user_data, id);
        if (c->find_free_water(c->user_data, *c->current_walker)) {
            w = &c->walkers[*c->current_walker];
            w->x = (int16_t)*c->result_x;
            w->y = (int16_t)*c->result_y;
            w->cross_country_x = (int16_t)(w->x * 15);
            w->cross_country_y = (int16_t)(w->y * 15);
            place_on_tile(w, *c->grid_origin);
        }
        c->attach_to_tile(c->user_data, *c->current_walker);
        w = &c->walkers[*c->current_walker];
        w->wait_ticks = 1000;
    }
    w->image_id = w->animation_frame + group(c->image_groups, 577); /* 0x00F56DBC */
}

void pharaoh_walker_formation_sentry_action_live(const PharaohFormationSentryLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t d, base;

    if ((c->terrain[w->grid_offset] & 0x10004u) == 0x10004u) {
        c->set_dead(c->user_data, id);
        return;
    }
    ++*(int32_t *)(c->players + *c->current_player * 0x49D8u + 0x4644u);
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    w->cross_country_setup.reserved_059 = 1;
    c->soldier_tick(c->user_data);
    w = &c->walkers[*c->current_walker];
    if (w->action_state == 5) d = (int8_t)w->reserved_013;
    else if ((int8_t)w->direction >= 8) d = (int8_t)w->previous_direction;
    else d = (int8_t)w->direction;
    d -= *c->orientation;
    *c->image_direction = d;
    if (d < 0) {
        d += 8;
        *c->image_direction = d;
    }
    base = group(c->image_groups, 257); /* 0x00F563BC, tower sentry */
    if (w->direction == 11) w->image_id = base + (w->combat_delay - 12) / 2 * 8 + d;
    if (w->action_state == 5) {
        w->image_id = w->combat_delay < 12 ? base + d : base + (w->combat_delay - 12) / 2 * 8 + d;
    } else if (w->action_state == 12) {
        w->image_id = group(c->image_groups, 106) + d; /* 0x00F55F04 */
    } else if (w->action_state == 4) {
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + base + 0x98;
    } else {
        w->image_id = base + w->animation_frame * 8 + 0x30 + d;
    }
}
