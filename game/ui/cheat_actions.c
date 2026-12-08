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
