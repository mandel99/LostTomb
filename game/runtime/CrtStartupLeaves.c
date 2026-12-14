/* CRT initializer tables, small-heap setup, pointer validation and codepages. */
#include "runtime/CrtStartupLeaves.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    InitialHeadersBytes = 0x140,
    InitialHeaderCapacity = 0x10,
    CpOemRequest = -2,
    CpAnsiRequest = -3,
    CpLocaleRequest = -4
};

/* 0x005647A8: call every non-null entry in [begin, end). */
void CrtInitterm(CrtInitializer *begin, CrtInitializer *end)
{
    for (; begin < end; ++begin) {
        if (*begin != NULL) {
            (*begin)();
        }
    }
}

/* 0x00565427: allocate the first 16 region headers (0x14 bytes each). */
int32_t CrtSmallHeapInit(CrtHeapAllocContext *c)
{
    CrtSmallHeapFreeContext *h = c->heap;
    void *headers = HeapAlloc((HANDLE)*h->processHeap01266a7c, 0, InitialHeadersBytes);

    *h->dword01266a78 = (uint32_t)(uintptr_t)headers;
    if (headers == NULL) {
        return 0;
    }
    *h->heapStateList01266a70 = NULL;
    *h->dword01266a74 = 0;
    *h->word01266a6c = (uint32_t)(uintptr_t)headers;
    *c->headerCapacity = InitialHeaderCapacity;
    return 1;
}

/* 0x0056876F */
int32_t CrtValidateRead(const void *pointer, uint32_t size)
{
    return IsBadReadPtr(pointer, size) == 0;
}

/* 0x0056878B */
int32_t CrtValidateWrite(void *pointer, uint32_t size)
{
    return IsBadWritePtr(pointer, size) == 0;
}

/* 0x005687A7 */
int32_t CrtValidateExecute(void (*function)(void))
{
    return IsBadCodePtr((FARPROC)function) == 0;
}

/* 0x005699CA: resolve the OEM (-2), ANSI (-3) and locale (-4) codepage requests
   and record whether a system codepage was selected. */
int32_t CrtSystemCodepage(const CrtCodepageState *s, int32_t codepage)
{
    *s->useSystemCodepage = 0;
    if (codepage == CpOemRequest) {
        *s->useSystemCodepage = 1;
        return (int32_t)GetOEMCP();
    }
    if (codepage == CpAnsiRequest) {
        *s->useSystemCodepage = 1;
        return (int32_t)GetACP();
    }
    if (codepage == CpLocaleRequest) {
        *s->useSystemCodepage = 1;
        return *s->localeCodepage;
    }
    return codepage;
}
