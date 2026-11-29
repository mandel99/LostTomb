/* MSVC 6 EH vector iterators linked into Pharaoh.exe. The native
   scope tables (0x005705F0, 0x00570600, 0x00570610) are expressed as
   C structured exception handling. */
#include "pharaoh/runtime/crt_eh_vector.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Complete typed translation of Pharaoh.exe 0x00561363 (__ehvec_dtor);
   its termination handler 0x005613CB is the __finally block. */
void pharaoh_crt_ehvec_dtor(const PharaohCrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, PharaohCrtElementCallback destroy, void *element_context)
{
    char *volatile cursor = (char *)array + size * (uint32_t)count;
    volatile int32_t remaining = count;
    volatile int32_t success = 0;

    __try {
        while (--remaining >= 0) {
            cursor -= size;
            destroy(element_context, cursor);
        }
        success = 1;
    } __finally {
        if (!success)
            pharaoh_crt_array_unwind(host, cursor, size, remaining, destroy, element_context);
    }
}

static int32_t array_unwind_filter(const PharaohCrtEhVectorHost *host, void *pointers)
{
    return host->array_unwind_filter(host->context, pointers);
}

/* Complete typed translation of Pharaoh.exe 0x005613E3 (__ArrayUnwind). */
void pharaoh_crt_array_unwind(const PharaohCrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, PharaohCrtElementCallback destroy, void *element_context)
{
    char *volatile cursor = (char *)array;
    volatile int32_t remaining = count;

    __try {
        while (--remaining >= 0) {
            cursor -= size;
            destroy(element_context, cursor);
        }
    } __except (array_unwind_filter(host, GetExceptionInformation())) {
    }
}

/* Complete typed translation of Pharaoh.exe 0x00561441 (__ehvec_ctor);
   its termination handler 0x005614AB is the __finally block. */
void pharaoh_crt_ehvec_ctor(const PharaohCrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, PharaohCrtElementCallback construct, PharaohCrtElementCallback destroy,
    void *element_context)
{
    char *volatile cursor = (char *)array;
    volatile int32_t built = 0;
    volatile int32_t success = 0;

    __try {
        for (built = 0; built < count; ++built) {
            construct(element_context, cursor);
            cursor += size;
        }
        success = 1;
    } __finally {
        if (!success)
            pharaoh_crt_array_unwind(host, cursor, size, built, destroy, element_context);
    }
}

static void destroy_sound_name_entry(void *context, void *element)
{
    pharaoh_sound_name_entry_destroy((PharaohSoundNameEntry *)element,
        (const PharaohSoundFileMemoryOperations *)context);
}

/* Complete typed translation of Pharaoh.exe 0x00560210 (vector deleting
   destructor; the element count is stored in the DWORD before the array). */
PharaohSoundNameEntry *pharaoh_sound_name_entry_vector_delete(
    const PharaohSoundNameEntryDeleteHost *host, PharaohSoundNameEntry *entry,
    uint32_t flags)
{
    if (!(flags & 2)) {
        pharaoh_sound_name_entry_destroy(entry, host->memory);
        if (flags & 1) host->release(host->context, entry);
        return entry;
    }
    {
        int32_t *const header = (int32_t *)entry - 1;
        pharaoh_crt_ehvec_dtor(host->vector, entry, sizeof(*entry), *header,
            destroy_sound_name_entry, (void *)host->memory);
        if (flags & 1) host->release(host->context, header);
        return (PharaohSoundNameEntry *)header;
    }
}
