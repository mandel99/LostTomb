#ifndef PHARAOH_EFFECT_SPAWN_LIVE_H
#define PHARAOH_EFFECT_SPAWN_LIVE_H
#include "pharaoh/religion/god_effects.h"
#include "pharaoh/map/building_access_queries.h"
typedef struct PharaohEffectSpawnLive {
    int32_t *effect_selector; /* 0x0078D798 */
    const int32_t *highest_building_id; /* 0x0078D790 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohRandomGeneratorContext *random;
    const PharaohRoadAccessMap *road;
    PharaohWalkerCreateContext *create;
    PharaohGodEffectContext *god;
    void *user;
    uint8_t (*eligible)(void *,int32_t); /* 0x004E7C90, AL */
} PharaohEffectSpawnLive;
/* Both native direct callers discard EAX. Only side effects form the observed contract. */
void pharaoh_effect_spawn_live(const PharaohEffectSpawnLive *,int32_t); /* 0x004E7AC0 */
#endif
