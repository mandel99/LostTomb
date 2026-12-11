#ifndef PHARAOH_COMMERCE_STORAGE_SOURCE_H
#define PHARAOH_COMMERCE_STORAGE_SOURCE_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/map/native_leaf_queries.h"

/* Storage slot records, stride 0xC4, viewed from 0x007900BC so that slot i
   holds its building WORD at +0 (0x007900BC + i * 0xC4), the in-use BYTE at +4
   (the 0x007900C0 view used elsewhere) and per-resource states at +6. */
typedef struct PharaohStorageSourceSlot {
    int16_t building_id;
    uint8_t reserved_02[2];
    uint8_t in_use;
    uint8_t reserved_05;
    uint8_t resource_state[0x24];   /* 2 = not accepted/getting */
    uint8_t reserved_2a[6];
    int16_t accept_amount[36];
    int16_t get_amount[36];
    uint8_t reserved_c0[4];
} PharaohStorageSourceSlot;
_Static_assert(sizeof(PharaohStorageSourceSlot) == 0xc4 &&
    offsetof(PharaohStorageSourceSlot, in_use) == 4 &&
    offsetof(PharaohStorageSourceSlot, resource_state) == 6 &&
    offsetof(PharaohStorageSourceSlot, get_amount) == 0x78, "native storage slot view");

typedef struct PharaohStorageSourceContext {
    const PharaohBuildingTypeRecord *buildings;
    const PharaohStorageSourceSlot *slots;     /* 0x007900BC */
    const int32_t *slot_count;                 /* 0x0078D788 */
    const uint8_t *players;                    /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;
    const PharaohWaterTargetContext *distance; /* 0x0045DC50 */
    int32_t *result_x, *result_y;              /* 0x00D3B4E4/0x00D3B4E0 */
} PharaohStorageSourceContext;

/* Complete typed C translation of Pharaoh.exe 0x0045BB50: nearest yard or
   granary holding `resource` for `building_id`, result tile in result_x/y. */
int32_t pharaoh_storage_find_source(PharaohStorageSourceContext *c, int32_t building_id,
    int32_t resource, int8_t require_stock);

#endif
