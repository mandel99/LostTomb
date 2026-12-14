#pragma once
#include "religion/GodEffects.h"
#include "map/BuildingAccessQueries.h"
typedef struct EffectSpawnLiveState {
    int32_t *effectSelector; /* 0x0078D798 */
    const int32_t *highestBuildingId; /* 0x0078D790 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const RandomGeneratorContext *random;
    const RoadAccessMap *road;
    WalkerCreateContext *create;
    GodEffectContext *god;
    void *user;
    uint8_t (*eligible)(void *,int32_t); /* 0x004E7C90, AL */
} EffectSpawnLiveState;
/* Both native direct callers discard EAX. Only side effects form the observed contract. */
void EffectSpawnLive(const EffectSpawnLiveState *,int32_t); /* 0x004E7AC0 */
