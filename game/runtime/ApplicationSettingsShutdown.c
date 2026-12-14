#include "runtime/ApplicationSettingsShutdown.h"

void ApplicationSettingsShutdown(
    const ApplicationSettingsShutdownContext *context)
{
    (void)FileWriteAll(context->fileWriter,
        context->settingsFilename,
        context->settingsFile, (uint32_t)sizeof *context->settingsFile);
    (void)FileWriteAll(context->fileWriter,
        context->mapInfoFilename,
        context->mapInfoFileBuffer, MapInfoSettingsBytes);
    StatusLogFormat(context->removedManmadesStatus, NULL,
        (int32_t)((uint32_t)context->removedManmadesCount + UINT32_C(1)),
        context->statusLogState,
        context->statusLogOperations);

    if (context->ownedAllocation1 != NULL) {
        context->memoryOperations->heapFree(context->ownedAllocation1);
    }
    if (context->ownedAllocation2 != NULL) {
        context->memoryOperations->heapFree(context->ownedAllocation2);
    }
    if (*context->ownedAllocation3 != NULL) {
        context->memoryOperations->free(*context->ownedAllocation3);
        *context->ownedAllocation3 = NULL;
    }
    if (*context->ownedAllocation4 != NULL) {
        context->memoryOperations->free(*context->ownedAllocation4);
        *context->ownedAllocation4 = NULL;
    }
}
