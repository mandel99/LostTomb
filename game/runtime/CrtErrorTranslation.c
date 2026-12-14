#include "runtime/CrtErrorTranslation.h"

#include <errno.h>
#include <stddef.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

typedef struct Win32ErrnoMapping {
    uint32_t win32Error;
    int32_t errnoValue;
} Win32ErrnoMapping;

static const Win32ErrnoMapping win32ErrnoMappings[] = {
    { 1, 22 }, { 2, 2 }, { 3, 2 }, { 4, 24 }, { 5, 13 },
    { 6, 9 }, { 7, 12 }, { 8, 12 }, { 9, 12 }, { 10, 7 },
    { 11, 8 }, { 12, 22 }, { 13, 22 }, { 15, 2 }, { 16, 13 },
    { 17, 18 }, { 18, 2 }, { 33, 13 }, { 53, 2 }, { 65, 13 },
    { 67, 2 }, { 80, 17 }, { 82, 13 }, { 83, 13 }, { 87, 22 },
    { 89, 11 }, { 108, 13 }, { 109, 32 }, { 112, 28 }, { 114, 9 },
    { 6, 22 }, { 128, 10 }, { 129, 10 }, { 130, 9 }, { 131, 22 },
    { 132, 13 }, { 145, 41 }, { 158, 13 }, { 161, 2 }, { 164, 11 },
    { 167, 13 }, { 183, 17 }, { 206, 2 }, { 215, 11 }, { 1816, 12 }
};

void CrtErrorFromWin32(CrtErrorState *state,
                                  uint32_t win32Error)
{
    *state->dosError = win32Error;

    for (size_t index = 0;
         index < sizeof win32ErrnoMappings / sizeof win32ErrnoMappings[0];
         ++index) {
        if (win32Error == win32ErrnoMappings[index].win32Error) {
            *state->errnoValue = win32ErrnoMappings[index].errnoValue;
            return;
        }
    }

    if (win32Error > 0x12 && win32Error < 0x25) {
        *state->errnoValue = EACCES;
    } else if (win32Error >= 0xbc && win32Error <= 0xca) {
        *state->errnoValue = ENOEXEC;
    } else {
        *state->errnoValue = EINVAL;
    }
}

/* Complete typed translation of Pharaoh.exe 0x00562BB5. A failed delete
   whose GetLastError is zero still reports success, as the native does. */
int32_t CrtDeleteFile(CrtErrorState *state,
    const char *filename)
{
    const DWORD error = DeleteFileA(filename) != 0 ? 0u : GetLastError();
    if (error == 0u) return 0;
    CrtErrorFromWin32(state, error);
    return -1;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00568422. */
void CrtSetMathError(int32_t argument, int32_t *errorCode)
{
    if (argument == 1)
        *errorCode = 0x21;
    else if (argument > 1 && argument < 4)
        *errorCode = 0x22;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00560909. */
uint32_t CrtMathHookDisabled(void)
{
    return 0;
}
