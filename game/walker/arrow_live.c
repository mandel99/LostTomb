#include "pharaoh/walker/arrow_live.h"

enum { ArrowMaxTicks = 120, WalkerDead = 2, WalkerCorpse = 4, MaxDefense = 20,
    ArrowGroup = 270 /* 0x00F56424 */ };

typedef struct ArrowKind {
    int32_t hit_sound;
    int32_t miss_sound;      /* 0: a miss is silent */
    int32_t image_offset;
    int32_t enemy;           /* hits player walkers and tells their formation who shot */
} ArrowKind;

static const ArrowKind PlayerArrow = {15, 14, 32, 0};
static const ArrowKind EnemyArrow = {11, 0, 16, 1};

static const int32_t *type_stats(const PharaohArrowLive *c, int32_t type)
{
    return &c->walker_type_stats[type * 14];
}

static void arrow_hit(const PharaohArrowLive *c, const ArrowKind *k, int32_t target)
{
    PharaohWalkerQueryRecord *t = &c->walkers[target];
    const int32_t formation = t->formation_id_60;
    PharaohNativeLegionRecord *f = &c->formations[formation];
    const int32_t bonus = t->owner == (uint32_t)*c->current_player ? (f->strength + 10) / 20 : 0;
    const int32_t max_damage = type_stats(c, t->type)[0];
    const int32_t attack = type_stats(c, c->walkers[*c->current_walker].type)[4];
    int32_t defense = type_stats(c, t->type)[3] + bonus, damage = 0, total;

    if (defense >= MaxDefense) defense = MaxDefense;
    if (f->layout_active_05a && f->strength_class >= 11) {
        if (f->strength_class <= 12) {
            if (!c->facing_away(c->user_data, (int8_t)t->reserved_013, f->direction)) defense -= 4;
            else if (f->movement_mode >= 3 && f->movement_mode <= 4) defense += 4;
            else if (f->movement_mode == 6) defense -= 2;
        } else if (f->strength_class == 13) {
            if (!c->facing_away(c->user_data, (int8_t)t->reserved_013, f->direction)) defense -= 4;
            else if (f->movement_mode == 6) defense -= 2;
        }
    }
    if (defense < 0) defense = 0;
    if (defense > MaxDefense) defense = MaxDefense;
    if (attack) {
        damage = (30 - defense) / 20 * attack;
        if (damage < 0) damage = 0;
    }
    total = t->damage + damage;
    if (total > max_damage) {
        t->damage = (uint8_t)(max_damage + 1);
        t->action_state = WalkerCorpse;
        t->wait_ticks = 0;
        c->die(c->user_data, target);
        c->contact_loss(c->user_data, formation);
    } else {
        t->damage = (uint8_t)total;
    }
    if (k->enemy) {
        PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
        w->state = WalkerDead;
        if (formation) {
            f->missile_attack_timeout = 6;
            f->missile_attack_formation_id = c->walkers[w->owner_walker_id].formation_id_60;
        }
    }
    c->play_sound(c->user_data, k->hit_sound);
}

static void arrow_action(const PharaohArrowLive *c, const ArrowKind *k)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    int32_t hit, target, direction;

    w->use_cross_country = 1;
    if ((int8_t)++w->progress_on_tile > ArrowMaxTicks) w->state = WalkerDead;
    hit = c->move_cross_country(c->user_data, id, 4);
    target = k->enemy ? c->find_player_walker(c->user_data, *c->current_walker)
                      : c->find_invader(c->user_data, *c->current_walker);
    if (target) {
        arrow_hit(c, k, target);
        c->walkers[*c->current_walker].state = WalkerDead;
    } else if (hit) {
        c->walkers[*c->current_walker].state = WalkerDead;
        if (k->miss_sound) c->play_sound(c->user_data, k->miss_sound);
    }
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation * 2;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 16;
        *c->image_direction = direction;
    }
    w->image_id = c->image_groups[ArrowGroup][0] + direction + k->image_offset;
}

void pharaoh_walker_arrow_action_live(const PharaohArrowLive *c)
{
    arrow_action(c, &PlayerArrow);
}

void pharaoh_walker_enemy_arrow_action_live(const PharaohArrowLive *c)
{
    arrow_action(c, &EnemyArrow);
}
