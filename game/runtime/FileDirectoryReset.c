#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <errno.h>
#include <stdint.h>

#include "runtime/FileDirectoryReset.h"
#include "runtime/CurrentDirectory.h"

static const char directoryResetErrorMessage[] =
    "ERR:CHD  not reserted is now";

enum {
    NativeDirectoryQueryBytes = 0x104,
    NativeDirectoryDetailBytes = 100,
    NativeDirectoryQueryLimit = 0x105
};

static void CaptureDirectoryDetail(CrtErrorState *crtErrorState,
                                     char *destination)
{
    char currentDirectory[NativeDirectoryQueryBytes];
    const DWORD pathLength = GetCurrentDirectoryA(
        NativeDirectoryQueryBytes, currentDirectory);
    if (pathLength == 0 ||
        pathLength + 1 >= NativeDirectoryQueryLimit) {
        return;
    }

    /* _getcwd 0x0056240F: ERANGE (0x22) for a short buffer, else the
       strcpy 0x00566750 up to the terminator the query wrote. */
    const uint32_t requiredBytes = pathLength + 1;
    if (requiredBytes > NativeDirectoryDetailBytes) {
        *crtErrorState->errnoValue = ERANGE;
        return;
    }

    for (uint32_t i = 0;; ++i) {
        destination[i] = currentDirectory[i];
        if (currentDirectory[i] == '\0') {
            break;
        }
    }
}

void FileDirectoryReset(
    const FileDirectoryResetContext *context)
{
    if (ApplicationSetCurrentDirectory(context->crtErrorState,
            context->startupDirectory) != 0) {
        CaptureDirectoryDetail(context->crtErrorState,
            context->currentDirectoryDetail);
        StatusLogFormat(directoryResetErrorMessage,
            context->currentDirectoryDetail, 0,
            context->statusLogState, context->statusLogOperations);
    }
}
