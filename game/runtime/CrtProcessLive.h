#pragma once
#include "runtime/CrtStartupLeaves.h"
#include "runtime/CrtMultibyte.h"

typedef struct CrtExitContext {
    volatile uint32_t *exitStarted; /* 0x01266478 */
    volatile uint32_t *cleanupStarted; /* 0x01266474 */
    volatile uint8_t *returnFlag; /* 0x01266470 */
    CrtInitializer *volatile *onexitBegin; /* 0x01266A8C */
    CrtInitializer *volatile *onexitEnd; /* 0x01266A88 */
    CrtInitializer *preTerminators; /* 0x00576098, 2 entries */
    CrtInitializer *terminators; /* 0x005760A4, 2 entries */
    void *userData;
    void *(*getCurrentProcess)(void *); /* GetCurrentProcess, IAT 0x0056F0AC */
    int32_t (*terminateProcess)(void *,void *,uint32_t); /* TerminateProcess, IAT 0x0056F0B4 */
    void (*exitProcess)(void *,uint32_t); /* ExitProcess, IAT 0x0056F0A0 */
} CrtExitContext;
void CrtCleanupAndExit(const CrtExitContext *c,
    uint32_t exitCode, int32_t quick, int32_t returnToCaller); /* 0x0056470F */

typedef struct CrtArgumentsContext {
    const volatile uint32_t *multibyteInitialized; /* 0x01266A84 */
    const CrtMultibyteState *multibyte;
    uint8_t *moduleName; /* 0x01266598, 260 bytes */
    const uint8_t *volatile *commandLine; /* 0x01267AA4 */
    uint8_t *volatile *programName; /* 0x01266468 */
    char **volatile *argumentVector; /* 0x01266450 */
    volatile int32_t *argumentCount; /* 0x0126644C */
    CrtHeapAllocContext *heap;
    void *userData;
    void (*initializeMultibyte)(void *); /* 0x00569BF5 */
    uint32_t (*getModuleFilename)(void *,void *,uint8_t *,uint32_t); /* GetModuleFileNameA, IAT 0x0056F114 */
    void (*fatalError)(void *,int32_t); /* 0x005630E0 */
} CrtArgumentsContext;
void CrtInitializeArguments(const CrtArgumentsContext *c); /* 0x00567A4D */
