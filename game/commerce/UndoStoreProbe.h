#pragma once

#include <stdint.h>

#include "ui/CityUndoLive.h"

/* Complete typed C translation of Pharaoh.exe 0x0045AAC0: count how much of
   `resource` the city could store anywhere (1,000,000 requested, count only).
   The native first argument is unused; EAX is the callee result. */
int32_t CityUndoProbeStoreCapacity(const CityUndoStorageContext *c,
    int32_t unused, int32_t resource);
