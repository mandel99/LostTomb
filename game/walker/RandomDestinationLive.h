#pragma once
#include "walker/RecordQueries.h"
#include "runtime/RandomGenerator.h"
#include "map/TerrainQueries.h"
typedef struct RandomDestinationContext {
    WalkerQueryRecord *walkers;
    RandomGeneratorContext random;
    const uint32_t *terrain;
    const MapRingActorSearchContext *search;
} RandomDestinationContext;
uint32_t WalkerRandomDestinationLive(const RandomDestinationContext *,int32_t,uint32_t); /* 004ECA70 */
#include "walker/Create.h"
#include "building/Lifecycle.h"
typedef struct FloodEffectsContext {
    const int32_t *suppressed;      /* 0x00605A3C */
    const int32_t *currentWalker;  /* 0x00D056F8 */
    const uint8_t *scenarioFlag;   /* 0x00784CB1 */
    const int16_t *spawnX;         /* 0x00784B74, 8 entries */
    const int16_t *spawnY;         /* 0x00784B84, 8 entries */
    RandomGeneratorContext random;
    CrtRandom *crtRandom; /* 0x00604950 */
    WalkerCreateContext *create;
    LifecycleContext *lifecycle;
    WalkerQueryRecord *walkers;
} FloodEffectsContext;
void FloodSpawnEffectsLive(const FloodEffectsContext *,int32_t,int32_t,int32_t); /* 004BBD40 */
#include "runtime/DigitalSoundStream.h"
typedef struct LocustEventContext {
    int32_t *countdown,*ambientFlag;
    const int32_t *currentMonth,*mapWidth,*highestBuilding,*currentPlayer;
    BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    RandomGeneratorContext random;
    WalkerCreateContext *create;
    WalkerTileChainContext *tileChain;
    DigitalSoundDeviceState *sound;
    const DigitalSoundStreamCloseOperations *soundOps;
    void *userData;
    int32_t (*previousFloodMonth)(void *); /* 004BECF0: native flood object binding */
} LocustEventContext;
void LocustEventStartLive(const LocustEventContext *); /* 004E7700 */
