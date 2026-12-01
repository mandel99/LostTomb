#include "pharaoh/runtime/dual_buffer_release.h"
_Static_assert(sizeof(PharaohDualBuffer) == 0x14 &&
    offsetof(PharaohDualBuffer, first) == 4 && offsetof(PharaohDualBuffer, second) == 8 &&
    offsetof(PharaohDualBuffer, first_size) == 0xc && offsetof(PharaohDualBuffer, second_size) == 0x10,
    "native x86 buffer layout");
/* 0x004CBD70 */
void pharaoh_dual_buffer_release(PharaohCrtHeapAllocContext *heap, PharaohDualBuffer *buffer)
{
    if (buffer->first != NULL) {
        pharaoh_crt_free(heap, buffer->first);
        buffer->first = NULL;
        buffer->first_size = 0;
    }
    if (buffer->second != NULL) {
        pharaoh_crt_free(heap, buffer->second);
        buffer->second = NULL;
        buffer->second_size = 0;
    }
}
