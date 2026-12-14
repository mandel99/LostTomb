#pragma once
#include "building/Allocation.h"
#include "building/ConstructionSupport.h"
#include "monuments/MonumentObjects.h"
/* Receiver is the original byte layout, with virtual calls supplied by the host. */
typedef struct LargeConstructionContext {
    BuildingRecord *buildings; /* 0x007999D8 */
    const uint32_t *player; /* 0x00EAAC28 */
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    BuildingAllocationContext *allocation;
    ConstructionSupportContext *support;
    MapBuildingUndo *undo;
    MapSurfaceContext *surface;
    void (*updateMap)(void *user, void *receiver, int32_t id); /* vtable +0x18 */
    void *user;
} LargeConstructionContext;
void MonumentConstructSmallRoyalTomb(LargeConstructionContext *c,void *receiver,int32_t x,int32_t y,int32_t buildingId,uint8_t skipRegister); /* 0x00545C30 */
void MonumentConstructGrandRoyalTomb(LargeConstructionContext *c,void *receiver,int32_t x,int32_t y,int32_t buildingId,uint8_t skipRegister); /* 0x0054FBA0 */
void MonumentConstructLargeRoyalTomb(LargeConstructionContext *c,void *receiver,int32_t x,int32_t y,int32_t buildingId,uint8_t skipRegister); /* 0x00556480 */
void MonumentConstructMediumRoyalTomb(LargeConstructionContext *c,void *receiver,int32_t x,int32_t y,int32_t buildingId,uint8_t skipRegister); /* 0x00559130 */
