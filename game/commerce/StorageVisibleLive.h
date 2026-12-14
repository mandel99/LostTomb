#pragma once
#include "commerce/StorageQueries.h"
typedef struct StorageVisibleContext {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const volatile int32_t *selectedBuilding; /* 0x00EADD6C */
    const volatile int32_t *displayMode; /* 0x00E38E68 */
    const volatile int32_t *resourceCount; /* 0x00F53E6C */
    const volatile uint32_t *resources; /* 0x00F53E70 */
    const volatile int32_t *otherCount; /* 0x00F53DD8 */
} StorageVisibleContext;
int32_t StorageVisibleResourceCount(const StorageVisibleContext *c); /* 0x005027B0 */
