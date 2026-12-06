#ifndef PHARAOH_PLACEMENT_CONSTRUCT_LIVE_H
#define PHARAOH_PLACEMENT_CONSTRUCT_LIVE_H
#include <stddef.h>
#include <stdint.h>
#include "pharaoh/core/record_geometry.h"
#include "pharaoh/runtime/crt_eh_vector.h"
#include "pharaoh/runtime/lifecycle_guard_live.h"

typedef struct PharaohPlacementBaseLive {
    uint32_t vtable_word; /* native pointer value, not dereferenced here */
    uint32_t projection_count, native_08;
    PharaohProjectionRecord projection;
    uint32_t names[3]; /* native pointer words */
} PharaohPlacementBaseLive;
typedef struct PharaohPlacementHousesLive {
    PharaohPlacementBaseLive base;
    PharaohProjectionRecord projection[2];
    uint32_t names[10];
} PharaohPlacementHousesLive;
_Static_assert(sizeof(PharaohPlacementBaseLive)==0x4c, "base size");
_Static_assert(offsetof(PharaohPlacementBaseLive,projection)==0xc, "base record");
_Static_assert(offsetof(PharaohPlacementBaseLive,names)==0x40, "base names");
_Static_assert(offsetof(PharaohPlacementHousesLive,projection)==0x4c, "house records");
_Static_assert(offsetof(PharaohPlacementHousesLive,names)==0xb4, "house names");
_Static_assert(sizeof(PharaohPlacementHousesLive)==0xdc, "house object size");

typedef struct PharaohPlacementConstructLive {
    const PharaohCrtEhVectorHost *vector;
    const PharaohLifecycleGuardLive *guard;
    uint32_t base_vtable; /* 0x0056F698 */
    uint32_t house_vtable; /* 0x0056F6E8 */
    uint32_t base_names[3]; /* 0x005E4578, 0x005E456C, 0x005E4560 */
    uint32_t house_names[10]; /* 0x005E4934 through 0x005E48C8, descending by 12 */
    /* The native rectangle constructor initializes only words 0..3 of a
       52-byte temporary, then copies ALL words. Caller supplies captured
       stack residue for the other nine words, separately for both frames.
       Do not invent zeroes. The two derived copies reuse the same temporary. */
    uint32_t base_stack_tail[9];
    uint32_t house_stack_tail[9];
} PharaohPlacementConstructLive;
PharaohPlacementBaseLive *pharaoh_placement_base_construct_live(
    const PharaohPlacementConstructLive *c, PharaohPlacementBaseLive *object); /* 0x004E5210 */
PharaohPlacementHousesLive *pharaoh_placement_houses_construct_live(
    const PharaohPlacementConstructLive *c, PharaohPlacementHousesLive *object); /* 0x004E6400 */
#endif
