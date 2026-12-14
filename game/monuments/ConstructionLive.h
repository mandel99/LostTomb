#pragma once
#include "building/Allocation.h"
#include "building/ConstructionSupport.h"
#include "monuments/ImageUpdates.h"
typedef struct MonumentConstructionLive {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    const uint32_t *player; /* 0x00EAAC28 */
    const MonumentImagePart *sunParts; /* 0x00601DD8, 100 parts */
    BuildingAllocationContext *allocation;
    ConstructionSupportContext *support;
    MonumentImageContext *image;
    MapBuildingUndo *undo;
    MapSurfaceContext *surface;
} MonumentConstructionLive;
typedef struct LighthouseConstructionReceiver {
    /* Normalized views of receiver +4C/+50/+54 and +80/+84/+88/+8C. */
    const int32_t *primaryDx,*primaryDy,*primarySize;
    const int32_t *secondaryDx,*secondaryDy,*secondarySize,*secondarySubtype;
    int32_t *state; /* +08 */
    void *userData;
    void (*updateMap)(void *,int32_t); /* virtual slot +18 */
} LighthouseConstructionReceiver;
void SunTempleConstructLive(MonumentConstructionLive *,int32_t,int32_t,int32_t); /*005417B0*/
void LighthouseConstructLive(MonumentConstructionLive *,LighthouseConstructionReceiver *,int32_t,int32_t,int32_t,uint8_t); /*004E6840*/
