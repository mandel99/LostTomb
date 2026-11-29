/* CRT initializer tables, small-heap setup, pointer validation and codepages. */
#include "pharaoh/runtime/crt_startup_leaves.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    INITIAL_HEADERS_BYTES = 0x140,
    INITIAL_HEADER_CAPACITY = 0x10,
    CP_OEM_REQUEST = -2,
    CP_ANSI_REQUEST = -3,
    CP_LOCALE_REQUEST = -4
};

/* 0x005647A8: call every non-null entry in [begin, end). */
void pharaoh_crt_initterm(PharaohCrtInitializer *begin, PharaohCrtInitializer *end)
{
    for (; begin < end; ++begin) {
        if (*begin != NULL) {
            (*begin)();
        }
    }
}

/* 0x00565427: allocate the first 16 region headers (0x14 bytes each). */
int32_t pharaoh_crt_small_heap_init(PharaohCrtHeapAllocContext *c)
{
    PharaohCrtSmallHeapFreeContext *h = c->heap;
    void *headers = HeapAlloc((HANDLE)*h->process_heap_01266a7c, 0, INITIAL_HEADERS_BYTES);

    *h->dword_01266a78 = (uint32_t)(uintptr_t)headers;
    if (headers == NULL) {
        return 0;
    }
    *h->heap_state_list_01266a70 = NULL;
    *h->dword_01266a74 = 0;
    *h->word_01266a6c = (uint32_t)(uintptr_t)headers;
    *c->header_capacity = INITIAL_HEADER_CAPACITY;
    return 1;
}

/* 0x0056876F */
int32_t pharaoh_crt_validate_read(const void *pointer, uint32_t size)
{
    return IsBadReadPtr(pointer, size) == 0;
}

/* 0x0056878B */
int32_t pharaoh_crt_validate_write(void *pointer, uint32_t size)
{
    return IsBadWritePtr(pointer, size) == 0;
}

/* 0x005687A7 */
int32_t pharaoh_crt_validate_execute(void (*function)(void))
{
    return IsBadCodePtr((FARPROC)function) == 0;
}

/* 0x005699CA: resolve the OEM (-2), ANSI (-3) and locale (-4) codepage requests
   and record whether a system codepage was selected. */
int32_t pharaoh_crt_system_codepage(const PharaohCrtCodepageState *s, int32_t codepage)
{
    *s->use_system_codepage = 0;
    if (codepage == CP_OEM_REQUEST) {
        *s->use_system_codepage = 1;
        return (int32_t)GetOEMCP();
    }
    if (codepage == CP_ANSI_REQUEST) {
        *s->use_system_codepage = 1;
        return (int32_t)GetACP();
    }
    if (codepage == CP_LOCALE_REQUEST) {
        *s->use_system_codepage = 1;
        return *s->locale_codepage;
    }
    return codepage;
}
