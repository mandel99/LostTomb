#ifndef PHARAOH_PREVIEW_CONSTRUCT_LIVE_H
#define PHARAOH_PREVIEW_CONSTRUCT_LIVE_H
#include <stdint.h>
#include "pharaoh/rendering/preview_wrappers.h"
#include "pharaoh/runtime/crt_eh_vector.h"
#include "pharaoh/runtime/lifecycle_guard_live.h"
#include "pharaoh/core/crt_random.h"
/* Object memory is a native x86 layout; required alignment is four bytes.
   Pass captured stack words 4..12 of the native projection temporary.
   The rectangle initializer writes only the first four words. */
typedef struct PharaohPreviewConstructLive {
    const PharaohPreviewBindings *base;
    const PharaohCrtEhVectorHost *vector;
    const PharaohLifecycleGuardLive *guard;
    PharaohCrtRandom *random; /* 0x00604950 */
    void (*destroy_base)(void *object); /* 0x00545FA0 */
    uint32_t vtable_word; /* native pointer value, not dereferenced */
    uint32_t temporary_tail[9];
} PharaohPreviewConstructLive;
/* 0x005567D0; object at least 0x3cd4 bytes, vtable 0x00570268. */
void *pharaoh_preview_construct_9e_live(const PharaohPreviewConstructLive *c,void *object);
/* 0x005430E0; object at least 0x4048 bytes, vtable 0x00570160. */
void *pharaoh_preview_construct_a7_live(const PharaohPreviewConstructLive *c,void *object);
/* 0x0054FEF0; object at least 0xa7a4 bytes, vtable 0x00570228. */
void *pharaoh_preview_construct_1b5_live(const PharaohPreviewConstructLive *c,void *object);
/* 0x005480E0; object at least 0xc4bc bytes, vtable 0x005701E8. */
void *pharaoh_preview_construct_201_live(const PharaohPreviewConstructLive *c,void *object);
#endif
