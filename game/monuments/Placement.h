#pragma once
#include "monuments/ImageUpdates.h"
#include "monuments/Stages.h"

struct MonumentPlacementObject;
typedef uint8_t (*MonumentPlacementPredicate)(
    const struct MonumentPlacementObject *self,uint32_t terrain,int32_t part);
/* Logical views of actual native object members, not a replacement ABI frame.
 * parts points at the live self+offset listed beside each class entry.
 * specialPart points at self+50 for a royal tomb. predicate is the real
 * native vtable+10 operation translated to one of the complete C leaves. */
typedef struct MonumentPlacementObject {
    const MonumentImagePart *parts;
    const uint32_t *specialPart;
    MonumentPlacementPredicate predicate;
} MonumentPlacementObject;

typedef struct MonumentPlacementContext {
    const MapGridGeometry *geometry;
    const uint32_t *terrain;
    const int32_t *origin;    /* 0x00BCA2D8 */
    const int32_t *worldX;   /* 0x00BCA2E8 */
    const int32_t *worldY;   /* 0x00BCA2EC */
    uint32_t *currentTile;   /* 0x00BC9768 */
    const MapTileAreaOffset (*footprints)[6]; /* 0x005CC8C0, stride 8 */
} MonumentPlacementContext;

void MonumentPlacementBindSurface(MonumentPlacementContext *c,
    const MapSurfaceContext *surface,const int32_t *worldX,const int32_t *worldY);

/* Public results expose logical AL. Known native callers TEST AL; unobserved
 * upper EAX/flags and unresolved indirect consumers are not this API. */
uint8_t MonumentTileIsFree(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part);
uint8_t AbuSimbelTileIsFree(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part);
uint8_t RoyalTombTerrainAllowed(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part);
uint8_t LighthouseTileIsFree(const MonumentPlacementObject *self,
    uint32_t terrain,int32_t part);
uint8_t MonumentPlacementCheck(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell,
    const MonumentImagePart *pieces,int32_t count);
uint8_t RoyalTombPlacementCheck(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell,
    const MonumentImagePart *pieces,int32_t count);

/* Native00401400: actual descriptors self+4C, 16 rows. */
uint8_t AbuSimbelCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t AbuSimbelHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native0040D850: actual descriptors self+4C, 25 rows. */
uint8_t LibraryCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t LibraryHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native00416F70: actual descriptors self+4C, 9 rows. */
uint8_t CaesareumCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t CaesareumHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native004E65F0: actual descriptors self+4C, 2 rows. */
uint8_t MonumentBaseCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell); /* 0x004E52E0 */
uint8_t MonumentBaseHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress); /* 0x004E5320 */
uint8_t LighthouseCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t LighthouseHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native005456C0: actual descriptors self+1E5C, 167 rows. */
uint8_t SmallRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t SmallRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native0054F3F0: actual descriptors self+5C88, 513 rows. */
uint8_t GrandRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t GrandRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native00555E00: actual descriptors self+4EE0, 437 rows. */
uint8_t LargeRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t LargeRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);

/* Native00558B60: actual descriptors self+1CBC, 158 rows. */
uint8_t MediumRoyalTombCanPlace(const MonumentPlacementContext *c,
    const MonumentPlacementObject *self,uint32_t cell);
uint8_t MediumRoyalTombHasIncomplete(void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    MonumentExistingProgress progress);
