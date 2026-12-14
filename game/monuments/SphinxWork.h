#pragma once

#include "assets/SpriteLibraries.h"
#include "building/SphinxQueries.h"
#include "rendering/MonumentSpotAnimation.h"
#include "walker/RecordQueries.h"

#include <stdint.h>


typedef struct SphinxWorkEntry {
    int32_t stage;
    int32_t walkerType;
    MonumentSpotAnimation *spot;
    int32_t reserved;
} SphinxWorkEntry;

typedef struct SphinxWorkContext {
    SphinxWorkEntry *entries; /* 0x005C2748 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *stage; /* current player record 0x00EA1870 + 0x433A */
    const MonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t scriptCount;
    CrtRandom *random; /* 0x00604950 */
    const SpriteLibraryLoadContext *spriteLibraries;
    const char *const (*stageLibraryNames)[3];
    const char *fixedLibraryName;
} SphinxWorkContext;

void SphinxAdvanceStage(SphinxWorkContext *context);
void SphinxCheckStageDone(SphinxWorkContext *context);
void SphinxWalkerWorkTick(SphinxWorkContext *context,
    int32_t walkerId, uint8_t nextAction);
