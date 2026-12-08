#ifndef PHARAOH_RUNTIME_CRT_PROCESS_LIVE_H
#define PHARAOH_RUNTIME_CRT_PROCESS_LIVE_H
#include "pharaoh/runtime/crt_startup_leaves.h"
#include "pharaoh/runtime/crt_multibyte.h"

typedef struct PharaohCrtExitContext {
    volatile uint32_t *exit_started; /* 0x01266478 */
    volatile uint32_t *cleanup_started; /* 0x01266474 */
    volatile uint8_t *return_flag; /* 0x01266470 */
    PharaohCrtInitializer *volatile *onexit_begin; /* 0x01266A8C */
    PharaohCrtInitializer *volatile *onexit_end; /* 0x01266A88 */
    PharaohCrtInitializer *pre_terminators; /* 0x00576098, 2 entries */
    PharaohCrtInitializer *terminators; /* 0x005760A4, 2 entries */
    void *user_data;
    void *(*get_current_process)(void *); /* GetCurrentProcess, IAT 0x0056F0AC */
    int32_t (*terminate_process)(void *,void *,uint32_t); /* TerminateProcess, IAT 0x0056F0B4 */
    void (*exit_process)(void *,uint32_t); /* ExitProcess, IAT 0x0056F0A0 */
} PharaohCrtExitContext;
void pharaoh_crt_cleanup_and_exit(const PharaohCrtExitContext *c,
    uint32_t exit_code, int32_t quick, int32_t return_to_caller); /* 0x0056470F */

typedef struct PharaohCrtArgumentsContext {
    const volatile uint32_t *multibyte_initialized; /* 0x01266A84 */
    const PharaohCrtMultibyteState *multibyte;
    uint8_t *module_name; /* 0x01266598, 260 bytes */
    const uint8_t *volatile *command_line; /* 0x01267AA4 */
    uint8_t *volatile *program_name; /* 0x01266468 */
    char **volatile *argument_vector; /* 0x01266450 */
    volatile int32_t *argument_count; /* 0x0126644C */
    PharaohCrtHeapAllocContext *heap;
    void *user_data;
    void (*initialize_multibyte)(void *); /* 0x00569BF5 */
    uint32_t (*get_module_filename)(void *,void *,uint8_t *,uint32_t); /* GetModuleFileNameA, IAT 0x0056F114 */
    void (*fatal_error)(void *,int32_t); /* 0x005630E0 */
} PharaohCrtArgumentsContext;
void pharaoh_crt_initialize_arguments(const PharaohCrtArgumentsContext *c); /* 0x00567A4D */
#endif
