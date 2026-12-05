#ifndef PHARAOH_COMMERCE_YARD_IMPORT_CAPACITY_H
#define PHARAOH_COMMERCE_YARD_IMPORT_CAPACITY_H

#include <stdint.h>

#include "pharaoh/ui/city_undo_live.h"

typedef struct PharaohYardImportContext {
    const PharaohBuildingTypeRecord *buildings;
    const PharaohBuildingStorageRecord *storages;   /* 0x007900B8, read by 0x0045B230 */
    const uint8_t *players;                         /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;                 /* 0x00EAAC28 */
    const int32_t *import_limits;                   /* 0x00775810, by resource */
} PharaohYardImportContext;

/* Complete typed C translation of Pharaoh.exe 0x004454D0: how many loads
   (of 100 units) of `resource` a storage yard can still import, limited by
   its free space (3200 minus the loads in its 8 parts), the trade quota
   (status 1: quota WORD +0x286E * 100) or the import limit, against the
   amount already traded this year (player DWORD +0x48F0). */
int32_t pharaoh_yard_import_capacity(const PharaohYardImportContext *c, int32_t yard,
    int32_t resource, int32_t amount);

#endif
