#pragma once

#include <stdint.h>

#include "runtime/SoundFileTable.h"

/* Element constructor/destructor; the native targets are __thiscall. */
typedef void (*CrtElementCallback)(void *context, void *element);
/* __ArrayUnwindFilter 0x00563C7F over the native EXCEPTION_POINTERS. */
typedef int32_t (*CrtUnwindFilter)(void *context, void *exceptionPointers);

typedef struct CrtEhVectorHost {
    void *context;
    CrtUnwindFilter arrayUnwindFilter;   /* 0x00563C7F */
} CrtEhVectorHost;

void CrtEhvecDtor(const CrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, CrtElementCallback destroy, void *elementContext);        /* 0x00561363 */
void CrtArrayUnwind(const CrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, CrtElementCallback destroy, void *elementContext);        /* 0x005613E3 */
void CrtEhvecCtor(const CrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, CrtElementCallback construct, CrtElementCallback destroy,
    void *elementContext);                                                           /* 0x00561441 */

typedef struct SoundNameEntryDeleteHost {
    const CrtEhVectorHost *vector;
    const SoundFileMemoryOperations *memory;
    void (*release)(void *context, void *pointer);                                    /* 0x00561A2B */
    void *context;
} SoundNameEntryDeleteHost;

SoundNameEntry *SoundNameEntryVectorDelete(
    const SoundNameEntryDeleteHost *host, SoundNameEntry *entry,
    uint32_t flags);                                                                  /* 0x00560210 */
