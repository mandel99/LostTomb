#include "pharaoh/walker/spear_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/military/formation_ids.h"
#include <stddef.h>
_Static_assert(offsetof(PharaohNativeLegionRecord,layout_active_05a)==0x5a && offsetof(PharaohNativeLegionRecord,strength)==0x7a &&
    offsetof(PharaohNativeLegionRecord,missile_attack_timeout)==0x5e && offsetof(PharaohNativeLegionRecord,enemy_type)==0x6a &&
    offsetof(PharaohWalkerQueryRecord,progress_on_tile)==0x39 && offsetof(PharaohWalkerQueryRecord,maximum_hit_points)==0x12c &&
    offsetof(PharaohWalkerQueryRecord,damage)==0x1d && offsetof(PharaohWalkerQueryRecord,owner)==0x0f &&
    offsetof(PharaohNativeLegionRecord,direction)==0x6b && offsetof(PharaohNativeLegionRecord,movement_mode)==0x2a &&
    offsetof(PharaohNativeLegionRecord,strength_class)==4,"spear fields");

enum { SpearMaxTicks = 120, WalkerStateDead = 2, WalkerCorpse = 4, MaxDefense = 20,
    TypeEnemyShip = 0x2b, TypeBoatA = 0x4d, TypeBoatB = 0x4e, TypeBoatC = 0x19, EnemyTypeFour = 4 };

static int32_t spear_is_boat(int32_t type) { return type == TypeBoatB || type == TypeBoatA || type == TypeBoatC; }
static const PharaohWalkerTypeProperties *type_stats(const PharaohSpearLive *c, int32_t type)
{
    return pharaoh_walker_type_stats_row(c->walker_type_stats, type);
}

static void spear_hit(const PharaohSpearLive *c, PharaohWalkerQueryRecord *w, int32_t target, int32_t shooter, int32_t shooter_formation)
{
    PharaohWalkerQueryRecord *t = &c->walkers[target];
    int32_t target_formation = t->formation_id_60, type = t->type, bonus = 0, max_damage = 0, defense, attacker, attack, damage;
    int32_t from_stats = 1; /* the native slot is always written before use */
    PharaohNativeLegionRecord *f;
    if (t->owner == (uint32_t)*c->current_player) {
        if (type >= 11 && type <= 13) {
            bonus = (c->formations[target_formation].strength + 10) / 20;
        } else if (type == WalkerTypeWarship) {
            max_damage = t->maximum_hit_points;
            if (t->action_state == WarshipActionHoldingPosition) bonus = 2;
            from_stats = 0;
        } else if (type == WalkerTypeTransport) {
            max_damage = t->maximum_hit_points;
            from_stats = 0;
        }
    }
    if (from_stats) max_damage = type_stats(c, type)->maximum_damage;
    defense = bonus + type_stats(c, type)->missile_defense;
    if (defense >= MaxDefense) defense = MaxDefense;
    if (spear_is_boat(t->type)) {
        if (c->walkers[shooter].state == WalkerStateDead) return;
        attacker = c->walkers[shooter].type;
    } else {
        attacker = w->type;
    }
    attack = type_stats(c, attacker)->missile_attack;
    f = &c->formations[target_formation];
    if (f->layout_active_05a && f->strength_class >= 11) {
        if (f->strength_class <= 12) {
            if (!c->facing_away(c->user_data, (int8_t)t->reserved_013, f->direction)) defense -= 4;
            else if (f->movement_mode >= FormationLayoutLooseLine && f->movement_mode <= FormationLayoutLooseLineTurned) defense += 4;
            else if (f->movement_mode == FormationLayoutMopUp) defense -= 2;
        } else if (f->strength_class == WalkerTypeCharioteer) {
            if (!c->facing_away(c->user_data, (int8_t)t->reserved_013, f->direction)) defense -= 4;
            else if (f->movement_mode == FormationLayoutMopUp) defense -= 2;
        }
    }
    if (defense < 0) defense = 0;
    if (defense > MaxDefense) defense = MaxDefense;
    damage = 0;
    if (attack) {
        damage = (30 - defense) / 20 * attack;
        if (damage < 0) damage = 0;
    }
    if (spear_is_boat(t->type)) {
        int32_t left = t->hit_points - damage;
        if (left > 0) {
            t->hit_points = left;
        } else {
            t->hit_points = 0;
            t->action_state = WalkerCorpse;
            t->wait_ticks = 0;
            c->die(c->user_data, target);
        }
    } else {
        int32_t total = t->damage + damage;
        if (total > max_damage) {
            t->damage = (uint8_t)(max_damage + 1);
            t->action_state = WalkerCorpse;
            t->wait_ticks = 0;
            c->die(c->user_data, target);
            c->killed(c->user_data, target);
        } else {
            t->damage = (uint8_t)total;
        }
        f->missile_attack_timeout = 6;
        f->missile_attack_formation_id = (int16_t)shooter_formation;
    }
    c->play_sound(c->user_data, 0x18);
}

void pharaoh_walker_spear_action_live(const PharaohSpearLive *c)
{
    int32_t id = *c->current_walker, hit, target, shooter, shooter_formation, direction;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    w->use_cross_country = 1;
    if (++w->progress_on_tile > SpearMaxTicks) w->state = WalkerStateDead;
    hit = c->move_cross_country(c->user_data, id, 4);
    target = c->hit_target(c->user_data, *c->current_walker);
    w = &c->walkers[*c->current_walker];
    shooter = w->owner_walker_id;
    shooter_formation = c->walkers[shooter].formation_id_60;
    if (target) {
        spear_hit(c, w, target, shooter, shooter_formation);
        w = &c->walkers[*c->current_walker];
        w->state = WalkerStateDead;
    } else if (hit) {
        w->state = WalkerStateDead;
    }
    direction = (int8_t)w->direction - *c->orientation * 4;
    *c->image_direction = direction;
    if (direction < 0) { direction += 32; *c->image_direction = direction; }
    if (w->type == TypeEnemyShip && c->formations[shooter_formation].enemy_type == EnemyTypeFour) {
        w->image_id = *c->enemy_spear_image + direction;
        w->cart_image_id = *c->enemy_spear_shadow + direction;
    } else {
        w->image_id = *c->spear_image + direction;
        w->cart_image_id = *c->spear_shadow + direction;
    }
}
