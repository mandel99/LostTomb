#ifndef PHARAOH_LARGE_CONSTRUCTION_LIVE_H
#define PHARAOH_LARGE_CONSTRUCTION_LIVE_H
#include "pharaoh/building/allocation.h"
#include "pharaoh/building/construction_support.h"
/* Receiver is the original byte layout, with virtual calls supplied by the host. */
typedef struct PharaohLargeConstructionContext {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint32_t *player; /* 0x00EAAC28 */
    const int32_t *map_origin; /* 0x00BCA2D8 */
    PharaohBuildingAllocationContext *allocation;
    PharaohConstructionSupportContext *support;
    PharaohMapBuildingUndo *undo;
    PharaohMapSurfaceContext *surface;
    void (*update_map)(void *user, void *receiver, int32_t id); /* vtable +0x18 */
    void *user;
} PharaohLargeConstructionContext;
void pharaoh_monument_construct_e5(PharaohLargeConstructionContext *,void *,int32_t,int32_t,int32_t,uint8_t); /* 0x00545C30 */
void pharaoh_monument_construct_ec(PharaohLargeConstructionContext *,void *,int32_t,int32_t,int32_t,uint8_t); /* 0x0054FBA0 */
void pharaoh_monument_construct_eb(PharaohLargeConstructionContext *,void *,int32_t,int32_t,int32_t,uint8_t); /* 0x00556480 */
void pharaoh_monument_construct_ea(PharaohLargeConstructionContext *,void *,int32_t,int32_t,int32_t,uint8_t); /* 0x00559130 */
#endif
