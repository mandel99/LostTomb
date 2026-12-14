#include "runtime/FileExistsMediaFallback.h"

int32_t FileExistsWithMediaFallback(
    const FileExistsMediaFallbackContext *context,
    const char *filename)
{
    const FileSizeOperations *const operations =
        context->files->operations;
    int32_t fileHandle = operations->openFile(context->files->userData,
        filename, FileOpenFlagsNative8000);
    if (fileHandle >= 0) {
        (void)operations->closeFile(context->files->userData, fileHandle);
        return 1;
    }

    (void)FileChangeToMediaRoot(context->mediaRoot, filename);
    fileHandle = operations->openFile(context->files->userData, filename,
        FileOpenFlagsNative8000);
    if (fileHandle >= 0) {
        (void)operations->closeFile(context->files->userData, fileHandle);
    }

    FileDirectoryReset(context->directoryReset);
    return fileHandle >= 0;
}
