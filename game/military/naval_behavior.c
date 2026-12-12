#include "pharaoh/military/naval_behavior.h"
#include "pharaoh/scenario/player_record.h"

enum {
    /* Walker direction results of a move. */
    ShipDirectionCount = 8, ShipDirectionArrived = 8, ShipDirectionReroute = 9, ShipDirectionLost = 10,
    /* Action states shared by the ship families. */
    ShipActionSinking = 4,
    TransportActionWaiting = 8, TransportActionMoving = 9, TransportActionEvading = 10,
    TransportActionIdle = 12, TransportActionLanding = 13, TransportActionLeaving = 17,
    WarshipActionWaiting = 8, WarshipActionRamming = 9, WarshipActionAttacking = 10,
    WarshipActionMoving = 11, WarshipActionEvading = 12, WarshipActionPatrolling = 17,
    WarshipActionLeaving = 18,
    /* Player warships. */
    PlayerWarshipActionAttacking = 10, PlayerWarshipActionGoingToDock = 13,
    PlayerWarshipActionDocked = 20, PlayerWarshipActionPatrolling = 23,
    /* Secondary actions (walker +0x15C). */
    ShipModeTransportSailing = 9, ShipModeFollowing = 9, ShipModeWarshipSailing = 11,
    ShipModeWaiting = 16, ShipModePatrol = 22,
    InvaderActionMarching = 9,
    WalkerStateAlive = 1,
    ShipMoveModeAnchored = 2,
    RamCooldownTicks = 15, DockedRamReduction = 20,
    EvadeTicks = 75, EvadeRange = 18, DamagedPercent = 15,
    TransportEvadeWait = 100, LandingBlockedWait = 50,
    PatrolBaseTicks = 75, PatrolRandomTicks = 30,
    TargetRecheckTicks = 10, MissileFiredWrap = 100, WarshipMissileKind = 60,
    AnimationFrames = 12, SinkingFrames = 0x21, SinkingImageLast = 0x16,
    MonthsPerYear = 12, WarshipStayMonths = 4,
    InvasionSequenceMaximum = 32000,
    InvasionNationEgyptian = 12, InvasionNationBedouin = 13,
    FormationLayoutMob = 8, FormationLayoutDoubleLine = 10,
    InvasionFormationSoldiers = 16, InvasionSoldierWaitSlots = 20, InvasionSoldierWaitStep = 10,
    TerrainTreeRockElevation = 0x203, TerrainWater = 0x04, TerrainRoad = 0x40,
    TerrainBuildingCanalWallGatehouse = 0xC108
};

/* Invader walker types by formation group (0x004AD4C0). */
static const uint8_t foreign_invader_types[3] = { 44, 43, 45 };
static const uint8_t egyptian_invader_types[3] = { 54, 55, 56 };
enum { BedouinInvaderType = 99 };

/* Probe steps of the three escape lines away from each threat direction
   (dx0, dy0, dx1, dy1, dx2, dy2), shared by the three evade states. */
static const int8_t escape_steps[ShipDirectionCount][6] = {
    { 0, -10, 10, -10, -10, -10 }, { 0, -10, 10, -10, 10, 0 },
    { 10, -10, 10, 0, 10, 10 }, { 10, 0, 10, 10, 0, 10 },
    { 10, 10, 0, 10, -10, 10 }, { 0, 10, -10, 0, -10, 10 },
    { -10, 0, -10, 10, -10, -10 }, { -10, 0, -10, -10, 0, -10 }
};

static int32_t clamp_direction(int32_t direction)
{
    if (direction >= 7) return 7;
    return direction < 0 ? 0 : direction;
}

static int32_t step_ram_cooldown(int32_t cooldown)
{
    cooldown -= 1;
    if (cooldown < 0) return 0;
    return cooldown >= RamCooldownTicks ? RamCooldownTicks : cooldown;
}

static int32_t facing(const PharaohNavalWalker *w)
{
    return w->direction >= ShipDirectionCount ? w->previous_direction : w->direction;
}

/* Shared ram of 0x004A6160 and 0x004AE2C0. */
static void ram_target(const PharaohNavalContext *c, int32_t id, int32_t target, int32_t reduction)
{
    PharaohNavalWalker *s = &c->walkers[id], *t = &c->walkers[target];
    const int32_t divisor = c->ram_divisors[facing(t) * 8 + s->direction];
    int32_t damage = s->straight_run_tiles >= c->properties[s->type].fast_run_tile_limit ?
        s->ram_damage_long_run : s->ram_damage_short_run;
    int32_t turn, ship_direction, target_direction;
    damage = (damage - reduction) / divisor;
    c->play_ram_sound(c->user_data, divisor);
    t->hit_points -= damage;
    c->remove_route(c->user_data, id);
    turn = (*c->random_value & 2) - 1;
    ship_direction = clamp_direction(s->direction + turn);
    target_direction = clamp_direction(t->direction - turn);
    s->direction = (int8_t)ship_direction;
    t->direction = (int8_t)target_direction;
    s->ram_cooldown = RamCooldownTicks;
    s->action_state = WarshipActionAttacking;
    s->target_id = 0;
    c->spawn_dust(c->user_data, t->x, t->y, 0, 0);
}

static int32_t invasion_formations(int32_t count, int32_t sizes[4])
{
    if (count <= 0) return 0;
    if (count <= InvasionFormationSoldiers) { sizes[0] = count; return 1; }
    if (count <= 2 * InvasionFormationSoldiers) { sizes[1] = count / 2; sizes[0] = count - sizes[1]; return 2; }
    sizes[1] = sizes[2] = count / 3; sizes[0] = count - 2 * sizes[1]; return 3;
}

/* Complete C translation of Pharaoh.exe 0x004AD4C0. */
__declspec(noinline) void pharaoh_enemy_transport_unload(const PharaohNavalContext *c,
    int32_t walker_id, int32_t x, int32_t y)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    const int32_t nation = s->invasion_nation, soldiers = s->invasion_soldiers;
    const int32_t param = s->invasion_formation_param, event_id = s->invasion_event_id;
    int32_t types[3], percent[3], counts[3], formations[3], sizes[3][4] = { { 0 } };
    int32_t layout = FormationLayoutDoubleLine, created = 0;
    int16_t sequence = (int16_t)(*c->invasion_sequence + 1);
    *c->invasion_sequence = sequence > InvasionSequenceMaximum ? 1 : sequence;
    for (int32_t group = 0; group < 3; ++group) {
        types[group] = nation == InvasionNationEgyptian ? egyptian_invader_types[group] :
            nation == InvasionNationBedouin ? BedouinInvaderType : foreign_invader_types[group];
        percent[group] = nation == InvasionNationBedouin && group > 0 ? 0 :
            c->properties[types[group]].invasion_percentage;
    }
    if (nation == InvasionNationBedouin) layout = FormationLayoutMob;
    (void)c->adjust_by_percentage(c->user_data, soldiers, percent[0]);
    counts[1] = c->adjust_by_percentage(c->user_data, soldiers, percent[1]);
    counts[2] = c->adjust_by_percentage(c->user_data, soldiers, percent[2]);
    counts[0] = soldiers - counts[2] - counts[1];
    for (int32_t group = 0; group < 3; ++group)
        formations[group] = invasion_formations(counts[group], sizes[group]);
    for (int32_t group = 0; group < 3; ++group) {
        for (int32_t k = 0; k < formations[group]; ++k) {
            const int32_t formation_id = c->allocate_formation(c->user_data, types[group], layout, 0, x, y);
            PharaohNavalFormation *f;
            int32_t soldier = 0;
            if (formation_id <= 0)
                continue;
            f = &c->formations[formation_id];
            f->invasion_param = (int16_t)param;
            f->orientation = 0;
            f->invasion_nation = (uint8_t)nation;
            f->invasion_event_id = (int16_t)event_id;
            f->invasion_sequence = *c->invasion_sequence;
            for (; soldier < sizes[group][k]; ++soldier) {
                const int32_t id = c->create_walker(c->user_data, 0, types[group], x, y, 0);
                PharaohNavalWalker *w = &c->walkers[id];
                w->invader_flag_00d = 0;
                w->action_state = InvaderActionMarching;
                w->wait_ticks = (int16_t)((soldier + created * InvasionSoldierWaitSlots + 1) * InvasionSoldierWaitStep);
                w->formation_id = (int16_t)formation_id;
                c->name_walker(c->user_data, id);
                w->is_ghost = 1;
            }
            ++created;
            s->wait_ticks = (int16_t)((soldier + created * InvasionSoldierWaitSlots + 1) * InvasionSoldierWaitStep);
        }
    }
    s->troops_on_board = 0;
    s->action_state = TransportActionWaiting;
}

/* Complete C translation of Pharaoh.exe 0x004ADB40. */
__declspec(noinline) void pharaoh_enemy_transport_go_to_landing(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    c->move_ticks(c->user_data, walker_id, c->properties[s->type].speed);
    if (s->direction == ShipDirectionArrived) {
        int32_t x = s->landing_x, y = s->landing_y, grid;
        uint32_t terrain;
        *moving = 0;
        c->nearest_free_land(c->user_data, &x, &y);
        grid = *c->grid_origin + y * PharaohShipGridStride + x;
        terrain = c->terrain[grid];
        if (terrain & TerrainTreeRockElevation) {
            s->wait_ticks = LandingBlockedWait; s->troops_on_board = 0; s->action_state = TransportActionWaiting;
        }
        if (terrain & TerrainWater) {
            if (!(terrain & TerrainRoad)) {
                s->wait_ticks = LandingBlockedWait; s->troops_on_board = 0; s->action_state = TransportActionWaiting;
            }
        } else if (terrain & TerrainBuildingCanalWallGatehouse) {
            c->collapse_cell(c->user_data, x, y, grid);
        }
        pharaoh_enemy_transport_unload(c, walker_id, x, y);
        c->invasion_warning(c->user_data, s->invasion_event_id, s->grid_offset);
    } else if (s->direction == ShipDirectionReroute) {
        c->remove_route(c->user_data, walker_id);
    } else if (s->direction == ShipDirectionLost) {
        s->action_state = ShipActionSinking;
    }
}

/* Complete C translation of Pharaoh.exe 0x004ADC80. */
__declspec(noinline) void pharaoh_enemy_transport_go_away(const PharaohNavalContext *c, int32_t walker_id)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    c->move_ticks(c->user_data, walker_id, c->properties[s->type].speed);
    if (s->direction == ShipDirectionReroute) {
        c->remove_route(c->user_data, walker_id);
        return;
    }
    if (s->direction == ShipDirectionLost) {
        s->action_state = ShipActionSinking;
        return;
    }
    if (s->direction != ShipDirectionArrived)
        return;
    if (s->x == c->river_entry[0] && s->y == c->river_entry[1]) {
        s->destination_x = c->river_exit[0];
        s->destination_y = c->river_exit[1];
        s->action_state = TransportActionLeaving;
        c->remove_route(c->user_data, walker_id);
    } else if (s->x == c->river_exit[0] && s->y == c->river_exit[1]) {
        if (!s->troops_on_board) {
            s->action_state = ShipActionSinking;
            return;
        }
        c->remove_route(c->user_data, walker_id);
        s->action_state = TransportActionWaiting;
    } else {
        s->destination_x = c->river_entry[0];
        s->destination_y = c->river_entry[1];
        s->action_state = TransportActionLeaving;
        c->remove_route(c->user_data, walker_id);
    }
}

/* Escape from the closest ship: shared tail of the three evade states. */
static int32_t escape(const PharaohNavalContext *c, int32_t walker_id, int32_t any)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    const int32_t enemy = c->find_closest_ship(c->user_data, walker_id, EvadeRange, any);
    const PharaohNavalWalker *e;
    const int8_t *step;
    int32_t x = 0, y = 0, direction;
    if (enemy == 0)
        return 0;
    e = &c->walkers[enemy];
    direction = c->general_direction(c->user_data, e->x, e->y, s->x, s->y);
    step = escape_steps[direction > 6 ? 7 : direction];
    c->pick_escape(c->user_data, &x, &y, step[0], step[1], step[2], step[3], step[4], step[5], walker_id);
    s->destination_x = (int16_t)x;
    s->destination_y = (int16_t)y;
    c->remove_route(c->user_data, walker_id);
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004ADD90. */
__declspec(noinline) void pharaoh_enemy_transport_evade(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    if (s->secondary_action == ShipModeTransportSailing) {
        c->transport_move(c->user_data, walker_id, moving);
        if (s->direction == ShipDirectionArrived) {
            s->secondary_action = ShipModeWaiting;
            *moving = 0;
        }
        return;
    }
    if (s->secondary_action != ShipModeWaiting)
        return;
    *moving = 0;
    if (++s->wait_ticks < EvadeTicks)
        return;
    s->wait_ticks = 0;
    if (escape(c, walker_id, 1))
        s->secondary_action = ShipModeTransportSailing;
}

/* Image of a ship after its action (tail of the four action dispatchers). */
static void set_ship_image(const PharaohNavalContext *c, int32_t moving, int32_t store_direction,
    int32_t check_anchor, const int32_t *moving_image, const int32_t *corpse_image,
    const int32_t *idle_image)
{
    PharaohNavalWalker *s = &c->walkers[*c->current_walker_id];
    int32_t direction = facing(s) - *c->view_orientation;
    if (direction < 0) direction += 8;
    if (store_direction) *c->image_direction = direction;
    if (s->action_state == ShipActionSinking) {
        if (s->wait_ticks < SinkingFrames) {
            s->image_id = *corpse_image + s->wait_ticks / 3 + direction / 8;
        } else {
            int32_t frame = s->wait_ticks - SinkingFrames;
            if (frame >= SinkingImageLast + 1) frame = SinkingImageLast;
            s->image_id = *c->sinking_image + frame;
        }
    } else if (moving && (!check_anchor || s->move_mode != ShipMoveModeAnchored)) {
        s->image_id = *moving_image + (s->animation_frame / 3) * 8 + direction;
    } else {
        s->image_id = *idle_image + direction;
    }
}

/* Common start of the four action dispatchers: returns the walker id. */
static int32_t start_ship_action(const PharaohNavalContext *c, int32_t enemy, int32_t evading)
{
    int32_t id = *c->current_walker_id, percent;
    PharaohNavalWalker *s;
    if (enemy) {
        int32_t *ticks = (int32_t *)((uint8_t *)c->enemy_ship_ticks +
            *c->current_player * sizeof(PharaohScenarioPlayerRuntime));
        ++*ticks;
    }
    s = &c->walkers[id];
    if (enemy) s->is_boat = 1;
    if (++s->animation_frame >= AnimationFrames) s->animation_frame = 0;
    if (s->hit_points <= 0) s->action_state = ShipActionSinking;
    percent = c->percent_of(c->user_data, s->hit_points, s->max_hit_points);
    if (percent <= DamagedPercent && percent > 0) {
        s = &c->walkers[*c->current_walker_id];
        s->action_state = (uint8_t)evading;
        s->secondary_action = ShipModeWaiting;
        if (evading == TransportActionEvading) s->wait_ticks = TransportEvadeWait;
    }
    return *c->current_walker_id;
}

static void transport_action(const PharaohNavalContext *c, int32_t enemy)
{
    int32_t moving = 1, id;
    PharaohNavalWalker *s;
    start_ship_action(c, enemy, TransportActionEvading);
    c->reroute_tick(c->user_data);
    id = *c->current_walker_id;
    s = &c->walkers[id];
    switch (s->action_state) {
    case ShipActionSinking: c->sink(c->user_data, id); break;
    case TransportActionWaiting: c->transport_wait(c->user_data, id, &moving); break;
    case TransportActionMoving: c->transport_move(c->user_data, id, &moving); break;
    case TransportActionEvading: pharaoh_enemy_transport_evade(c, id, &moving); break;
    case TransportActionIdle: break; /* the native calls the no-op 0x0051F780 */
    case TransportActionLanding: pharaoh_enemy_transport_go_to_landing(c, id, &moving); break;
    case TransportActionLeaving: pharaoh_enemy_transport_go_away(c, id); break;
    default: s->action_state = TransportActionLeaving; break;
    }
    if (enemy)
        set_ship_image(c, moving, 1, 0, c->enemy_transport_moving_image,
            c->enemy_transport_corpse_image, c->enemy_transport_idle_image);
    else
        set_ship_image(c, moving, 1, 0, c->egyptian_transport_moving_image,
            c->egyptian_transport_corpse_image, c->egyptian_transport_idle_image);
}

/* Complete C translation of Pharaoh.exe 0x004ADF60. */
void pharaoh_enemy_transport_action(const PharaohNavalContext *c) { transport_action(c, 1); }
/* Complete C translation of Pharaoh.exe 0x004AFC40. */
void pharaoh_egyptian_transport_action(const PharaohNavalContext *c) { transport_action(c, 0); }

/* Complete C translation of Pharaoh.exe 0x004AE2C0. */
__declspec(noinline) void pharaoh_enemy_warship_ram(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s;
    c->move_ship(c->user_data, walker_id, 1);
    *moving = 1;
    s = &c->walkers[walker_id];
    if (s->ram_cooldown != 0) {
        s->ram_cooldown = step_ram_cooldown(s->ram_cooldown);
    } else {
        const int32_t target = c->enemy_find_ram_target(c->user_data, walker_id);
        if (target != 0) {
            const PharaohNavalWalker *t = &c->walkers[target];
            const int32_t reduction = t->type == PharaohWalkerTypeWarship &&
                t->action_state == PlayerWarshipActionDocked ? DockedRamReduction : 0;
            ram_target(c, walker_id, target, reduction);
        }
    }
    if (s->direction == ShipDirectionArrived) {
        s->action_state = WarshipActionAttacking;
        s->secondary_action = ShipModeWaiting;
    } else if (s->direction == ShipDirectionReroute) {
        c->remove_route(c->user_data, walker_id);
    } else if (s->direction == ShipDirectionLost) {
        s->action_state = ShipActionSinking;
        c->remove_route(c->user_data, walker_id);
    }
}

/* Complete C translation of Pharaoh.exe 0x004AE490. */
__declspec(noinline) void pharaoh_enemy_warship_evade(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    if (s->secondary_action == ShipModeWarshipSailing) {
        c->warship_move(c->user_data, walker_id, moving);
        if (s->direction == ShipDirectionArrived)
            s->secondary_action = ShipModeWaiting;
        return;
    }
    if (s->secondary_action != ShipModeWaiting || ++s->wait_ticks < EvadeTicks)
        return;
    s->wait_ticks = 0;
    if (escape(c, walker_id, 1))
        s->secondary_action = ShipModeWarshipSailing;
    else
        s->action_state = WarshipActionPatrolling;
}

/* Complete C translation of Pharaoh.exe 0x004AEB00. */
__declspec(noinline) void pharaoh_enemy_warship_patrol(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s;
    int32_t limit, tile_x = walker_id, tile_y = 0;
    uint8_t found;
    c->move_ship(c->user_data, walker_id, 0);
    *moving = 1;
    s = &c->walkers[walker_id];
    ++s->wait_ticks;
    limit = (int32_t)pharaoh_crt_random_next(c->crt_random) % PatrolRandomTicks + PatrolBaseTicks;
    if (s->wait_ticks >= limit) {
        s->wait_ticks = 0;
        s->action_state = WarshipActionAttacking;
        s->secondary_action = ShipModeWaiting;
    }
    if (s->direction == ShipDirectionReroute || s->direction == ShipDirectionLost) {
        c->remove_route(c->user_data, walker_id);
        return;
    }
    if (s->direction != ShipDirectionArrived)
        return;
    found = c->landing_water_tile(c->user_data, &tile_x, &tile_y);
    if (s->x == c->river_entry[0] && s->y == c->river_entry[1]) {
        if (found) {
            s->destination_x = (int16_t)tile_x;
            s->destination_y = (int16_t)tile_y;
        } else {
            s->destination_x = c->river_exit[0];
            s->destination_y = c->river_exit[1];
        }
    } else if (found && s->x == tile_x && s->y == tile_y) {
        s->destination_x = c->river_exit[0];
        s->destination_y = c->river_exit[1];
    } else {
        s->destination_x = c->river_entry[0];
        s->destination_y = c->river_entry[1];
    }
    s->action_state = WarshipActionPatrolling;
    c->remove_route(c->user_data, walker_id);
}

static void warship_action(const PharaohNavalContext *c, int32_t enemy)
{
    int32_t moving = 0, id;
    PharaohNavalWalker *s;
    id = start_ship_action(c, enemy, WarshipActionEvading);
    s = &c->walkers[id];
    if ((s->leave_month + WarshipStayMonths) % MonthsPerYear == *c->game_month) {
        s->action_state = WarshipActionLeaving;
        s->destination_x = c->river_exit[0];
        s->destination_y = c->river_exit[1];
    }
    c->reroute_tick(c->user_data);
    id = *c->current_walker_id;
    s = &c->walkers[id];
    switch (s->action_state) {
    case ShipActionSinking: c->sink(c->user_data, id); break;
    case WarshipActionWaiting:
        c->warship_wait(c->user_data, id, &moving);
        if (enemy) c->warship_shoot(c->user_data, *c->current_walker_id);
        break;
    case WarshipActionRamming:
        pharaoh_enemy_warship_ram(c, id, &moving);
        if (enemy) c->warship_shoot(c->user_data, *c->current_walker_id);
        break;
    case WarshipActionAttacking: c->warship_attack(c->user_data, id, &moving); break;
    case WarshipActionMoving:
        c->warship_move(c->user_data, id, &moving);
        if (enemy) c->warship_shoot(c->user_data, *c->current_walker_id);
        break;
    case WarshipActionEvading:
        pharaoh_enemy_warship_evade(c, id, &moving);
        if (enemy) c->warship_shoot(c->user_data, *c->current_walker_id);
        break;
    case WarshipActionPatrolling:
        pharaoh_enemy_warship_patrol(c, id, &moving);
        if (enemy) c->warship_shoot(c->user_data, *c->current_walker_id);
        break;
    case WarshipActionLeaving: c->warship_leave(c->user_data, id, &moving); break;
    default: s->action_state = WarshipActionPatrolling; break;
    }
    if (enemy)
        set_ship_image(c, moving, 0, 1, c->enemy_warship_moving_image,
            c->enemy_warship_corpse_image, c->enemy_warship_idle_image);
    else
        set_ship_image(c, moving, 0, 1, c->egyptian_warship_moving_image,
            c->egyptian_warship_corpse_image, c->egyptian_warship_idle_image);
}

/* Complete C translation of Pharaoh.exe 0x004AEE10. */
void pharaoh_enemy_warship_action(const PharaohNavalContext *c) { warship_action(c, 1); }
/* Complete C translation of Pharaoh.exe 0x004AF970. */
void pharaoh_egyptian_warship_action(const PharaohNavalContext *c) { warship_action(c, 0); }

/* Complete C translation of Pharaoh.exe 0x004A6160. */
__declspec(noinline) void pharaoh_warship_move_to_attack(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s;
    c->move_ship(c->user_data, walker_id, 1);
    s = &c->walkers[walker_id];
    if (s->ram_cooldown != 0) {
        s->ram_cooldown = step_ram_cooldown(s->ram_cooldown);
    } else {
        const int32_t target = c->warship_find_ram_target(c->user_data, walker_id);
        if (target != 0)
            ram_target(c, walker_id, target, 0);
    }
    if (s->direction == ShipDirectionArrived)
        *moving = 0;
    else if (s->direction == ShipDirectionReroute || s->direction == ShipDirectionLost)
        c->remove_route(c->user_data, walker_id);
}

/* Complete C translation of Pharaoh.exe 0x004A6890. */
__declspec(noinline) void pharaoh_warship_sail_to_destination(const PharaohNavalContext *c,
    int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    if (s->x == s->destination_x && s->y == s->destination_y) {
        s->direction = ShipDirectionArrived;
    } else {
        c->move_ship(c->user_data, walker_id, 0);
        *moving = 1;
    }
    if (s->direction == ShipDirectionReroute || s->direction == ShipDirectionLost) {
        c->remove_route(c->user_data, walker_id);
        return;
    }
    if (s->direction != ShipDirectionArrived)
        return;
    *moving = 0;
    if (s->action_state != PlayerWarshipActionDocked && s->action_state != PlayerWarshipActionAttacking &&
        s->action_state != PlayerWarshipActionGoingToDock && c->ship_is_docked(c->user_data, walker_id)) {
        s->action_state = PlayerWarshipActionPatrolling;
        s->secondary_action = ShipModePatrol;
        s->patrol_x = s->x;
        s->patrol_y = s->y;
    }
}

/* Complete C translation of Pharaoh.exe 0x004A6970. */
void pharaoh_warship_evade(const PharaohNavalContext *c, int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s = &c->walkers[walker_id];
    if (s->secondary_action == ShipModeWarshipSailing) {
        pharaoh_warship_sail_to_destination(c, walker_id, moving);
        if (s->direction == ShipDirectionArrived) {
            s->secondary_action = ShipModeWaiting;
            *moving = 0;
        }
        return;
    }
    if (s->secondary_action != ShipModeWaiting)
        return;
    *moving = 0;
    if (++s->wait_ticks < EvadeTicks)
        return;
    s->wait_ticks = 0;
    if (escape(c, walker_id, 0))
        s->secondary_action = ShipModeWarshipSailing;
}

/* Complete C translation of Pharaoh.exe 0x004A6D40. */
void pharaoh_warship_attack_ship(const PharaohNavalContext *c, int32_t walker_id, int32_t *moving)
{
    PharaohNavalWalker *s = &c->walkers[walker_id], *t;
    int32_t target = s->target_id;
    if (target == 0 || c->walkers[target].state != WalkerStateAlive ||
        c->walkers[target].action_state == ShipActionSinking) {
        target = c->find_enemy(c->user_data, walker_id, PharaohShipGridStride);
        s->target_id = (int16_t)target;
        s->secondary_action = ShipModeWaiting;
    }
    t = &c->walkers[target];
    if (s->secondary_action == ShipModeFollowing) {
        int32_t dx = s->x > t->x ? s->x - t->x : (s->x < t->x ? t->x - s->x : 0);
        int32_t dy = s->y > t->y ? s->y - t->y : (s->y < t->y ? t->y - s->y : 0);
        const PharaohWalkerTypeProperties *p = &c->properties[s->type];
        *c->target_distance_x = dx;
        *c->target_distance_y = dy;
        s->missile_fired = 0;
        if ((dx >= dy ? dx : dy) < p->missile_range) {
            ++s->missile_ticks;
            if (s->missile_ticks > p->missile_delay) {
                s->missile_ticks = 0;
                if (target != 0) s->missile_fired = 1;
            }
        }
        if (s->missile_fired != 0) {
            if (s->missile_fired == 1)
                c->create_projectile(c->user_data, walker_id, s->x, s->y, t->x, t->y, WarshipMissileKind);
            if (++s->missile_fired > MissileFiredWrap)
                s->missile_fired = 0;
        }
        pharaoh_warship_move_to_attack(c, walker_id, moving);
        if (s->direction != ShipDirectionArrived) {
            if (++s->wait_ticks <= TargetRecheckTicks)
                return;
            s->wait_ticks = 0;
            if (s->destination_x == t->x || s->destination_y == t->y)
                return;
        }
        s->secondary_action = ShipModeWaiting;
        c->remove_route(c->user_data, walker_id);
        return;
    }
    if (s->secondary_action != ShipModeWaiting)
        return;
    if (target != 0) {
        s->secondary_action = ShipModeFollowing;
        s->direction = s->previous_direction;
        s->destination_x = t->x;
        s->destination_y = t->y;
        s->target_id = (int16_t)target;
        c->remove_route(c->user_data, walker_id);
        return;
    }
    s->action_state = s->action_before_attack;
    s->destination_x = s->x;
    s->destination_y = s->y;
    s->patrol_x = s->x;
    s->patrol_y = s->y;
    if (s->action_state == PlayerWarshipActionPatrolling)
        s->secondary_action = ShipModePatrol;
    else if (s->action_state == PlayerWarshipActionAttacking)
        s->secondary_action = ShipModeWaiting;
    s->target_id = 0;
    c->remove_route(c->user_data, walker_id);
}
