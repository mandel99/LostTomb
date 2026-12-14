#include "runtime/FileExists.h"

int32_t FileExists(const FileSizeContext *files,
                            const FileDirectoryResetContext *directory,
                            const char *filename)
{
    FileDirectoryReset(directory);

    const FileSizeOperations *const operations = files->operations;
    const int32_t fileHandle = operations->openFile(files->userData,
        filename, FileOpenFlagsNative8000);
    if (fileHandle < 0) {
        return 0;
    }

    (void)operations->closeFile(files->userData, fileHandle);
    return 1;
}
