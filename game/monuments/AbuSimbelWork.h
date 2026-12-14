#pragma once

#include "monuments/Stages.h"
#include "rendering/MonumentSpotAnimation.h"

#include <stdint.h>

enum { AbuSimbelWorkSpotCount = 56 };

typedef struct AbuSimbelWorkEntry {
    int32_t stage;
    int32_t walkerType;
    MonumentSpotAnimation *spot;
    int32_t reserved;
} AbuSimbelWorkEntry;

typedef struct AbuSimbelWorkContext {
    MonumentStageContext *stageContext;
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    void *monumentObject; /* 0x006DE650 */
    AbuSimbelWorkEntry *entries; /* 0x005A8140, 56 rows of 16 bytes */
    const MonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t scriptCount;
    CrtRandom *random; /* 0x00604950 */
} AbuSimbelWorkContext;

void AbuSimbelCheckStageDone(
    AbuSimbelWorkContext *context, int32_t buildingId,
    int32_t descriptorIndex);
void AbuSimbelWalkerWorkTickSpot(
    AbuSimbelWorkContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);
void AbuSimbelWalkerWorkTick(
    AbuSimbelWorkContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);
