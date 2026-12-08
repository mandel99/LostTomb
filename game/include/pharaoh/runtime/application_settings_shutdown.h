#ifndef PHARAOH_RUNTIME_APPLICATION_SETTINGS_SHUTDOWN_H
#define PHARAOH_RUNTIME_APPLICATION_SETTINGS_SHUTDOWN_H

#include "pharaoh/runtime/file_writing.h"
#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/runtime/status_log_format.h"

#include <stdint.h>

enum {
    PHARAOH_MAP_INFO_SETTINGS_BYTES = 0x54
};

/* The CRT releases of the shutdown: the first two allocations go back to
   the heap directly, the last two through free. */
typedef struct PharaohSettingsShutdownMemoryOperations {
    void (*heap_free)(void *allocation);                 /* 0x00561BDC */
    void (*free)(void *allocation);                      /* 0x00561A2B */
} PharaohSettingsShutdownMemoryOperations;

typedef struct PharaohApplicationSettingsShutdownContext {
    const PharaohFileWriteContext *file_writer;
    const PharaohSettingsFile *settings_file;            /* 0x00E38E58 */
    const uint8_t *map_info_file_buffer;                 /* 0x00BCA2B8 */
    int32_t removed_manmades_count;                      /* 0x00F535BC */
    PharaohStatusLogFormatState *status_log_state;
    const PharaohStatusLogFormatOperations *status_log_operations;
    const PharaohSettingsShutdownMemoryOperations *memory_operations;
    const char *settings_filename;                       /* 0x00579274 */
    const char *map_info_filename;                       /* 0x0057924C */
    const char *removed_manmades_status;                 /* 0x0057925C */
    void *owned_allocation_1;                            /* 0x00E92E1C */
    void *owned_allocation_2;                            /* 0x00E36C80 */
    void **owned_allocation_3;                           /* 0x00E36C70 */
    void **owned_allocation_4;                           /* 0x00E36C74 */
} PharaohApplicationSettingsShutdownContext;

/* Native 0x00414750: write Pharaoh.inf and Pharaohmap.inf, log the removed
   manmades and release the four allocations. The two trailing allocation
   slots are cleared after release; the first two retain their values. */
void pharaoh_application_settings_shutdown(
    const PharaohApplicationSettingsShutdownContext *context);

#endif
