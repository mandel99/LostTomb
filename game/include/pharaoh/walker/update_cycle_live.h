#ifndef PHARAOH_WALKER_UPDATE_CYCLE_LIVE_H
#define PHARAOH_WALKER_UPDATE_CYCLE_LIVE_H
#include "pharaoh/walker/contact.h"
#include "pharaoh/building/lifecycle.h"
#include "pharaoh/runtime/walker_action_profile.h"
/* One walker action of the native type-indexed table. */
typedef void (*PharaohWalkerUpdateAction)(void *user);
typedef struct PharaohWalkerUpdateCycleLive {
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int32_t *current_walker; /* 0x00D056F8 */
    uint32_t *active_count; /* 0x00D056F4 */
    PharaohWalkerActionProfileState *profile;
    PharaohLifecycleContext *lifecycle;
    void *user;
    const PharaohWalkerUpdateAction *actions; /* 0x005DC28C, native type-indexed dispatch */
} PharaohWalkerUpdateCycleLive;
void pharaoh_walker_update_cycle_live(const PharaohWalkerUpdateCycleLive *); /* 0x00489B70 */

typedef struct PharaohWalkerRouteTickLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    PharaohWalkerMovementRecord *movement; /* same backing as walkers */
    uint32_t *movement_scratch; /* 0x00BCD5E8 */
    const PharaohWalkerMotionContext *motion;
    void *user;
    void (*prepare)(void *,int32_t,int32_t); /* 0x004BAA10 */
    void (*route_start)(void *,int32_t); /* 0x004B2D20 */
    void (*route_step)(void *,int32_t); /* 0x004B33D0 */
    void (*route_direction)(void *,int32_t); /* 0x004B3530 */
} PharaohWalkerRouteTickLive;
void pharaoh_walker_route_ticks_live(const PharaohWalkerRouteTickLive *,int32_t,int32_t); /* 0x004B27E0 */
#endif
