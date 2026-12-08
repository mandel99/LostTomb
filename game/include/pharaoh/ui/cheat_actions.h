#ifndef PHARAOH_UI_CHEAT_ACTIONS_H
#define PHARAOH_UI_CHEAT_ACTIONS_H

#include <stdint.h>
#include "pharaoh/military/herd_initialize_live.h"

typedef struct PharaohTreasureChestState {
    int32_t *treasury;        /* current player record +0x0C (0x00EA187C) */
    int32_t *auxiliary_value; /* current player record +0x44A0 (0x00EA5D10) */
} PharaohTreasureChestState;

typedef struct PharaohAncientAstronautOperations {
    void *user_data;
    int32_t (*monument_effect_level)(void *user_data); /* 0x004F5340 */
    void (*apply_monument_effect)(void *user_data,
        int32_t amount); /* 0x004F3AA0 */
} PharaohAncientAstronautOperations;

/* Complete typed translations of native cheat callbacks 0x0041CC80,
   0x0041CCF0, 0x0041CFC0 and 0x0041CFD0. */
void pharaoh_cheat_ancient_astronauts(
    const PharaohAncientAstronautOperations *operations);
void pharaoh_cheat_side_show(uint8_t *enabled);
void pharaoh_cheat_pharaohs_tomb(uint8_t *flag_a, uint8_t *flag_b);
void pharaoh_cheat_treasure_chest(const PharaohTreasureChestState *state);

/* Event cheats 0x0041CA80..0x0041CCB0: twenty god cheats (god 0..4, effect 1..4)
   and the disaster, crime and mummy cheats. */
typedef struct PharaohCheatEventOperations {
    void *user_data;
    void (*god_trigger)(void *user_data, int32_t god, int32_t forced, int32_t effect); /* 0x004C47A0 */
    void (*post_message)(void *user_data, int32_t message, int32_t a, int32_t b, int32_t c, int32_t d); /* 0x004E0CF0 */
    void (*locusts)(void *user_data); /* 0x004E6EB0 */
    void (*frogs)(void *user_data, int32_t strength); /* 0x004E70B0 */
    void (*hailstorm)(void *user_data); /* 0x004E6ED0 */
    void (*health_sweep)(void *user_data, int32_t strength); /* 0x004E7200 */
    void (*spawn_criminals)(void *user_data, int32_t count); /* 0x00469C60 */
    void (*spawn_effect)(void *user_data, int32_t effect); /* 0x004E7AC0 */
    int32_t *message_urgent; /* 0x00E950DC */
    const int32_t *mummy_state; /* 0x00605A3C */
    uint8_t *mummy_revenge; /* 0x00EA137C */
} PharaohCheatEventOperations;
void pharaoh_cheat_life_from_death(const PharaohCheatEventOperations *o); /* 0x0041CA80 */
void pharaoh_cheat_bounty(const PharaohCheatEventOperations *o); /* 0x0041CA90 */
void pharaoh_cheat_mummys_curse(const PharaohCheatEventOperations *o); /* 0x0041CAA0 */
void pharaoh_cheat_underworld(const PharaohCheatEventOperations *o); /* 0x0041CAB0 */
void pharaoh_cheat_pharaohs_glory(const PharaohCheatEventOperations *o); /* 0x0041CAC0 */
void pharaoh_cheat_sun_disk(const PharaohCheatEventOperations *o); /* 0x0041CAD0 */
void pharaoh_cheat_mesektet(const PharaohCheatEventOperations *o); /* 0x0041CAE0 */
void pharaoh_cheat_bird_of_prey(const PharaohCheatEventOperations *o); /* 0x0041CAF0 */
void pharaoh_cheat_supreme_craftsman(const PharaohCheatEventOperations *o); /* 0x0041CB00 */
void pharaoh_cheat_noble_djed(const PharaohCheatEventOperations *o); /* 0x0041CB10 */
void pharaoh_cheat_big_dave(const PharaohCheatEventOperations *o); /* 0x0041CB20 */
void pharaoh_cheat_grenow(const PharaohCheatEventOperations *o); /* 0x0041CB30 */
void pharaoh_cheat_spirit_of_typhon(const PharaohCheatEventOperations *o); /* 0x0041CB40 */
void pharaoh_cheat_typhonian_relief(const PharaohCheatEventOperations *o); /* 0x0041CB50 */
void pharaoh_cheat_fury_of_seth(const PharaohCheatEventOperations *o); /* 0x0041CB60 */
void pharaoh_cheat_seth_strikes(const PharaohCheatEventOperations *o); /* 0x0041CB70 */
void pharaoh_cheat_cat_nip(const PharaohCheatEventOperations *o); /* 0x0041CB80 */
void pharaoh_cheat_meow(const PharaohCheatEventOperations *o); /* 0x0041CB90 */
void pharaoh_cheat_cat_fight(const PharaohCheatEventOperations *o); /* 0x0041CBA0 */
void pharaoh_cheat_kitty_litter(const PharaohCheatEventOperations *o); /* 0x0041CBB0 */
void pharaoh_cheat_crop_busters(const PharaohCheatEventOperations *o); /* 0x0041CBC0 */
void pharaoh_cheat_amphibious_assault(const PharaohCheatEventOperations *o); /* 0x0041CBF0 */
void pharaoh_cheat_hail_to_the_chief(const PharaohCheatEventOperations *o); /* 0x0041CC20 */
void pharaoh_cheat_crimson_tide(const PharaohCheatEventOperations *o); /* 0x0041CC50 */
void pharaoh_cheat_jail_break(const PharaohCheatEventOperations *o); /* 0x0041CCA0 */
void pharaoh_cheat_mummys_revenge(const PharaohCheatEventOperations *o); /* 0x0041CCB0 */

/* 0x0041CD00 Hippo Stomp: in the city window, a herd formation of eight
   hippos (walker type 0x54) at the hovered tile. */
typedef struct PharaohCheatHippoStompContext {
    const uint8_t *current_window;     /* 0x00E38DDA */
    const int32_t *tile_x, *tile_y;    /* 0x00BCA2C8, 0x00BCA2CC */
    const int32_t *grid_origin;        /* 0x00BCA2D8 */
    const uint32_t *terrain;           /* 0x00AF598C */
    const PharaohHerdSpawnOffset *offsets; /* 0x005CD978 */
    PharaohArmyFormation *formations;  /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohRandomGeneratorContext *random;
    void *user_data;
    int32_t (*allocate)(void *, int32_t type, int32_t mode, int32_t orientation,
        int32_t x, int32_t y); /* 0x004B6FF0 */
    uint32_t (*terrain_allowed)(void *, uint32_t terrain, int8_t mode); /* 0x004EC410 */
    int32_t (*create)(void *, uint8_t owner, int32_t type, int32_t x, int32_t y,
        int8_t direction); /* 0x004B4800 */
    void (*search_target)(void *, int32_t walker); /* 0x004EC990 */
} PharaohCheatHippoStompContext;
void pharaoh_cheat_hippo_stomp(const PharaohCheatHippoStompContext *c); /* 0x0041CD00 */

/* 0x00446530 mockattack1 and 0x004465A0 mockattack2: launch an invasion of
   the scenario enemy and announce it. */
typedef struct PharaohCheatMockAttackOperations {
    void *user_data;
    int32_t (*launch)(void *, int32_t kind, int32_t size, int32_t point, int32_t target,
        int32_t event); /* 0x00446A30 */
    void (*post_message)(void *, int32_t message, int32_t a, int32_t b, int32_t c,
        int32_t d); /* 0x004E0CF0 */
    const int16_t *enemy_type;       /* 0x007848FC */
    const int16_t *invasion_counter; /* 0x00775900 */
    int32_t *message_urgent;         /* 0x00E950DC */
} PharaohCheatMockAttackOperations;
void pharaoh_cheat_mock_attack_1(const PharaohCheatMockAttackOperations *o); /* 0x00446530 */
void pharaoh_cheat_mock_attack_2(const PharaohCheatMockAttackOperations *o); /* 0x004465A0 */

#endif
