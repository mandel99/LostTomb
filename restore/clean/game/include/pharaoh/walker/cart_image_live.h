#ifndef PHARAOH_WALKER_CART_IMAGE_LIVE_H
#define PHARAOH_WALKER_CART_IMAGE_LIVE_H
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohCartImageGroup {
    int32_t base_image;
    int32_t native_04;
} PharaohCartImageGroup;
_Static_assert(sizeof(PharaohCartImageGroup)==8,"native image table stride");
typedef struct PharaohCartImageContext {
    PharaohWalkerQueryRecord *walkers;
    const PharaohCartImageGroup *groups; /* 0x00F55BB4 */
    const int32_t *default_image; /* 0x00F55F54 */
    const int32_t *special_image; /* 0x00F5603C */
} PharaohCartImageContext;
/* 0x0048B4A0 */
void pharaoh_walker_cart_image_live(const PharaohCartImageContext *c,int32_t walker_id);
#endif
