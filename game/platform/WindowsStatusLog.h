#pragma once

#include "runtime/StatusLogAppend.h"
#include "runtime/StatusLogFormat.h"

void WindowsStatusLogAppendOperationsInitialize(
    StatusLogAppendOperations *operations);

void WindowsStatusLogFormatOperationsInitialize(
    StatusLogFormatOperations *operations,
    const StatusLogAppendOperations *appendOperations);
