#ifndef PHARAOH_RUNTIME_SIMULATION_TICK_H
#define PHARAOH_RUNTIME_SIMULATION_TICK_H

#include <stdint.h>
#include "pharaoh/runtime/animation_tick_counters.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/runtime/city_player_countdown.h"
#include "pharaoh/scenario/scenario_init_custom.h"

typedef struct PharaohSimulationTickOperations {
    void *user_data;
    void (*reduce_undo_time)(void *user_data);         /* 0x00485DC0 */
    void (*dispatch_city_simulation)(void *user_data); /* 0x00451C50 */
    void (*update_floods)(void *user_data);    /* 0x004BE770, receiver 0x00D05720 */
    void (*update_walkers)(void *user_data);   /* 0x00489B70 */
    void (*animate_monuments)(void *user_data); /* 0x0041FF60 */
    void (*process_earthquakes)(void *user_data); /* 0x0044BCA0, receiver 0x00785D70 */
    void (*check_city_victory)(void *user_data); /* 0x004EA2C0 */
} PharaohSimulationTickOperations;

typedef struct PharaohSimulationTickContext {
    const PharaohRandomGeneratorContext *random_generator;
    PharaohAnimationTickCounters *animation_counters; /* 0x00D3B40C */
    const int32_t *suppress_flood_event;              /* 0x00605A3C */
    const int32_t *flood_state;                       /* 0x00D386D4 */
    /* The current player's record field (0x00EA6208 + player * 0x49D8). */
    int32_t *osiris_flood_destroys_farms;
    int16_t *city_player_one_countdown;               /* 0x00EA89DC */
    const PharaohSimulationTickOperations *operations;
} PharaohSimulationTickContext;

/* Native entry 0x004D7090. Callee operations require game-state bindings. */
void pharaoh_simulation_tick_run(const PharaohSimulationTickContext *context);

/* Native entry 0x004C51D0; advances the selected player's five timers. */
void pharaoh_city_gods_decrease_effect_timers(
    PharaohScenarioPlayerRuntime *players, int32_t current_player);

#endif
