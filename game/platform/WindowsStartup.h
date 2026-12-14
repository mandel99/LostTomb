#pragma once

#include "runtime/ApplicationShutdown.h"
#include "runtime/ApplicationWindowStartup.h"

void WindowsApplicationDirectoryOperationsInitialize(
    ApplicationDirectoryOperations *operations);

void WindowsApplicationWindowStartupOperationsInitialize(
    ApplicationWindowStartupOperations *operations,
    const ApplicationDirectoryOperations *directoryOperations,
    const GraphicsStartupOperations *graphicsOperations,
    const ApplicationWindowOperations *windowOperations);

/* Installs allocation and COM teardown. The game-owned normal-exit report is
   deliberately left for the startup host context. */
void WindowsApplicationShutdownOperationsBind(
    ApplicationShutdownOperations *operations);
