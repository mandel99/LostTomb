#include "runtime/FileWriting.h"

int32_t FileWriteAll(const FileWriteContext *context,
                               const char *path, const void *buffer,
                               uint32_t byteCount)
{
    const FileWriteOperations *const operations =
        context->operations;
    const int32_t descriptor = operations->open(context->userData, path,
        FileWriteOpenFlags, FileWritePermissions);

    if (descriptor == -1) {
        return 0;
    }

    (void)operations->write(context->userData, descriptor, buffer,
        byteCount);
    (void)operations->close(context->userData, descriptor);
    return 1;
}
