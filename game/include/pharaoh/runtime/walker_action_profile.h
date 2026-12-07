#ifndef PHARAOH_RUNTIME_WALKER_ACTION_PROFILE_H
#define PHARAOH_RUNTIME_WALKER_ACTION_PROFILE_H

#include <stdint.h>

typedef struct PharaohWalkerActionProfileEntry {
    uint32_t calls;
    uint32_t total_ticks;
    uint32_t maximum_ticks;
    uint32_t reserved_0c;
    double total_seconds;
    double maximum_seconds;
} PharaohWalkerActionProfileEntry;

typedef int32_t (*PharaohProfileQueryCounter)(
    void *user_data, int64_t *counter);
typedef uint32_t (*PharaohProfileGetTickCount)(void *user_data);

enum { PHARAOH_WALKER_ACTION_PROFILE_COUNT = 110 };

/* Host storage for the native profile cells the state points at. */
typedef struct PharaohWalkerActionProfileCells {
    uint32_t active_index;
    uint32_t start_tick;
    uint32_t end_tick;
    uint8_t high_resolution_available;
    int64_t high_resolution_frequency;
    int64_t start_counter;
    int64_t end_counter;
} PharaohWalkerActionProfileCells;

typedef struct PharaohWalkerActionProfileState {
    PharaohWalkerActionProfileEntry *entries;       /* 0x00BCA850, 110 records */
    uint32_t *active_index;                         /* 0x00BCB610 */
    uint32_t *start_tick;                           /* 0x00BCB614 */
    uint32_t *end_tick;                             /* 0x00BCB618 */
    uint8_t *high_resolution_available;             /* 0x00D05710 */
    int64_t *high_resolution_frequency;             /* 0x00BCA848 */
    int64_t *start_counter;                         /* 0x00BCB620 */
    int64_t *end_counter;                           /* 0x00BCB628 */
    PharaohProfileQueryCounter query_counter;       /* QueryPerformanceCounter, IAT 0x0056F024 */
    PharaohProfileGetTickCount get_tick_count;      /* GetTickCount, IAT 0x0056F12C */
    void *clock_user_data;
} PharaohWalkerActionProfileState;

/* Point the state at host-owned cells. */
void pharaoh_walker_action_profile_bind_cells(
    PharaohWalkerActionProfileState *state,
    PharaohWalkerActionProfileCells *cells);

/* Native entry 0x00489A50. */
void pharaoh_walker_action_profile_begin(
    PharaohWalkerActionProfileState *state, uint32_t profile_index);
/* Native entry 0x00489A80. */
void pharaoh_walker_action_profile_end(
    PharaohWalkerActionProfileState *state);
void pharaoh_walker_action_profile_initialize(
    PharaohWalkerActionProfileState *state,
    PharaohProfileQueryCounter query_frequency);

#endif
