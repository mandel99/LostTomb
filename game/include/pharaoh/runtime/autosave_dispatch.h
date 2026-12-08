#ifndef PHARAOH_RUNTIME_AUTOSAVE_DISPATCH_H
#define PHARAOH_RUNTIME_AUTOSAVE_DISPATCH_H

#include <stdint.h>

typedef struct PharaohAutosaveDispatchState {
    const int32_t *event_54_suppress_flood; /* 0x00605A3C */
    /* The current player's record field (0x00EA5F8C + player * 0x49D8). */
    int32_t *current_player_save_state;
    const int32_t *save_state_blocker;      /* 0x00E38EEC */
    const uint8_t *replay_save_mode;        /* 0x007027B4 */
    char *replay_save_path;                 /* 0x00700998 */
} PharaohAutosaveDispatchState;

typedef struct PharaohAutosaveDispatchOperations {
    void *user_data;
    char *(*obtain_save_path_prefix)(void *user_data); /* 0x005169C0 */
    void (*write_mission_save)(void *user_data, const char *path); /* 0x004D4E20 */
    uint32_t (*get_replay_save_resource)(void *user_data); /* 0x00516A20 */
    void (*commit_replay_save_resource)(void *user_data,
        uint32_t resource); /* 0x0041B8A0, receiver 0x006FDD08 */
} PharaohAutosaveDispatchOperations;

/* Typed translation of native autosave dispatch 0x004D5C30. */
void pharaoh_autosave_dispatch(
    const PharaohAutosaveDispatchState *state,
    const PharaohAutosaveDispatchOperations *operations);

#endif
