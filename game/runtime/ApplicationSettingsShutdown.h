#pragma once

#include "runtime/FileWriting.h"
#include "runtime/SettingsIni.h"
#include "runtime/StatusLogFormat.h"

#include <stdint.h>

enum {
    MapInfoSettingsBytes = 0x54
};

/* The CRT releases of the shutdown: the first two allocations go back to
   the heap directly, the last two through free. */
typedef struct SettingsShutdownMemoryOperations {
    void (*heapFree)(void *allocation);                 /* 0x00561BDC */
    void (*free)(void *allocation);                      /* 0x00561A2B */
} SettingsShutdownMemoryOperations;

typedef struct ApplicationSettingsShutdownContext {
    const FileWriteContext *fileWriter;
    const SettingsFile *settingsFile;            /* 0x00E38E58 */
    const uint8_t *mapInfoFileBuffer;                 /* 0x00BCA2B8 */
    int32_t removedManmadesCount;                      /* 0x00F535BC */
    StatusLogFormatState *statusLogState;
    const StatusLogFormatOperations *statusLogOperations;
    const SettingsShutdownMemoryOperations *memoryOperations;
    const char *settingsFilename;                       /* 0x00579274 */
    const char *mapInfoFilename;                       /* 0x0057924C */
    const char *removedManmadesStatus;                 /* 0x0057925C */
    void *ownedAllocation1;                            /* 0x00E92E1C */
    void *ownedAllocation2;                            /* 0x00E36C80 */
    void **ownedAllocation3;                           /* 0x00E36C70 */
    void **ownedAllocation4;                           /* 0x00E36C74 */
} ApplicationSettingsShutdownContext;

/* Native 0x00414750: write Pharaoh.inf and Pharaohmap.inf, log the removed
   manmades and release the four allocations. The two trailing allocation
   slots are cleared after release; the first two retain their values. */
void ApplicationSettingsShutdown(
    const ApplicationSettingsShutdownContext *context);
