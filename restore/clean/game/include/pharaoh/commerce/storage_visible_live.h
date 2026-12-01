#ifndef PHARAOH_COMMERCE_STORAGE_VISIBLE_LIVE_H
#define PHARAOH_COMMERCE_STORAGE_VISIBLE_LIVE_H
#include "pharaoh/commerce/storage_queries.h"
typedef struct PharaohStorageVisibleContext {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const volatile int32_t *selected_building; /* 0x00EADD6C */
    const volatile int32_t *display_mode; /* 0x00E38E68 */
    const volatile int32_t *resource_count; /* 0x00F53E6C */
    const volatile uint32_t *resources; /* 0x00F53E70 */
    const volatile int32_t *other_count; /* 0x00F53DD8 */
} PharaohStorageVisibleContext;
int32_t pharaoh_storage_visible_resource_count(const PharaohStorageVisibleContext *c); /* 0x005027B0 */
#endif
