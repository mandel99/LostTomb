/* MSVC 6 EH vector iterators linked into Pharaoh.exe. The native
   scope tables (0x005705F0, 0x00570600, 0x00570610) are expressed as
   C structured exception handling. */
#include "runtime/CrtEhVector.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Complete typed translation of Pharaoh.exe 0x00561363 (__ehvec_dtor);
   its termination handler 0x005613CB is the __finally block. */
void CrtEhvecDtor(const CrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, CrtElementCallback destroy, void *elementContext)
{
    char *volatile cursor = (char *)array + size * (uint32_t)count;
    volatile int32_t remaining = count;
    volatile int32_t success = 0;

    __try {
        while (--remaining >= 0) {
            cursor -= size;
            destroy(elementContext, cursor);
        }
        success = 1;
    } __finally {
        if (!success)
            CrtArrayUnwind(host, cursor, size, remaining, destroy, elementContext);
    }
}

static int32_t ArrayUnwindFilter(const CrtEhVectorHost *host, void *pointers)
{
    return host->arrayUnwindFilter(host->context, pointers);
}

/* Complete typed translation of Pharaoh.exe 0x005613E3 (__ArrayUnwind). */
void CrtArrayUnwind(const CrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, CrtElementCallback destroy, void *elementContext)
{
    char *volatile cursor = (char *)array;
    volatile int32_t remaining = count;

    __try {
        while (--remaining >= 0) {
            cursor -= size;
            destroy(elementContext, cursor);
        }
    } __except (ArrayUnwindFilter(host, GetExceptionInformation())) {
    }
}

/* Complete typed translation of Pharaoh.exe 0x00561441 (__ehvec_ctor);
   its termination handler 0x005614AB is the __finally block. */
void CrtEhvecCtor(const CrtEhVectorHost *host, void *array, uint32_t size,
    int32_t count, CrtElementCallback construct, CrtElementCallback destroy,
    void *elementContext)
{
    char *volatile cursor = (char *)array;
    volatile int32_t built = 0;
    volatile int32_t success = 0;

    __try {
        for (built = 0; built < count; ++built) {
            construct(elementContext, cursor);
            cursor += size;
        }
        success = 1;
    } __finally {
        if (!success)
            CrtArrayUnwind(host, cursor, size, built, destroy, elementContext);
    }
}

static void DestroySoundNameEntry(void *context, void *element)
{
    SoundNameEntryDestroy((SoundNameEntry *)element,
        (const SoundFileMemoryOperations *)context);
}

/* Complete typed translation of Pharaoh.exe 0x00560210 (vector deleting
   destructor; the element count is stored in the DWORD before the array). */
SoundNameEntry *SoundNameEntryVectorDelete(
    const SoundNameEntryDeleteHost *host, SoundNameEntry *entry,
    uint32_t flags)
{
    if (!(flags & 2)) {
        SoundNameEntryDestroy(entry, host->memory);
        if (flags & 1) host->release(host->context, entry);
        return entry;
    }
    {
        int32_t *const header = (int32_t *)entry - 1;
        CrtEhvecDtor(host->vector, entry, sizeof(*entry), *header,
            DestroySoundNameEntry, (void *)host->memory);
        if (flags & 1) host->release(host->context, header);
        return (SoundNameEntry *)header;
    }
}
