#ifndef PHARAOH_RUNTIME_CRT_EH_VECTOR_H
#define PHARAOH_RUNTIME_CRT_EH_VECTOR_H

#include <stdint.h>

#include "pharaoh/runtime/sound_file_table.h"

/* Element constructor/destructor; the native targets are __thiscall. */
typedef void (*PharaohCrtElementCallback)(void *context, void *element);
/* __ArrayUnwindFilter 0x00563C7F over the native EXCEPTION_POINTERS. */
typedef int32_t (*PharaohCrtUnwindFilter)(void *context, void *exception_pointers);

typedef struct PharaohCrtEhVectorHost {
    void *context;
    PharaohCrtUnwindFilter array_unwind_filter;   /* 0x00563C7F */
} PharaohCrtEhVectorHost;

void pharaoh_crt_ehvec_dtor(const PharaohCrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, PharaohCrtElementCallback destroy, void *element_context);        /* 0x00561363 */
void pharaoh_crt_array_unwind(const PharaohCrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, PharaohCrtElementCallback destroy, void *element_context);        /* 0x005613E3 */
void pharaoh_crt_ehvec_ctor(const PharaohCrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, PharaohCrtElementCallback construct, PharaohCrtElementCallback destroy,
    void *element_context);                                                           /* 0x00561441 */

typedef struct PharaohSoundNameEntryDeleteHost {
    const PharaohCrtEhVectorHost *vector;
    const PharaohSoundFileMemoryOperations *memory;
    void (*release)(void *context, void *pointer);                                    /* 0x00561A2B */
    void *context;
} PharaohSoundNameEntryDeleteHost;

PharaohSoundNameEntry *pharaoh_sound_name_entry_vector_delete(
    const PharaohSoundNameEntryDeleteHost *host, PharaohSoundNameEntry *entry,
    uint32_t flags);                                                                  /* 0x00560210 */

#endif
