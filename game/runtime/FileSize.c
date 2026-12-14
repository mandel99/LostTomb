#include "runtime/FileSize.h"

int32_t FileSize(const FileSizeContext *context,
                          const char *filename)
{
    const FileSizeOperations *const operations = context->operations;
    const int32_t fileHandle = operations->openFile(context->userData,
        filename, FileOpenFlagsNative8000);
    if (fileHandle == -1) {
        return 0;
    }

    const int32_t size = operations->getFileSize(context->userData,
        fileHandle);
    (void)operations->closeFile(context->userData, fileHandle);
    return size;
}
