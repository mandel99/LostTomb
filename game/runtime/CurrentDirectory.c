#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <ctype.h>
#include <stdint.h>

#include "runtime/CurrentDirectory.h"

enum { NativeCurrentDirectoryBufferBytes = 0x105 };

/* Complete C translation of Pharaoh.exe 0x0056B2DD (_chdir). */
int32_t ApplicationSetCurrentDirectory(CrtErrorState *crtErrorState,
                                      const char *directory)
{
    char currentDirectory[NativeCurrentDirectoryBufferBytes];

    if (SetCurrentDirectoryA(directory) == 0) {
        goto recordError;
    }
    if (GetCurrentDirectoryA(NativeCurrentDirectoryBufferBytes,
            currentDirectory) == 0) {
        goto recordError;
    }

    if (((currentDirectory[0] != '\\') && (currentDirectory[0] != '/')) ||
        currentDirectory[0] != currentDirectory[1]) {
        /* The native builds "=X:" with the CRT _mbctoupper 0x0056B363,
           which maps a single byte through the multibyte case table. */
        char driveEnvironmentName[4];
        driveEnvironmentName[0] = '=';
        driveEnvironmentName[1] = (char)toupper(
            (unsigned char)currentDirectory[0]);
        driveEnvironmentName[2] = ':';
        driveEnvironmentName[3] = '\0';
        if (SetEnvironmentVariableA(driveEnvironmentName,
                currentDirectory) == 0) {
            goto recordError;
        }
    }

    return 0;

recordError:
    CrtErrorFromWin32(crtErrorState, GetLastError());
    return -1;
}
