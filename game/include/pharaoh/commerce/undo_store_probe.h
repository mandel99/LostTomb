#ifndef PHARAOH_COMMERCE_UNDO_STORE_PROBE_H
#define PHARAOH_COMMERCE_UNDO_STORE_PROBE_H

#include <stdint.h>

#include "pharaoh/ui/city_undo_live.h"

/* Complete typed C translation of Pharaoh.exe 0x0045AAC0: count how much of
   `resource` the city could store anywhere (1,000,000 requested, count only).
   The native first argument is unused; EAX is the callee result. */
int32_t pharaoh_city_undo_probe_store_capacity(const PharaohCityUndoStorageContext *c,
    int32_t unused, int32_t resource);

#endif
