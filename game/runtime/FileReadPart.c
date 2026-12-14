#include "runtime/FileReadPart.h"

#include <string.h>

#include "runtime/FilePathHelpers.h"

enum {
    NativeFilePathRootPrefixBytes = 3,
    NativeFileReadOffsetOrigin = 0,
    NativeFileSecondaryPathBytes = 65,
    NativeFileSecondaryPrefixBytes = 4
};

static const char nativeFileSecondaryPrefix[] = "555\\";

static int32_t OpenWithMediaDriveRetry(
    const FileReadPartContext *context, const char *path)
{
    const FileSizeOperations *const operations =
        context->files->operations;
    const uint32_t flags = FileOpenFlagsNative8000;

    int32_t fileHandle = operations->openFile(context->files->userData,
        path, flags);
    if (fileHandle != -1) {
        return fileHandle;
    }

    char *const mediaPath = context->mediaPrefixedPath;
    mediaPath[0] = context->mediaRoot->mediaDriveLetter;
    mediaPath[NativeFilePathRootPrefixBytes] = '\0';
    const size_t pathBytes = strlen(path) + 1;
    memcpy(mediaPath + NativeFilePathRootPrefixBytes, path, pathBytes);

    fileHandle = operations->openFile(context->files->userData,
        mediaPath, flags);
    int32_t retryResult = 1;
    while (fileHandle == -1 && retryResult == 1) {
        retryResult = FileLoadRetryPrompt(
            context->retryTextSelection);
        fileHandle = operations->openFile(context->files->userData,
            mediaPath, flags);
    }
    return fileHandle;
}

static void ReadFromOpenFile(
    const FileReadPartContext *context, int32_t fileHandle,
    void *destination, uint32_t byteCount, int32_t offset,
    int32_t *readResult)
{
    if (context->operations->seekFile(context->userData, fileHandle,
            offset, NativeFileReadOffsetOrigin) != -1) {
        *readResult = context->operations->readFile(context->userData,
            fileHandle, destination, byteCount);
    }
}

static void ReadAndCloseIfOpen(
    const FileReadPartContext *context, int32_t fileHandle,
    void *destination, uint32_t byteCount, int32_t offset,
    int32_t *readResult)
{
    if (fileHandle == -1) {
        return;
    }

    ReadFromOpenFile(context, fileHandle, destination, byteCount,
        offset, readResult);
    (void)context->files->operations->closeFile(
        context->files->userData, fileHandle);
}

int32_t FileReadPart(const FileReadPartContext *context,
                               const char *path, void *destination,
                               int32_t byteCount, int32_t offset)
{
    int32_t readResult = 0;
    int32_t fileHandle = OpenWithMediaDriveRetry(context, path);
    ReadAndCloseIfOpen(context, fileHandle, destination,
        (uint32_t)byteCount, offset, &readResult);
    if (readResult > 0) {
        return readResult;
    }

    char secondaryPath[NativeFileSecondaryPathBytes];
    memset(secondaryPath, 0, sizeof secondaryPath);
    FilePathCaptureExtension(path,
        context->mediaRoot->pathState->extension);
    AsciiUppercaseInPlace(
        (uint8_t *)context->mediaRoot->pathState->extension);

    char *filenameDestination = secondaryPath;
    if (strcmp(context->mediaRoot->pathState->extension, "555") == 0) {
        memcpy(secondaryPath, nativeFileSecondaryPrefix,
            sizeof nativeFileSecondaryPrefix);
        filenameDestination += NativeFileSecondaryPrefixBytes;
    }
    const size_t pathBytes = strlen(path) + 1;
    memcpy(filenameDestination, path, pathBytes);

    fileHandle = context->files->operations->openFile(
        context->files->userData, secondaryPath,
        FileOpenFlagsNative8000);
    ReadAndCloseIfOpen(context, fileHandle, destination,
        (uint32_t)byteCount, offset, &readResult);
    if (readResult > 0) {
        return readResult;
    }

    (void)FileChangeToMediaRoot(context->mediaRoot,
        secondaryPath);
    fileHandle = context->files->operations->openFile(
        context->files->userData, secondaryPath,
        FileOpenFlagsNative8000);
    ReadAndCloseIfOpen(context, fileHandle, destination,
        (uint32_t)byteCount, offset, &readResult);
    FileDirectoryReset(context->directoryReset);
    return readResult;
}
