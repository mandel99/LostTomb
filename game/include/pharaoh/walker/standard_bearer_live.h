#ifndef PHARAOH_STANDARD_BEARER_LIVE_H
#define PHARAOH_STANDARD_BEARER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/legion_orders.h"

typedef struct PharaohStandardBearerLive {
    void *user_data;
    void (*detach_tile)(void *, int32_t walker); /* 0x004B5420 */
    void (*attach_tile)(void *, int32_t walker); /* 0x004B52F0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *grid_start; /* 0x00BCA2D8 */
    const int32_t *flag_image; /* 0x00F565CC */
    const int32_t *pole_image; /* 0x00F5680C */
    const PharaohNativeLegionRecord *formations; /* 0x00BCB9C8, stride 0x90 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohStandardBearerLive;
void pharaoh_walker_standard_bearer_action_live(const PharaohStandardBearerLive *c); /* 0x00490B50 */
#endif
