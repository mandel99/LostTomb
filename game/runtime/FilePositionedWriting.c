#include "runtime/FilePositionedWriting.h"

static int32_t OpenForPositionedWrite(
    const FilePositionedWriteContext *context, const char *path)
{
    const FileWriteContext *const fileWriter = context->fileWriter;
    return fileWriter->operations->open(fileWriter->userData, path,
        FilePositionedWriteOpenFlags,
        FilePositionedWritePermissions);
}

static int32_t WriteAfterSeek(
    const FilePositionedWriteContext *context, int32_t descriptor,
    const void *buffer, int32_t byteCount, int32_t seekOffset,
    int32_t seekOrigin)
{
    if (context->operations->seek(context->fileWriter->userData,
            descriptor, seekOffset, seekOrigin) == -1) {
        return 0;
    }

    const FileWriteContext *const fileWriter = context->fileWriter;
    const int32_t result = fileWriter->operations->write(
        fileWriter->userData, descriptor, buffer, (uint32_t)byteCount);
    (void)fileWriter->operations->close(fileWriter->userData, descriptor);
    return result;
}

int32_t FileWritePart(
    const FilePositionedWriteContext *context, const char *path,
    const void *buffer, int32_t byteCount, int32_t offset)
{
    const int32_t descriptor = OpenForPositionedWrite(context, path);
    if (descriptor == -1) {
        return 0;
    }

    return WriteAfterSeek(context, descriptor, buffer, byteCount,
        offset, 0);
}

int32_t FileAppend(
    const FilePositionedWriteContext *context, const char *path,
    const void *buffer, int32_t byteCount)
{
    const int32_t descriptor = OpenForPositionedWrite(context, path);
    if (descriptor == -1) {
        return 0;
    }

    return WriteAfterSeek(context, descriptor, buffer, byteCount, 0,
        FileSeekFromEnd);
}
