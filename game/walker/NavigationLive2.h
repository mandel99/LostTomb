#pragma once
#include "building/TypeQueries.h"
#include "military/FormationRecord.h"
#include "walker/ModelTypes.h"
#include "walker/WalkerTypeProperties.h"
typedef struct WalkerNavigationLive2 {
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    BuildingRecord *buildings; /* 0x007999D8 */
    const uint8_t *marks; /* 0x00EBAB20 (0x004800B0) */
    const int32_t *origin,*width,*height; /* 0x00BCA2D8 0x00BCA2D0 0x00BCA2D4 */
    int32_t *resultTile,*resultX,*resultY; /* 0x00BC9768 0x00D3B4E4 0x00D3B4E0 */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    int32_t *bestDistance,*distanceX,*distanceY; /* 0x00BCD5EC 0x00D3B4FC 0x00D3B4F8 */
    const WalkerTypeProperties *models; /* 0x007090CC */
    void *userData;
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
} WalkerNavigationLive2;
int32_t WalkerFindRoamTile(WalkerNavigationLive2 *c,int32_t id); /*00497A30*/
int32_t WalkerFindNearestEnemyCandidate(WalkerNavigationLive2 *c,int32_t x,int32_t y,int32_t radius,int32_t id); /*004999E0*/
void WalkerUpdateBoatSpeed(WalkerNavigationLive2 *c,int32_t id,int32_t timed); /*004A5680*/
