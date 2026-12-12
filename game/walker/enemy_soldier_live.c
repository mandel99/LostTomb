#include "pharaoh/walker/enemy_soldier_live.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohNativeLegionRecord,missile_fired)==0x5c &&
    offsetof(PharaohWalkerQueryRecord,cart_offset_x)==0x6c &&
    offsetof(PharaohWalkerQueryRecord,cart_image_id)==0x180 &&
    offsetof(PharaohWalkerQueryRecord,wait_ticks)==0x36,"enemy soldier fields");

enum { SoldierFrames = 12, SoldierFightFacing = 11, CartGroup = 152 };
/* Image runs inside the one-sheet enemy groups: eight directions per frame,
   twelve walking frames, then the fighting frames and the corpse frames. */
enum { SheetFightImages = 12 * 8, SheetCorpseImages = 18 * 8,
    ShortSheetCorpseImages = 13 * 8 };

typedef struct SoldierImages { int32_t walk, death, fight; } SoldierImages;

/* The chariot actions build this signed byte table on their stack. */
static const int8_t cart_offsets[8][2] = {
    {22,-18},{27,-3},{23,17},{0,11},{-21,17},{-25,-1},{-17,-17},{0,-12}};

/* Advances the walk frame and returns the walker before its tick. */
static PharaohWalkerQueryRecord *soldier_advance(const PharaohEnemySoldierLive *c,
    uint8_t route_mode)
{
    PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    if (++w->animation_frame >= SoldierFrames) w->animation_frame = 0;
    w->cart_image_id = 0;
    w->cross_country_setup.reserved_059 = route_mode;
    return w;
}

/* Returns the walker before its tick, or NULL once a walker on a blocked tile is removed. */
static PharaohWalkerQueryRecord *soldier_prepare(const PharaohEnemySoldierLive *c,
    uint8_t route_mode)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    if ((c->terrain[w->grid_offset] & TerrainMaskWaterFloodplain) == TerrainMaskWaterFloodplain) {
        c->remove_walker(c->user_data, id);
        return NULL;
    }
    return soldier_advance(c, route_mode);
}

static PharaohWalkerQueryRecord *soldier_tick(const PharaohEnemySoldierLive *c)
{
    c->soldier_tick(c->user_data);
    return &c->walkers[*c->current_walker];
}

static int32_t soldier_facing(const PharaohWalkerQueryRecord *w)
{
    if (w->action_state == WalkerActionFighting) return (int8_t)w->reserved_013;
    if ((int8_t)w->direction >= 8) return (int8_t)w->previous_direction;
    return (int8_t)w->direction;
}

/* A formation that fired a volley keeps facing its walking direction. */
static int32_t volley_facing(const PharaohEnemySoldierLive *c, const PharaohWalkerQueryRecord *w,
    int32_t formation)
{
    if (w->action_state != WalkerActionFighting && c->formations[formation].missile_fired)
        return (int8_t)w->direction;
    return soldier_facing(w);
}

static int32_t publish_direction(const PharaohEnemySoldierLive *c, int32_t direction)
{
    direction -= *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    return direction;
}

/* The enemy sets: the first group when open play is set, the second otherwise. */
static SoldierImages enemy_images(const PharaohEnemySoldierLive *c, int32_t first, int32_t second)
{
    const int32_t group = *c->open_play ? first : second;
    return (SoldierImages){c->image_groups[group][0], c->image_groups[group + 1][0],
        c->image_groups[group + 2][0]};
}

static SoldierImages kingdom_images(const PharaohEnemySoldierLive *c, int32_t group)
{
    return (SoldierImages){c->image_groups[group][0], c->image_groups[group + 1][0],
        c->image_groups[group + 2][0]};
}

static int32_t fight_image(uint8_t frame, int32_t direction, int32_t fight)
{
    if (frame < 12) return direction + fight;
    return direction + ((frame - 12) / 2) * 8 + fight;
}

static void soldier_image(const PharaohEnemySoldierLive *c, PharaohWalkerQueryRecord *w,
    int32_t direction, SoldierImages images, int volley)
{
    if (w->action_state == WalkerActionFighting)
        w->image_id = fight_image(w->combat_delay, direction, images.fight);
    else if (volley && w->action_state == EnemyActionRegrouping)
        w->image_id = direction + c->missile_offsets[w->combat_delay >> 1] * 8 + images.fight;
    else if (w->action_state == WalkerActionDying)
        w->image_id = images.death + c->corpse_offsets[w->wait_ticks / 2];
    else if (w->direction == SoldierFightFacing)
        w->image_id = images.fight + (w->animation_frame >> 1) * 8 + direction;
    else
        w->image_id = images.walk + w->animation_frame * 8 + direction;
}

static void soldier_cart(const PharaohEnemySoldierLive *c, PharaohWalkerQueryRecord *w,
    int32_t direction)
{
    w->cart_image_id = c->image_groups[CartGroup][0] + w->animation_frame * 8 + direction;
    w->cart_offset_x = cart_offsets[direction][0];
    w->cart_offset_y = cart_offsets[direction][1];
}

void pharaoh_walker_enemy_archer_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 1);
    int32_t direction, formation;
    if (w == NULL) return;
    formation = w->formation_id_60;
    w = soldier_tick(c);
    direction = publish_direction(c, volley_facing(c, w, formation));
    soldier_image(c, w, direction, enemy_images(c, 100, 253), 1);
}

void pharaoh_walker_enemy_infantry_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 1);
    int32_t direction;
    if (w == NULL) return;
    w = soldier_tick(c);
    direction = publish_direction(c, soldier_facing(w));
    soldier_image(c, w, direction, enemy_images(c, 103, 257), 0);
}

void pharaoh_walker_enemy_chariot_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 1);
    int32_t direction;
    if (w == NULL) return;
    w = soldier_tick(c);
    direction = publish_direction(c, soldier_facing(w));
    soldier_image(c, w, direction, enemy_images(c, 106, 266), 0);
    soldier_cart(c, w, direction);
}

void pharaoh_walker_kingdom_infantry_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 2);
    int32_t direction;
    if (w == NULL) return;
    w = soldier_tick(c);
    if (w->action_state == WalkerActionFighting) {
        c->play_sound(c->user_data, *c->current_walker, 12, 2);
        w = &c->walkers[*c->current_walker];
        direction = (int8_t)w->reserved_013;
    } else {
        direction = soldier_facing(w);
    }
    direction = publish_direction(c, direction);
    soldier_image(c, w, direction, kingdom_images(c, 653), 0);
}

void pharaoh_walker_kingdom_archer_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 2);
    int32_t direction, id;
    if (w == NULL) return;
    w = soldier_tick(c);
    id = *c->current_walker;
    direction = publish_direction(c, soldier_facing(w));
    if (w->action_state == WalkerActionFighting) {
        c->play_sound(c->user_data, id, 11, 2);
        w = &c->walkers[*c->current_walker];
        w->image_id = fight_image(w->combat_delay, *c->image_direction, c->image_groups[651][0]);
        return;
    }
    soldier_image(c, w, direction, kingdom_images(c, 649), 0);
}

void pharaoh_walker_kingdom_chariot_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 2);
    int32_t direction, id;
    if (w == NULL) return;
    w = soldier_tick(c);
    id = *c->current_walker;
    direction = publish_direction(c, soldier_facing(w));
    if (w->action_state == WalkerActionFighting) {
        c->play_sound(c->user_data, id, 13, 2);
        w = &c->walkers[*c->current_walker];
        direction = *c->image_direction;
        w->image_id = fight_image(w->combat_delay, direction, c->image_groups[658][0]);
    } else {
        soldier_image(c, w, direction, kingdom_images(c, 656), 0);
    }
    soldier_cart(c, w, direction);
}

/* Types 46-53 draw from one sheet: walking first, then fighting and corpses. */
static void sheet_archer_image(const PharaohEnemySoldierLive *c, PharaohWalkerQueryRecord *w,
    int32_t direction, int32_t sheet)
{
    if (w->direction == SoldierFightFacing)
        w->image_id = direction + w->animation_frame * 8 + sheet;
    else if (w->action_state == WalkerActionFighting)
        w->image_id = direction + sheet;
    else if (w->action_state == EnemyActionRegrouping)
        w->image_id = direction + c->missile_offsets[w->combat_delay >> 1] * 8 + SheetFightImages + sheet;
    else if (w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + sheet + SheetCorpseImages;
    else
        w->image_id = direction + w->animation_frame * 8 + sheet;
}

static void sheet_archer_action(const PharaohEnemySoldierLive *c, PharaohWalkerQueryRecord *w)
{
    int32_t direction, formation;
    formation = w->formation_id_60;
    w = soldier_tick(c);
    direction = publish_direction(c, volley_facing(c, w, formation));
    sheet_archer_image(c, w, direction, c->image_groups[257][0]);
}

void pharaoh_walker_enemy46_action_live(const PharaohEnemySoldierLive *c)
{
    sheet_archer_action(c, soldier_advance(c, 1));
}

void pharaoh_walker_enemy47_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w;
    int32_t direction, sheet;
    (void)soldier_advance(c, 1);
    w = soldier_tick(c);
    direction = publish_direction(c, soldier_facing(w));
    sheet = c->image_groups[257][0];
    if (w->direction != SoldierFightFacing && w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + sheet + ShortSheetCorpseImages;
    else
        w->image_id = direction + w->animation_frame * 8 + sheet;
}

void pharaoh_walker_enemy48_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w;
    int32_t direction, sheet;
    (void)soldier_advance(c, 3);
    w = soldier_tick(c);
    direction = publish_direction(c, soldier_facing(w));
    sheet = c->image_groups[266][0];
    if (w->direction == SoldierFightFacing || w->action_state == WalkerActionFighting)
        w->image_id = direction + (w->animation_frame >> 1) * 8 + SheetFightImages + sheet;
    else if (w->action_state == WalkerActionDying)
        w->image_id = c->corpse_offsets[w->wait_ticks / 2] + sheet + SheetCorpseImages;
    else
        w->image_id = direction + w->animation_frame * 8 + sheet;
}

/* Types 49, 50, 51 and 53 only publish their facing; their image stays. */
static void facing_only(const PharaohEnemySoldierLive *c, uint8_t route_mode)
{
    (void)soldier_advance(c, route_mode);
    (void)publish_direction(c, soldier_facing(soldier_tick(c)));
}

void pharaoh_walker_enemy49_action_live(const PharaohEnemySoldierLive *c) { facing_only(c, 2); }

void pharaoh_walker_enemy50_action_live(const PharaohEnemySoldierLive *c) { facing_only(c, 1); }

void pharaoh_walker_enemy51_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_advance(c, 2);
    const int32_t formation = w->formation_id_60;
    w = soldier_tick(c);
    (void)publish_direction(c, volley_facing(c, w, formation));
}

void pharaoh_walker_enemy52_action_live(const PharaohEnemySoldierLive *c)
{
    PharaohWalkerQueryRecord *w = soldier_prepare(c, 3);
    if (w != NULL) sheet_archer_action(c, w);
}

void pharaoh_walker_enemy53_action_live(const PharaohEnemySoldierLive *c)
{
    if (soldier_prepare(c, 1) == NULL) return;
    (void)publish_direction(c, soldier_facing(soldier_tick(c)));
}
