#pragma once
#include <stdint.h>
#include "rendering/PreviewWrappers.h"
#include "runtime/CrtEhVector.h"
#include "runtime/LifecycleGuardLive.h"
#include "core/CrtRandom.h"
/* Object memory is a native x86 layout; required alignment is four bytes.
   Pass captured stack words 4..12 of the native projection temporary.
   The rectangle initializer writes only the first four words. */
typedef struct PreviewConstructLive {
    const PreviewBindings *base;
    const CrtEhVectorHost *vector;
    const LifecycleGuardLive *guard;
    CrtRandom *random; /* 0x00604950 */
    void (*destroyBase)(void *object); /* 0x00545FA0 */
    uint32_t vtableWord; /* native pointer value, not dereferenced */
    uint32_t temporaryTail[9];
} PreviewConstructLive;
/* 0x005567D0; object at least 0x3cd4 bytes, vtable 0x00570268. */
void *PreviewConstruct9eLive(const PreviewConstructLive *c,void *object);
/* 0x005430E0; object at least 0x4048 bytes, vtable 0x00570160. */
void *PreviewConstructA7Live(const PreviewConstructLive *c,void *object);
/* 0x0054FEF0; object at least 0xa7a4 bytes, vtable 0x00570228. */
void *PreviewConstruct1b5Live(const PreviewConstructLive *c,void *object);
/* 0x005480E0; object at least 0xc4bc bytes, vtable 0x005701E8. */
void *PreviewConstruct201Live(const PreviewConstructLive *c,void *object);
