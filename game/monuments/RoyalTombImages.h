#pragma once
#include "monuments/ImageUpdates.h"
#include "monuments/BaseProgress.h"

typedef struct RoyalTombImageContext {
    MapSurfaceContext *surface;
    const WalkerQueryRecord *walkers;
    const int32_t *lastPart; /* tomb object +0x50 */
    const uint32_t *idle;     /* tomb object +0x54 */
    const int32_t *storedResources;   /* 0x00784E78: provisions delivered */
    const int32_t *requiredResources; /* 0x00784DE8 */
} RoyalTombImageContext;
enum RoyalTombImageClass {
    TombSmall,TombMedium,TombLarge,TombGrand
};
int32_t SmallRoyalTombChamberCount(void); /* 00545F60 */
int32_t MediumRoyalTombChamberCount(void); /* 00559460 */
int32_t LargeRoyalTombChamberCount(void); /* 005567B0 */
int32_t GrandRoyalTombChamberCount(void); /* 0054FED0 */
int32_t SmallRoyalTombPartCount(void); /* 00545F70 */
int32_t MediumRoyalTombPartCount(void); /* 00559470 */
int32_t LargeRoyalTombPartCount(void); /* 005567C0 */
int32_t GrandRoyalTombPartCount(void); /* 0054FEE0 */
uint32_t SmallRoyalTombQueryImage(RoyalTombImageContext *c,
    int32_t building,uint32_t *flags); /* 00545760 */
uint32_t MediumRoyalTombQueryImage(RoyalTombImageContext *c,
    int32_t building,uint32_t *flags); /* 00558C00 */
uint32_t LargeRoyalTombQueryImage(RoyalTombImageContext *c,
    int32_t building,uint32_t *flags); /* 00555EA0 */
uint32_t GrandRoyalTombQueryImage(RoyalTombImageContext *c,
    int32_t building,uint32_t *flags); /* 0054F490 */
/* Bind query and actual workers-idle descendants, preserving other userdata.
 * Both image contexts reference the same live idle DWORD, last-part and scene. */
void RoyalTombBindImageQuery(MonumentImageContext *images,
    enum RoyalTombImageClass kind,RoyalTombImageContext *query);
/* Concrete small/medium/large/grand receivers, native rotation slots4..7. */
void RotatedBindRoyalTombImages(RotatedBuildingOperations *ops,
    MonumentImageContext *const images[4],
    RoyalTombImageContext *const queries[4]);
