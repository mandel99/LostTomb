#include "runtime/ApplicationWinmainRun.h"

#include <string.h>

static LONG StartupExceptionFilter(
    volatile int32_t exceptionFilterActive,
    const ApplicationMessageLoopContext *messageLoop)
{
    if (exceptionFilterActive != 0 && messageLoop != NULL &&
        messageLoop->window != NULL) {
        const HWND window = *messageLoop->window;
        if (window != NULL) {
            (void)ShowWindow(window, SW_MINIMIZE);
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

int32_t ApplicationWinmainRun(
    const ApplicationWinMainRunContext *context)
{
    volatile int32_t exceptionFilterActive = 0;
    ApplicationStartupPreparationContext startup = *context->startup;
    startup.nativeExceptionFilterActive = &exceptionFilterActive;

    __try {
        memset(context->entryResetWords, 0,
            ApplicationEntryResetWordCount *
                sizeof *context->entryResetWords);
        *startup.runtime->nativeMessageLoopState = 0;

        const ApplicationStartupPreparationResult startupResult =
            ApplicationStartupPrepareLoad(&startup);

        if (startupResult.status ==
                ApplicationStartupSettingsFailed ||
            startupResult.status == ApplicationStartupTextFailed ||
            startupResult.status == ApplicationStartupWindowFailed) {
            return 0;
        }

        int32_t exitCode = 0;
        if (startupResult.status == ApplicationStartupPrepared) {
            exitCode = ApplicationMessageLoopRun(
                context->messageLoop);
        }

        ApplicationGameShutdown(context->gameShutdown);
        ApplicationSettingsShutdown(context->settingsShutdown);
        ApplicationShutdownFinish(context->shutdown);
        return exitCode;
    } __except (StartupExceptionFilter(exceptionFilterActive,
                   context->messageLoop)) {
        /* The native filter always continues exception search. */
        return 0;
    }
}
