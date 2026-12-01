#ifndef PHARAOH_DESTRUCTORS_LIVE_H
#define PHARAOH_DESTRUCTORS_LIVE_H
#include "pharaoh/runtime/lifecycle_guard_live.h"
#include "pharaoh/runtime/sound_file_table.h"
#include "pharaoh/simulation/flood_build.h"
/* 004BD660: exception cleanup is an empty subobject destructor (5404A0). */
void pharaoh_flood_list_destroy_live(PharaohFloodListsContext *c, PharaohFloodList *list,
    const PharaohLifecycleGuardLive *guard);
typedef struct PharaohSoundDestructorLive {
    const PharaohLifecycleGuardLive *guard;
    uint32_t *live_table_bytes;
    const PharaohSoundFileMemoryOperations *memory;
    void *user_data;
    int32_t (*shutdown)(void *user_data, PharaohSoundFileTable *receiver); /* 0055E92B */
} PharaohSoundDestructorLive;
/* receiver is the base-table at offset zero of the full sound object. */
void pharaoh_sound_manager_destroy_live(const PharaohSoundDestructorLive *c,
    PharaohSoundFileTable *receiver); /* 0055E58A */
#endif
