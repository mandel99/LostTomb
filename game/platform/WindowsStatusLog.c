#define _CRT_SECURE_NO_WARNINGS
#include <io.h>
#include <string.h>

#include "platform/WindowsStatusLog.h"
#include "runtime/StatusLogTimestamp.h"

static int32_t OpenFile(void *userData, const char *path, uint32_t flags,
    uint32_t permissionMode)
{
    (void)userData;
    return _open(path, (int)flags, (int)permissionMode);
}

static uint32_t SeekFile(void *userData, int32_t descriptor,
    int32_t offset, uint32_t origin)
{
    (void)userData;
    return (uint32_t)_lseek(descriptor, offset, (int)origin);
}

static int32_t WriteFile(void *userData, int32_t descriptor,
    const void *bytes, uint32_t byteCount)
{
    (void)userData;
    return _write(descriptor, bytes, byteCount);
}

static int32_t FlushFile(void *userData, int32_t descriptor)
{
    (void)userData;
    return _commit(descriptor);
}

static int32_t CloseFile(void *userData, int32_t descriptor)
{
    (void)userData;
    return _close(descriptor);
}

void WindowsStatusLogAppendOperationsInitialize(
    StatusLogAppendOperations *operations)
{
    memset(operations, 0, sizeof(*operations));
    operations->openFile = OpenFile;
    operations->seekFile = SeekFile;
    operations->writeFile = WriteFile;
    operations->flushFile = FlushFile;
    operations->closeFile = CloseFile;
}

void WindowsStatusLogFormatOperationsInitialize(
    StatusLogFormatOperations *operations,
    const StatusLogAppendOperations *appendOperations)
{
    memset(operations, 0, sizeof(*operations));
    operations->refreshTimestampText =
        StatusLogRefreshTimestampText;
    operations->appendOperations = appendOperations;
}
