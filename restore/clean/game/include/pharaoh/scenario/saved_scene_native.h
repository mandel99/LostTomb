#ifndef PHARAOH_SCENARIO_SAVED_SCENE_NATIVE_H
#define PHARAOH_SCENARIO_SAVED_SCENE_NATIVE_H

#include <stdint.h>

#include "pharaoh/scenario/saved_scene_storage.h"

/* Native process address of each saved chunk: Pharaoh.exe descriptor table
   0x005E09A0 (stride 0x14: codec, address, element size, count, migrations),
   with entries 147..180 filled at startup by 0x004D1350. */
extern const uint32_t pharaoh_saved_scene_native_addresses[PHARAOH_SAVED_SCENE_CHUNKS];

/* Host binding helper: the live storage for `bytes` bytes of native global
   `address` when they lie inside one saved chunk, else NULL. Runtime-only
   globals are not serialized and must be owned by the host. */
void *pharaoh_saved_scene_native(const PharaohSavedSceneStorage *storage, uint32_t address,
    uint32_t bytes);

#endif
