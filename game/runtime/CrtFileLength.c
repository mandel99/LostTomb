#include "runtime/CrtFileLength.h"

/* Complete typed translation of Pharaoh.exe 0x0056B1B6. */
int32_t CrtFileLength(CrtLowioState *state,
    uint32_t descriptor)
{
    if (descriptor < state->capacity) {
        volatile CrtLowioRecord *const record =
            state->blocks[descriptor >> 5] + (descriptor & 31u);

        if ((record->flags & 1u) != 0) {
            const uint32_t current = CrtSeekDescriptor(state,
                descriptor, 0, 1);
            uint32_t end;

            if (current == UINT32_MAX) return -1;
            end = CrtSeekDescriptor(state, descriptor, 0, 2);
            if (current != end)
                (void)CrtSeekDescriptor(state, descriptor,
                    (int32_t)current, 0);
            return (int32_t)end;
        }
    }

    *state->dosError = 0;
    *state->errorNumber = 9;
    return -1;
}
