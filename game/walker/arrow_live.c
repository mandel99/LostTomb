#include "pharaoh/walker/arrow_live.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/military/formation_ids.h"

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

static const PharaohWalkerTypeProperties *type_stats(const PharaohArrowLive *c, int32_t type)
{
    return pharaoh_walker_type_stats_row(c->walker_type_stats, type);
}

static void arrow_hit(const PharaohArrowLive *c, const ArrowKind *k, int32_t target)
{
    PharaohWalkerQueryRecord *t = &c->walkers[target];
    const int32_t formation = t->formation_id_60;
    PharaohNativeLegionRecord *f = &c->formations[formation];
    const int32_t bonus = t->owner == (uint32_t)*c->current_player ? (f->strength + 10) / 20 : 0;
    const int32_t max_damage = type_stats(c, t->type)->maximum_damage;
    const int32_t attack = type_stats(c, c->walkers[*c->current_walker].type)->missile_attack;
    int32_t defense = type_stats(c, t->type)->missile_defense + bonus, damage = 0, total;

    if (defense >= MaxDefense) defense = MaxDefense;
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

enum { TypeWarship = 78, TypeJavelinShip = 62, TypeEnemyJavelin = 42, TypeAnimal23 = 23,
    JavelinSound = 0x18, MaxStrength = 100,
    JavelinGroup = 39, JavelinShadowGroup = 40,           /* 0x00F55CEC, 0x00F55CF4 */
    EnemyJavelinGroup = 621, EnemyJavelinShadowGroup = 620 /* 0x00F56F1C, 0x00F56F14 */ };

static int32_t has_hit_points(int32_t type)
{
    return type == WalkerTypeEnemyWarship || type == WalkerTypeEnemyTransport || type == WalkerTypeEgyptianWarship || type == WalkerTypeEgyptianTransport;
}

static void javelin_hit(const PharaohJavelinLive *c, int32_t target,
    const PharaohWalkerQueryRecord *shooter, int32_t shooter_formation)
{
    PharaohWalkerQueryRecord *t = &c->walkers[target];
    const int32_t target_formation = t->formation_id_60;
    const int32_t type = t->type;
    const int32_t attacker = shooter->type == TypeJavelinShip ? TypeJavelinShip
        : shooter->type == TypeWarship ? TypeWarship : c->formations[shooter_formation].strength_class;
    const int32_t max_damage = has_hit_points(type) ? t->maximum_hit_points : pharaoh_walker_type_stats_row(c->walker_type_stats, type)->maximum_damage;
    const int32_t attack = pharaoh_walker_type_stats_row(c->walker_type_stats, attacker)->missile_attack;
    int32_t defense = pharaoh_walker_type_stats_row(c->walker_type_stats, type)->missile_defense, damage = 0;

    if (defense >= MaxDefense) defense = MaxDefense;
    if (attack > 0) {
        damage = (MaxDefense - defense) * attack / 20;
        if (damage < 0) damage = 0;
    }
    if (has_hit_points(type)) {
        const int32_t left = t->hit_points - damage;
        if (left > 0) {
            t->hit_points = left;
        } else {
            t->hit_points = 0;
            t->action_state = WalkerCorpse;
            t->wait_ticks = 0;
            c->die(c->user_data, target);
            c->contact_loss(c->user_data, target_formation);
        }
    } else {
        const int32_t total = t->damage + damage;
        if (total > max_damage) {
            t->damage = (uint8_t)(max_damage + 1);
            t->action_state = WalkerCorpse;
            t->wait_ticks = 0;
            c->die(c->user_data, target);
            c->contact_loss(c->user_data, target_formation);
            if (!c->is_dangerous_animal(c->user_data, t->type) && !c->is_herd_animal(c->user_data, t->type) &&
                t->type != TypeAnimal23 && shooter->owner == (uint32_t)*c->current_player) {
                PharaohNativeLegionRecord *f = &c->formations[shooter_formation];
                const int32_t strength = f->strength + 1;
                f->strength = (int16_t)(strength >= MaxStrength ? MaxStrength : strength);
            }
        } else {
            t->damage = (uint8_t)total;
        }
    }
    if (target_formation) {
        c->formations[target_formation].missile_attack_timeout = 6;
        c->formations[target_formation].missile_attack_formation_id = (int16_t)shooter_formation;
    }
    c->play_sound(c->user_data, JavelinSound);
}

void pharaoh_walker_javelin_action_live(const PharaohJavelinLive *c)
{
    const int32_t id = *c->current_walker;
    PharaohWalkerQueryRecord *w = &c->walkers[id];
    const PharaohWalkerQueryRecord *shooter;
    int32_t hit, target, shooter_formation, direction;

    w->use_cross_country = 1;
    if ((int8_t)++w->progress_on_tile > ArrowMaxTicks) w->state = WalkerDead;
    hit = c->move_cross_country(c->user_data, id, 4);
    target = c->find_invader(c->user_data, *c->current_walker);
    w = &c->walkers[*c->current_walker];
    shooter = &c->walkers[w->owner_walker_id];
    shooter_formation = shooter->formation_id_60;
    if (target) {
        if (!(shooter->type == TypeWarship && shooter->state == WalkerDead))
            javelin_hit(c, target, shooter, shooter_formation);
        w = &c->walkers[*c->current_walker];
        w->state = WalkerDead;
    } else if (hit) {
        w->state = WalkerDead;
    }
    direction = (int8_t)w->direction - *c->orientation * 4;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 32;
        *c->image_direction = direction;
    }
    if (shooter->type == TypeEnemyJavelin || shooter->type == TypeJavelinShip) {
        w->image_id = c->image_groups[EnemyJavelinGroup][0] + direction;
        w->cart_image_id = c->image_groups[EnemyJavelinShadowGroup][0] + direction;
    } else {
        w->image_id = c->image_groups[JavelinGroup][0] + direction;
        w->cart_image_id = c->image_groups[JavelinShadowGroup][0] + direction;
    }
}

enum { BuildingInUse = 1, BallistaIdle = 8, BallistaFiring = 9, JavelinKind = 60,
    BallistaSound = 13, BallistaGroup = 594, BallistaFiringGroup = 596 /* 0x00F56E44, 0x00F56E54 */ };

void pharaoh_walker_ballista_action_live(const PharaohBallistaLive *c)
{
    PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    const PharaohBuildingTypeRecord *b = &c->buildings[w->building_id];
    const PharaohWalkerTypeProperties *stats;
    int32_t firing = 0, direction;

    w->terrain_usage = 4;
    w->use_cross_country = 0;
    w->is_ghost = 1;
    w->high_layer_077 = 10;
    w->current_height = 45;
    if (b->state != BuildingInUse || b->walker_id4 != *c->current_walker) w->state = WalkerDead;
    if (b->num_workers <= 0) w->state = WalkerDead;
    if (b->walker_id <= 0) w->state = WalkerDead;
    c->detach_from_tile(c->user_data, *c->current_walker);
    w = &c->walkers[*c->current_walker];
    switch (*c->orientation) {
    case 0: w->x = b->x; w->y = b->y; break;
    case 2: w->x = (int16_t)(b->x + 1); w->y = b->y; break;
    case 4: w->x = (int16_t)(b->x + 1); w->y = (int16_t)(b->y + 1); break;
    case 6: w->x = b->x; w->y = (int16_t)(b->y + 1); break;
    default: break;
    }
    w->grid_offset = *c->grid_origin + w->x + w->y * 228;
    c->attach_to_tile(c->user_data, *c->current_walker);
    w = &c->walkers[*c->current_walker];
    stats = pharaoh_walker_type_stats_row(c->walker_type_stats, w->type);
    if (w->action_state == WalkerCorpse) {
        w->state = WalkerDead;
    } else if (w->action_state == BallistaIdle) {
        if (++w->wait_ticks > 20) {
            w->wait_ticks = 0;
            if (c->find_target(c->user_data, *c->current_walker, stats->missile_range)) {
                w = &c->walkers[*c->current_walker];
                w->action_state = BallistaFiring;
                w->reserved_06b = (uint8_t)stats->missile_delay;
            }
        }
    } else if (w->action_state == BallistaFiring) {
        if (++w->reserved_06b > stats->missile_delay) {
            firing = 1;
            if (c->find_target(c->user_data, *c->current_walker, stats->missile_range)) {
                w = &c->walkers[*c->current_walker];
                ++w->wait_ticks;
                w->direction = (uint8_t)c->target_direction(c->user_data, w->x, w->y,
                    *c->result_x, *c->result_y);
                if (w->wait_ticks == 10) {
                    c->create_projectile(c->user_data, *c->current_walker, w->x, w->y,
                        *c->result_x, *c->result_y, JavelinKind);
                    c->play_sound(c->user_data, BallistaSound);
                } else if (w->wait_ticks >= 24) {
                    w->wait_ticks = 0;
                    w->reserved_06b = 0;
                }
            } else {
                c->walkers[*c->current_walker].action_state = BallistaIdle;
            }
        }
    } else {
        w->action_state = BallistaIdle;
    }
    w = &c->walkers[*c->current_walker];
    direction = (int8_t)w->direction - *c->orientation;
    *c->image_direction = direction;
    if (direction < 0) {
        direction += 8;
        *c->image_direction = direction;
    }
    if (w->action_state == BallistaFiring && firing)
        w->image_id = c->image_groups[BallistaFiringGroup][0] + w->wait_ticks / 2 * 8 + direction;
    else
        w->image_id = c->image_groups[BallistaGroup][0] + direction;
}
