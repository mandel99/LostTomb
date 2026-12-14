#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>

#include <stdlib.h>
#include <string.h>

#include "platform/WindowsStartup.h"

static uint32_t HostGetCurrentDirectory(void *userData,
    uint32_t bufferCapacity, char *buffer)
{
    (void)userData;
    return GetCurrentDirectoryA(bufferCapacity, buffer);
}

static int32_t HostCoInitialize(void *userData, void *reserved)
{
    (void)userData;
    return (int32_t)CoInitialize(reserved);
}

static VideoPlayer *AllocateVideoPlayer(void *userData,
    uint32_t nativeByteCount)
{
    (void)userData;
    return (VideoPlayer *)malloc(nativeByteCount);
}

static void ReleaseVideoPlayerStorage(void *userData,
    VideoPlayer *player)
{
    (void)userData;
    free(player);
}

static void HostCoUninitialize(void *userData)
{
    (void)userData;
    CoUninitialize();
}

void WindowsApplicationDirectoryOperationsInitialize(
    ApplicationDirectoryOperations *operations)
{
    memset(operations, 0, sizeof(*operations));
    operations->getCurrentDirectory = HostGetCurrentDirectory;
}

void WindowsApplicationWindowStartupOperationsInitialize(
    ApplicationWindowStartupOperations *operations,
    const ApplicationDirectoryOperations *directoryOperations,
    const GraphicsStartupOperations *graphicsOperations,
    const ApplicationWindowOperations *windowOperations)
{
    memset(operations, 0, sizeof(*operations));
    operations->directoryOperations = directoryOperations;
    operations->graphicsOperations = graphicsOperations;
    operations->windowOperations = windowOperations;
    operations->coInitialize = HostCoInitialize;
    operations->allocateVideoPlayer = AllocateVideoPlayer;
}

void WindowsApplicationShutdownOperationsBind(
    ApplicationShutdownOperations *operations)
{
    operations->releaseVideoPlayerStorage = ReleaseVideoPlayerStorage;
    operations->coUninitialize = HostCoUninitialize;
}
