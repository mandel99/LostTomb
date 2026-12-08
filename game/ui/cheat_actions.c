#include "pharaoh/ui/cheat_actions.h"

void pharaoh_cheat_ancient_astronauts(
    const PharaohAncientAstronautOperations *operations)
{
    if (operations->monument_effect_level(operations->user_data) != 0)
        operations->apply_monument_effect(operations->user_data, 2);
}

void pharaoh_cheat_side_show(uint8_t *enabled)
{
    *enabled = *enabled == 0;
}

void pharaoh_cheat_pharaohs_tomb(uint8_t *flag_a, uint8_t *flag_b)
{
    *flag_a = 1;
    *flag_b = 1;
}

void pharaoh_cheat_treasure_chest(const PharaohTreasureChestState *state)
{
    const int32_t treasury = *state->treasury;
    if (treasury < 15000) {
        *state->treasury = (int32_t)((uint32_t)treasury + 1000u);
        *state->auxiliary_value =
            (int32_t)((uint32_t)*state->auxiliary_value + 1000u);
    }
}

enum { CheatForced = 1, LocustMessage = 0x1e3, FrogMessage = 0x1e4, HailMessage = 0x1e5, BloodMessage = 0x1e6,
    FrogStrength = 6, BloodStrength = 5, JailBreakCriminals = 3, MummyMessage = 0x1f0, MummyEffect = 10, MummyActive = 1 };

static void god_cheat(const PharaohCheatEventOperations *o, int32_t god, int32_t effect)
{
    o->god_trigger(o->user_data, god, CheatForced, effect);
}

static void post_urgent(const PharaohCheatEventOperations *o, int32_t message)
{
    *o->message_urgent = 1;
    o->post_message(o->user_data, message, 0, 0, 0, 0);
}

void pharaoh_cheat_life_from_death(const PharaohCheatEventOperations *o) { god_cheat(o, 0, 1); }
void pharaoh_cheat_bounty(const PharaohCheatEventOperations *o) { god_cheat(o, 0, 2); }
void pharaoh_cheat_mummys_curse(const PharaohCheatEventOperations *o) { god_cheat(o, 0, 3); }
void pharaoh_cheat_underworld(const PharaohCheatEventOperations *o) { god_cheat(o, 0, 4); }
void pharaoh_cheat_pharaohs_glory(const PharaohCheatEventOperations *o) { god_cheat(o, 1, 1); }
void pharaoh_cheat_sun_disk(const PharaohCheatEventOperations *o) { god_cheat(o, 1, 2); }
void pharaoh_cheat_mesektet(const PharaohCheatEventOperations *o) { god_cheat(o, 1, 3); }
void pharaoh_cheat_bird_of_prey(const PharaohCheatEventOperations *o) { god_cheat(o, 1, 4); }
void pharaoh_cheat_supreme_craftsman(const PharaohCheatEventOperations *o) { god_cheat(o, 2, 1); }
void pharaoh_cheat_noble_djed(const PharaohCheatEventOperations *o) { god_cheat(o, 2, 2); }
void pharaoh_cheat_big_dave(const PharaohCheatEventOperations *o) { god_cheat(o, 2, 3); }
void pharaoh_cheat_grenow(const PharaohCheatEventOperations *o) { god_cheat(o, 2, 4); }
void pharaoh_cheat_spirit_of_typhon(const PharaohCheatEventOperations *o) { god_cheat(o, 3, 1); }
void pharaoh_cheat_typhonian_relief(const PharaohCheatEventOperations *o) { god_cheat(o, 3, 2); }
void pharaoh_cheat_fury_of_seth(const PharaohCheatEventOperations *o) { god_cheat(o, 3, 3); }
void pharaoh_cheat_seth_strikes(const PharaohCheatEventOperations *o) { god_cheat(o, 3, 4); }
void pharaoh_cheat_cat_nip(const PharaohCheatEventOperations *o) { god_cheat(o, 4, 1); }
void pharaoh_cheat_meow(const PharaohCheatEventOperations *o) { god_cheat(o, 4, 2); }
void pharaoh_cheat_cat_fight(const PharaohCheatEventOperations *o) { god_cheat(o, 4, 3); }
void pharaoh_cheat_kitty_litter(const PharaohCheatEventOperations *o) { god_cheat(o, 4, 4); }

void pharaoh_cheat_crop_busters(const PharaohCheatEventOperations *o)
{
    post_urgent(o, LocustMessage);
    o->locusts(o->user_data);
}

void pharaoh_cheat_amphibious_assault(const PharaohCheatEventOperations *o)
{
    post_urgent(o, FrogMessage);
    o->frogs(o->user_data, FrogStrength);
}

void pharaoh_cheat_hail_to_the_chief(const PharaohCheatEventOperations *o)
{
    post_urgent(o, HailMessage);
    o->hailstorm(o->user_data);
}

void pharaoh_cheat_crimson_tide(const PharaohCheatEventOperations *o)
{
    post_urgent(o, BloodMessage);
    o->health_sweep(o->user_data, BloodStrength);
}

void pharaoh_cheat_jail_break(const PharaohCheatEventOperations *o)
{
    o->spawn_criminals(o->user_data, JailBreakCriminals);
}

/* The mummy event is announced only when it is not already running; the flag is set either way. */
void pharaoh_cheat_mummys_revenge(const PharaohCheatEventOperations *o)
{
    if (*o->mummy_state != MummyActive) {
        post_urgent(o, MummyMessage);
        o->spawn_effect(o->user_data, MummyEffect);
    }
    *o->mummy_revenge = 1;
}

enum { HippoType = 0x54, HippoAllocationMode = 5, HippoCount = 8, HippoAttempts = 8,
    HippoFormationWait = 0x18, HippoAction = 0x19, HippoWait = 1000, HippoCombatProperty = 7,
    MapRowStride = 228 };

/* The generator step 0x004D7090 inlines: the 7-bit value enters the pool,
   then both 31-step LFSR seeds advance. */
static void cheat_random_advance(const PharaohRandomGeneratorContext *r)
{
    int32_t i = *r->pool_index;
    r->pool[i] = r->values->random_1_7_bit;
    *r->pool_index = ++i;
    if (i >= PHARAOH_RANDOM_POOL_LENGTH) *r->pool_index = 0;
    PharaohRandomGeneratorValues *const v = r->values;
    uint32_t a = v->seed_1, b = v->seed_2;
    for (int32_t step = 0; step < 31; ++step) {
        a = (a >> 1) | (((a ^ (a >> 4)) & 1u) << 30);
        b = (b >> 1) | (((b ^ (b >> 4)) & 1u) << 30);
    }
    v->seed_1 = a; v->random_1_15_bit = a & 0x7fff; v->random_1_7_bit = a & 0x7f;
    v->random_1_3_bit = a & 7; v->seed_2 = b; v->random_2_15_bit = b & 0x7fff;
    v->random_2_7_bit = b & 0x7f; v->random_2_3_bit = b & 7;
}

void pharaoh_cheat_hippo_stomp(const PharaohCheatHippoStompContext *c)
{
    if (*c->current_window != 1) return;
    const int32_t formation = c->allocate(c->user_data, HippoType, HippoAllocationMode, 0,
        *c->tile_x, *c->tile_y);
    if (formation <= 0) return;
    PharaohArmyFormation *const f = &c->formations[formation];
    f->herd_kind = 1;
    f->wait_ticks = HippoFormationWait;
    f->maximum_walkers = HippoCount;
    for (int32_t ordinal = 0; ordinal < HippoCount; ++ordinal) {
        cheat_random_advance(c->random);
        int32_t n = ordinal;
        for (int32_t attempt = 0; attempt < HippoAttempts; ++attempt) {
            /* The native adds the hovered row without the row stride. */
            const int32_t tile = (int32_t)((uint32_t)c->offsets[n].x +
                (uint32_t)c->offsets[n].y * MapRowStride + (uint32_t)*c->grid_origin +
                (uint32_t)*c->tile_x + (uint32_t)*c->tile_y);
            const uint8_t blocked = (uint8_t)c->terrain_allowed(c->user_data, c->terrain[tile], 0);
            /* The index advances before the test, so the walker takes the
               offset after the accepted tile. */
            if (++n >= HippoAttempts) n = 0;
            if (blocked == 0) break;
        }
        cheat_random_advance(c->random);
        const int32_t walker = c->create(c->user_data, 1, HippoType,
            c->offsets[n].x + *c->tile_x, c->offsets[n].y + *c->tile_y,
            (int8_t)(c->random->values->seed_1 & 7));
        PharaohWalkerQueryRecord *const w = &c->walkers[walker];
        w->action_state = HippoAction;
        w->formation_id_60 = (int16_t)formation;
        w->wait_ticks = HippoWait;
        w->reserved_062[0] = (uint8_t)ordinal;
        w->combat_property_144 = HippoCombatProperty;
        c->search_target(c->user_data, walker);
    }
}

enum { MockInvasionTarget = 0, MockInvasionEvent = 0x8c, MockAttackMessage = 0x7a,
    MockDistantMessage = 0x139, MockDistantEnemy = 12 };

static void mock_attack(const PharaohCheatMockAttackOperations *o, int32_t size,
    int32_t point)
{
    const int32_t tile = o->launch(o->user_data, *o->enemy_type, size, point,
        MockInvasionTarget, MockInvasionEvent);
    if (tile == 0) return;
    *o->message_urgent = 1;
    o->post_message(o->user_data, *o->enemy_type < MockDistantEnemy ? MockAttackMessage :
        MockDistantMessage, *o->invasion_counter, tile, 0, 0);
}

void pharaoh_cheat_mock_attack_1(const PharaohCheatMockAttackOperations *o) { mock_attack(o, 0xf, 8); }
void pharaoh_cheat_mock_attack_2(const PharaohCheatMockAttackOperations *o) { mock_attack(o, 0x10, 9); }
