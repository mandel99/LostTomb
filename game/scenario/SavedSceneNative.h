#pragma once

#include <stdint.h>

#include "scenario/SavedSceneStorage.h"

/* Native process address of each saved chunk: Pharaoh.exe descriptor table
   0x005E09A0 (stride 0x14: codec, address, element size, count, migrations),
   with entries 147..180 filled at startup by 0x004D1350. */
extern const uint32_t savedSceneNativeAddresses[SavedSceneChunks];

/* A native address that no symbol names. The chunks carry their own native
   bases, so a range the original keeps contiguous may be split over several
   of them, and each cell has to be resolved on its own address. */
void *SavedSceneNativeAddress(const SavedSceneStorage *storage,
    uint32_t address, uint32_t bytes);
