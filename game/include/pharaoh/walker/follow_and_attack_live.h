#ifndef PHARAOH_FOLLOW_AND_ATTACK_LIVE_H
#define PHARAOH_FOLLOW_AND_ATTACK_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/tile_chain.h"
#include "pharaoh/monuments/pyramid_workers.h"
#include "pharaoh/walker/projectile_create.h"
#include "pharaoh/core/crt_random.h"
typedef struct PharaohFollowerLive {
    PharaohWalkerQueryRecord *walkers;
    PharaohWalkerTileChainContext *chain;
    PharaohMonumentWorkerMotionContext *monument;
    const int32_t *map_base; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C (not 0x00AF5988) */
    const uint8_t *bridge; /* 0x00ADC36C */
    const char *debug_text; /* 0x005DF72C */
    void (*debug)(const char *); /* OutputDebugStringA, IAT 0x0056F0F8 */
} PharaohFollowerLive;
void pharaoh_walker_follow_closely_live(const PharaohFollowerLive *,int32_t,int32_t,int32_t,int32_t); /* 004B23C0 */
typedef struct PharaohEnemyWarshipAttackLive {
    PharaohWalkerQueryRecord *walkers;
    const PharaohWalkerTypeProperties *properties;
    PharaohCrtRandom *random; /* 0x00604950 */
    PharaohProjectileCreateContext *projectiles;
    const uint8_t *water; /* 0x00ED4140 */
    const int32_t *map_base,*month; /* 0x00BCA2D8,0x0078D7C0 */
    int32_t *distance_dx,*distance_dy; /* 0x00D3B4FC,0x00D3B4F8 */
    int16_t *route_owners;
    int32_t (*find_target)(int32_t,int32_t); /* 4BCF40 */
    int32_t (*water_route)(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 51DC10 */
    void (*ram_live)(int32_t,int32_t *); /* 4AE2C0: adapter to normalized naval owner */
} PharaohEnemyWarshipAttackLive;
void pharaoh_enemy_warship_attack_live(const PharaohEnemyWarshipAttackLive *,int32_t,int32_t *); /* 004AE650 */
#endif
