#pragma once

#include "runtime/ApplicationGameShutdown.h"
#include "runtime/ApplicationMessageLoop.h"
#include "runtime/ApplicationSettingsShutdown.h"
#include "runtime/ApplicationShutdown.h"
#include "runtime/ApplicationStartupPrepare.h"

enum {
    ApplicationEntryResetWordCount = 0x44
};

typedef struct ApplicationWinMainRunContext {
    /* The native entry clears this contiguous block of DWORD state before
       configuration; individual globals are not yet semantically named. */
    uint32_t *entryResetWords;
    const ApplicationStartupPreparationContext *startup;
    const ApplicationMessageLoopContext *messageLoop;
    const ApplicationGameShutdownContext *gameShutdown;
    const ApplicationSettingsShutdownContext *settingsShutdown;
    const ApplicationShutdownContext *shutdown;
} ApplicationWinMainRunContext;

/* Composes the known normal startup, message loop, and cleanup order from
   WinMain. The original SEH cleanup path and host context construction remain
   outside this owner. */
int32_t ApplicationWinmainRun(
    const ApplicationWinMainRunContext *context);
