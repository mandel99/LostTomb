#include "runtime/CrtLowio.h"
#include "runtime/CrtErrorTranslation.h"

#include <stdint.h>
#include <windows.h>

/* Complete typed C translation of Pharaoh.exe 0x005662E3. */
uint32_t CrtSeekDescriptor(CrtLowioState *state,
    uint32_t descriptor, int32_t offset, uint32_t origin)
{
    if (descriptor < state->capacity) {
        CrtLowioRecord *volatile *const block =
            state->blocks + (descriptor >> 5);
        volatile CrtLowioRecord *record =
            *block + (descriptor & 31u);

        if ((record->flags & 1u) != 0u) {
            const uint32_t handle = CrtGetOsHandle(state,
                descriptor);
            if (handle == UINT32_MAX) {
                *state->errorNumber = 9;
                return UINT32_MAX;
            }

            const DWORD position = SetFilePointer(
                (HANDLE)(uintptr_t)handle, (LONG)offset, NULL, origin);
            const DWORD win32Error = position == INVALID_SET_FILE_POINTER
                ? GetLastError() : 0u;
            if (win32Error != 0u) {
                CrtErrorState errorState = {
                    state->dosError, state->errorNumber
                };
                CrtErrorFromWin32(&errorState, win32Error);
                return UINT32_MAX;
            }

            record = *block + (descriptor & 31u);
            record->flags &= 0xfdu;
            return position;
        }
    }

    *state->dosError = 0;
    *state->errorNumber = 9;
    return UINT32_MAX;
}

int32_t CrtCloseDescriptor(CrtLowioState *state,
    uint32_t descriptor)
{
    uint32_t win32Error = 0;

    if (descriptor >= state->capacity) {
        *state->dosError = 0;
        *state->errorNumber = 9;
        return -1;
    }

    CrtLowioRecord *volatile *const block =
        state->blocks + (descriptor >> 5);
    volatile CrtLowioRecord *record = *block + (descriptor & 31u);
    if ((record->flags & 1u) == 0u) {
        *state->dosError = 0;
        *state->errorNumber = 9;
        return -1;
    }

    if (CrtGetOsHandle(state, descriptor) != UINT32_MAX) {
        uint32_t shared = 0;
        if (descriptor == 1u || descriptor == 2u) {
            const uint32_t stderrHandle = CrtGetOsHandle(state, 2u);
            const uint32_t stdoutHandle = CrtGetOsHandle(state, 1u);
            shared = stderrHandle == stdoutHandle;
        }
        if (shared == 0u) {
            const uint32_t handle = CrtGetOsHandle(state, descriptor);
            if (!CloseHandle((HANDLE)(uintptr_t)handle))
                win32Error = GetLastError();
        }
    }

    (void)CrtFreeOsHandle(state, descriptor);
    record = *block + (descriptor & 31u);
    record->flags = 0;
    if (win32Error != 0u) {
        CrtErrorState errorState = {
            state->dosError, state->errorNumber
        };
        CrtErrorFromWin32(&errorState, win32Error);
        return -1;
    }
    return 0;
}

uint32_t CrtGetOsHandle(
    CrtLowioState *state, uint32_t descriptor)
{
    if (descriptor < state->capacity) {
        const int32_t block = (int32_t)descriptor >> 5;
        CrtLowioRecord *record =
            state->blocks[block] + (descriptor & 31u);

        if ((record->flags & 1u) != 0u) return record->handle;
    }

    *state->dosError = 0;
    *state->errorNumber = 9;
    return UINT32_MAX;
}

/* Complete typed translation of Pharaoh.exe 0x005668D5. */
uint32_t CrtSetOsHandle(CrtLowioState *state,
    uint32_t descriptor, uint32_t handleBits)
{
    if (descriptor < state->capacity) {
        const uint32_t block = descriptor >> 5;
        const uint32_t slot = descriptor & 31u;
        CrtLowioRecord *record = state->blocks[block] + slot;

        if (record->handle == UINT32_MAX) {
            if (state->standardHandleMode == 1u && descriptor <= 2u) {
                (void)SetStdHandle(UINT32_C(0xfffffff6) - descriptor,
                    (HANDLE)(uintptr_t)handleBits);
            }
            record = state->blocks[block] + slot;
            record->handle = handleBits;
            return 0;
        }
    }

    *state->dosError = 0;
    *state->errorNumber = 9;
    return UINT32_MAX;
}

/* Complete typed translation of Pharaoh.exe 0x0056694C. */
uint32_t CrtFreeOsHandle(CrtLowioState *state,
    uint32_t descriptor)
{
    if (descriptor < state->capacity) {
        const uint32_t blockIndex = descriptor >> 5;
        const uint32_t slot = descriptor & 31u;
        CrtLowioRecord *volatile *const block =
            state->blocks + blockIndex;
        volatile CrtLowioRecord *record = *block + slot;

        if ((record->flags & 1u) != 0u && record->handle != UINT32_MAX) {
            if (state->standardHandleMode == 1u && descriptor <= 2u) {
                (void)SetStdHandle(UINT32_C(0xfffffff6) - descriptor,
                    (HANDLE)0);
            }
            record = *block + slot;
            record->handle = UINT32_MAX;
            return 0;
        }
    }

    *state->dosError = 0;
    *state->errorNumber = 9;
    return UINT32_MAX;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056B22E. */
uint32_t CrtStreamDescriptor(const CrtFileStream *stream)
{
    return stream->descriptor;
}
