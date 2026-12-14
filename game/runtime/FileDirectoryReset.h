#pragma once

#include "runtime/CrtErrorTranslation.h"
#include "runtime/StatusLogFormat.h"

typedef struct FileDirectoryResetContext {
    const char *startupDirectory;          /* 0x00E36B94 */
    CrtErrorState *crtErrorState;
    char *currentDirectoryDetail;         /* 0x00E36E84 */
    StatusLogFormatState *statusLogState;
    const StatusLogFormatOperations *statusLogOperations;
} FileDirectoryResetContext;

/* Native entry 0x004CE2D0. The saved directory, detail buffer, and status-log
   state must persist like their original process-global counterparts. */
void FileDirectoryReset(
    const FileDirectoryResetContext *context);
