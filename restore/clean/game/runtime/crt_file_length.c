#include "pharaoh/runtime/crt_file_length.h"

/* Complete typed translation of Pharaoh.exe 0x0056B1B6. */
int32_t pharaoh_crt_file_length(PharaohCrtLowioState *state,
    uint32_t descriptor)
{
    if (descriptor < state->capacity) {
        volatile PharaohCrtLowioRecord *const record =
            state->blocks[descriptor >> 5] + (descriptor & 31u);

        if ((record->flags & 1u) != 0) {
            const uint32_t current = pharaoh_crt_seek_descriptor(state,
                descriptor, 0, 1);
            uint32_t end;

            if (current == UINT32_MAX) return -1;
            end = pharaoh_crt_seek_descriptor(state, descriptor, 0, 2);
            if (current != end)
                (void)pharaoh_crt_seek_descriptor(state, descriptor,
                    (int32_t)current, 0);
            return (int32_t)end;
        }
    }

    *state->dos_error = 0;
    *state->error_number = 9;
    return -1;
}
