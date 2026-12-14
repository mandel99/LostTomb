#pragma once
#include "walker/RecordQueries.h"
typedef struct CartImageGroup {
    int32_t baseImage;
    int32_t native04;
} CartImageGroup;
_Static_assert(sizeof(CartImageGroup)==8,"native image table stride");
typedef struct CartImageContext {
    WalkerQueryRecord *walkers;
    const CartImageGroup *groups; /* 0x00F55BB4 */
    const int32_t *defaultImage; /* 0x00F55F54 */
    const int32_t *specialImage; /* 0x00F5603C */
} CartImageContext;
/* 0x0048B4A0 */
void WalkerCartImageLive(const CartImageContext *c,int32_t walkerId);
