#pragma once
#include "runtime/LifecycleGuardLive.h"
#include "runtime/SoundFileTable.h"
#include "simulation/FloodBuild.h"
/* 004BD660: exception cleanup is an empty subobject destructor (5404A0). */
void FloodListDestroyLive(FloodListsContext *c, FloodList *list,
    const LifecycleGuardLive *guard);
typedef struct SoundDestructorLive {
    const LifecycleGuardLive *guard;
    uint32_t *liveTableBytes;
    const SoundFileMemoryOperations *memory;
    void *userData;
    int32_t (*shutdown)(void *userData, SoundFileTable *receiver); /* 0055E92B */
} SoundDestructorLive;
/* receiver is the base-table at offset zero of the full sound object. */
void SoundManagerDestroyLive(const SoundDestructorLive *c,
    SoundFileTable *receiver); /* 0055E58A */
