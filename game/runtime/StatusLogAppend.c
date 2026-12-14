#include "runtime/StatusLogAppend.h"

enum {
    StatusLogOpenCreateTruncate = 0x8301,
    StatusLogOpenExisting = 0x8101,
    StatusLogPermissionMode = 0x0180,
    StatusLogSeekFromEnd = 2
};

static const char statusLogFilename[] = "status.txt";

void StatusLogAppend(StatusLogAppendState *state,
    const uint8_t *bytes, uint32_t byteCount,
    const StatusLogAppendOperations *operations)
{
    const uint32_t flags = state->statusFileInitialized == 0 ?
        StatusLogOpenCreateTruncate : StatusLogOpenExisting;
    const int32_t descriptor = operations->openFile(operations->userData,
        statusLogFilename, flags, StatusLogPermissionMode);

    if (descriptor == -1) {
        return;
    }

    if (state->statusFileInitialized != 0) {
        /* The native caller ignores seek failure and still attempts the write. */
        (void)operations->seekFile(operations->userData, descriptor, 0,
            StatusLogSeekFromEnd);
    }

    /* The native writes even an empty buffer (0x004CE8BB). */
    (void)operations->writeFile(operations->userData, descriptor,
        bytes, byteCount);
    (void)operations->flushFile(operations->userData, descriptor);
    (void)operations->closeFile(operations->userData, descriptor);
    state->statusFileInitialized = 1;
}
