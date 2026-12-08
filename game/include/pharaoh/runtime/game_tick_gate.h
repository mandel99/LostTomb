#ifndef PHARAOH_RUNTIME_GAME_TICK_GATE_H
#define PHARAOH_RUNTIME_GAME_TICK_GATE_H

#include <stdint.h>

enum {
    PHARAOH_GAME_TICK_WINDOW_COUNT = 256,
    PHARAOH_GAME_TICK_SPEED_LEVEL_COUNT = 10,
    PHARAOH_GAME_TICK_SPECIAL_WINDOW_A = 0x12,
    PHARAOH_GAME_TICK_SPECIAL_WINDOW_B = 0x23,
    PHARAOH_GAME_TICK_READY_INTERVAL = 10000,
    PHARAOH_GAME_TICK_THRESHOLD_PADDING = 2
};

typedef struct PharaohGameTickGateState {
    uint32_t last_ready_tick;               /* 0x00E94DB8 */
    int32_t game_speed;                     /* 0x00E38E6C */
    uint8_t native_tick_pause_flag;         /* 0x00E38E60 */
    uint8_t active_window_id;               /* 0x00E38DDA */
    int32_t special_window_tick_permission; /* 0x00D3A6C4 */
    const int32_t *window_tick_suppression; /* 0x005E1C50 */
    int32_t native_tick_blocker_a;          /* 0x006059E4 */
    int32_t native_tick_blocker_b;          /* 0x00E38DCC */
    const int32_t *speed_delay_ticks;       /* 0x005E1DB4 */
} PharaohGameTickGateState;

typedef struct PharaohGameTickGateOperations {
    void *user_data;
    uint32_t (*time_get_time)(void *user_data); /* timeGetTime, IAT 0x0056F22C */
} PharaohGameTickGateOperations;

/* Native entry 0x004DDCB0. Returns 10000 when a simulation interval is due,
   otherwise zero; updates last_ready_tick only when it returns ready. */
int32_t pharaoh_game_tick_gate_poll(
    PharaohGameTickGateState *state,
    const PharaohGameTickGateOperations *operations);

/* Complete typed translation of native 0x004DDD60. */
int32_t pharaoh_city_scroll_tick_gate_poll(uint32_t *last_ready_tick,
    int32_t scroll_speed, const PharaohGameTickGateOperations *operations);

#endif
