#pragma once

#include "monuments/Stages.h"
#include "rendering/MonumentSpotAnimation.h"

#include <stdint.h>

typedef struct MonumentWorkSpotContext {
    MonumentStageContext *stageContext;
    WalkerQueryRecord *walkers;
    MonumentWorkEntry *entries;
    int32_t entryCount;
    void *monumentObject;
    const MonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t scriptCount;
    CrtRandom *random; /* 0x00604950 */
} MonumentWorkSpotContext;

void SunTempleCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId);
void SunTempleWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);
void LibraryCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId);
void LibraryWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);
void CaesareumCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId);
void CaesareumWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);
void LighthouseCheckStageDone(
    MonumentWorkSpotContext *context, int32_t buildingId);
void LighthouseWalkerWorkTickSpot(
    MonumentWorkSpotContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction);
