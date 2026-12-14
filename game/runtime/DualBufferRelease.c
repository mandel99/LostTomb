#include "runtime/DualBufferRelease.h"
_Static_assert(sizeof(DualBuffer) == 0x14 &&
    offsetof(DualBuffer, first) == 4 && offsetof(DualBuffer, second) == 8 &&
    offsetof(DualBuffer, firstSize) == 0xc && offsetof(DualBuffer, secondSize) == 0x10,
    "native x86 buffer layout");
/* 0x004CBD70 */
void DualBufferRelease(CrtHeapAllocContext *heap, DualBuffer *buffer)
{
    if (buffer->first != NULL) {
        CrtFree(heap, buffer->first);
        buffer->first = NULL;
        buffer->firstSize = 0;
    }
    if (buffer->second != NULL) {
        CrtFree(heap, buffer->second);
        buffer->second = NULL;
        buffer->secondSize = 0;
    }
}
