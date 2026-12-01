#ifndef PHARAOH_SCENARIO_REPLAY_AVAILABLE_H
#define PHARAOH_SCENARIO_REPLAY_AVAILABLE_H

#include <stdint.h>

typedef struct PharaohReplayAvailableOperations {
    void *user_data;
    int32_t (*map_exists)(void *, const char *path);                  /* 0x005409D0 */
    const char *(*player_directory)(void *);                          /* 0x005169C0 */
    /* fopen(path, "rb") 0x00561A0A and fclose 0x00561994: non-zero when it opened. */
    int32_t (*file_opens)(void *, const char *path);
} PharaohReplayAvailableOperations;

typedef struct PharaohReplayAvailableContext {
    const int32_t *custom_map;          /* 0x00E38EBC */
    const char *map_name;               /* 0x00E37078 */
    const uint8_t *campaign_replay;     /* 0x007027B4 */
} PharaohReplayAvailableContext;

/* Complete typed C translation of Pharaoh.exe 0x004183D0: whether the
   mission can be replayed: a custom map needs "maps\<name>"; a campaign
   replay needs "<player dir>\autosave_replay.sav". AL result. */
uint8_t pharaoh_mission_replay_available(const PharaohReplayAvailableContext *c,
    const PharaohReplayAvailableOperations *o);

#endif
