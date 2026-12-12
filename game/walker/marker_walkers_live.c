#include "pharaoh/walker/marker_walkers_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/scenario/player_record.h"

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

    if ((c->terrain[w->grid_offset] & TerrainMaskWaterFloodplain) == TerrainMaskWaterFloodplain) {
        c->set_dead(c->user_data, id);
        return;
    }
    ++((PharaohScenarioPlayerRuntime *)(void *)c->players + *c->current_player)->kingdom_soldiers_present;
    if (++w->animation_frame >= 12) w->animation_frame = 0;
    w->cart_image_id = 0;
    w->cross_country_setup.reserved_059 = 1;
    c->soldier_tick(c->user_data);
    w = &c->walkers[*c->current_walker];
    if (w->action_state == WalkerActionFighting) d = (int8_t)w->reserved_013;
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
    if (w->action_state == WalkerActionFighting) {
        w->image_id = w->combat_delay < 12 ? base + d : base + (w->combat_delay - 12) / 2 * 8 + d;
    } else if (w->action_state == SoldierActionDeployed) {
        w->image_id = group(c->image_groups, 106) + d; /* 0x00F55F04 */
    } else if (w->action_state == WalkerActionDying) {
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + base + 0x98;
    } else {
        w->image_id = base + w->animation_frame * 8 + 0x30 + d;
    }
}

enum { BoatWaiting = 8, BoatSailing = 9, BoatArrived = 10, ScenarioEditorShowsBoats = 0x3D9, /* 0x00784CB1 */
    SailGroup = 422, FlagshipSailGroup = 432, RowGroup = 423, BargeGroup = 424, RaftGroup = 425 };

static int16_t scenario_word(const uint8_t *m, int32_t offset)
{
    return (int16_t)(m[offset] | m[offset + 1] << 8);
}

static int32_t next_wait(const PharaohRiverBoatLive *c, int16_t trip)
{
    if (trip >= 400) return c->random(c->user_data) & 7;
    if (trip >= 200) return (c->random(c->user_data) & 15) + 50;
    if (trip >= 100) return (c->random(c->user_data) & 31) + 100;
    if (trip >= 50) return (c->random(c->user_data) & 63) + 200;
    return c->random(c->user_data) + 300;
}

void pharaoh_walker_river_boat_action_live(const PharaohRiverBoatLive *c)
{
    PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    const uint8_t *m = c->scenario;
    const int32_t speed = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->speed;

    w->is_boat = 2;
    if (scenario_word(m, BoatExitPoint) == -1 || scenario_word(m, BoatExitPoint + 2) == -1) return;
    w->is_ghost = 0;
    w->cart_image_id = 0;
    w->terrain_usage = 0;
    if (w->action_state == BoatWaiting) {
        w->is_ghost = 1;
        if (--w->wait_ticks <= 0) {
            uint32_t *pending = &((PharaohScenarioPlayerRuntime *)(void *)c->players +
                *c->current_player)->river_boat_pending_cargo;
            w->action_state = BoatSailing;
            w->wait_ticks = 0;
            if (*pending != 0 && w->resource_id == ResourceNone) {
                w->reserved_066[0] = 1;
                *pending = 0;
            }
            w->destination_x = m[BoatExitPoint];
            w->destination_y = m[BoatExitPoint + 2];
        }
    } else if (w->action_state == BoatSailing) {
        if (!w->reserved_003) {
            w->reserved_003 = 1;
            ++w->wait_ticks;
            c->move(c->user_data, *c->current_walker, speed);
            w = &c->walkers[*c->current_walker];
            w->is_ghost = 0;
            w->high_layer_077 = 0;
            if (w->direction == WalkerDirectionArrived || w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->action_state = BoatArrived;
        } else {
            w->reserved_003 = 0;
        }
    } else if (w->action_state == BoatArrived) {
        int32_t wait;
        w->is_ghost = 1;
        w->reserved_066[0] = 0;
        w->action_state = BoatWaiting;
        wait = next_wait(c, w->wait_ticks);
        w = &c->walkers[*c->current_walker];
        w->wait_ticks = (int16_t)wait;
        c->detach_from_tile(c->user_data, *c->current_walker);
        w = &c->walkers[*c->current_walker];
        w->x = m[BoatEntryPoint];
        w->y = m[BoatEntryPoint + 2];
        w->grid_offset = *c->grid_origin + w->x + w->y * GridWidth;
        w->cross_country_x = (int16_t)(w->x * 15);
        w->cross_country_y = (int16_t)(w->y * 15);
    } else {
        w->action_state = BoatWaiting;
    }
    switch (w->resource_id) {
    case ResourceNone:
        if (++w->animation_frame >= 12) w->animation_frame = 0;
        w->image_id = c->sail_frames[w->animation_frame] +
            group(c->image_groups, w->reserved_066[0] ? FlagshipSailGroup : SailGroup);
        break;
    case ResourceGrain:
    case ResourceMeat:
        if (++w->animation_frame >= 24) w->animation_frame = 0;
        w->image_id = c->row_frames[w->animation_frame] +
            group(c->image_groups, w->resource_id == ResourceGrain ? RowGroup : BargeGroup);
        break;
    case ResourceLettuce: {
        int32_t frame;
        if (++w->animation_frame >= 24) w->animation_frame = 0;
        frame = c->raft_frames[w->animation_frame];
        w->image_id = frame == -1 ? 0 : frame + group(c->image_groups, RaftGroup);
        break;
    }
    default:
        break;
    }
    if (*c->editor_active == 1 && m[ScenarioEditorShowsBoats] == 0) w->image_id = 0;
}
