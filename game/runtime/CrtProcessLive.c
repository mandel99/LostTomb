#include "runtime/CrtProcessLive.h"

/* 0x0056470F */
void CrtCleanupAndExit(const CrtExitContext *c,
    uint32_t exitCode, int32_t quick, int32_t returnToCaller)
{
    if (*c->exitStarted == 1) {
        void *process = c->getCurrentProcess(c->userData);
        (void)c->terminateProcess(c->userData,process,exitCode);
    }
    *c->cleanupStarted = 1;
    *c->returnFlag = (uint8_t)returnToCaller;
    if (quick == 0) {
        CrtInitializer *begin = *c->onexitBegin;
        if (begin != NULL) {
            /* Address comparisons, not C pointer ordering between distinct arrays.
               Native re-reads the lower bound after every callback. */
            uintptr_t cursor = (uintptr_t)*c->onexitEnd - sizeof(CrtInitializer);
            while (cursor >= (uintptr_t)begin) {
                CrtInitializer f = *(CrtInitializer *)cursor;
                if (f != NULL) f();
                cursor -= sizeof(CrtInitializer);
                begin = *c->onexitBegin;
            }
        }
        CrtInitterm(c->preTerminators,c->preTerminators+2);
    }
    CrtInitterm(c->terminators,c->terminators+2);
    if (returnToCaller == 0) {
        *c->exitStarted = 1;
        c->exitProcess(c->userData,exitCode);
    }
}

/* 0x00567A4D */
void CrtInitializeArguments(const CrtArgumentsContext *c)
{
    int32_t count, characters;
    const uint8_t *source, *command;
    char **arguments;
    if (*c->multibyteInitialized == 0) c->initializeMultibyte(c->userData);
    (void)c->getModuleFilename(c->userData,NULL,c->moduleName,0x104);
    command = *c->commandLine;
    *c->programName = c->moduleName;
    source = *command == 0 ? c->moduleName : command;
    CrtParseCommandLine(c->multibyte,source,NULL,NULL,&count,&characters);
    /* Native PE32 layout: exactly four bytes per pointer. */
    arguments = CrtMalloc(c->heap,(uint32_t)characters+(uint32_t)count*4u);
    if (arguments == NULL) c->fatalError(c->userData,8);
    CrtParseCommandLine(c->multibyte,source,arguments,
        (uint8_t *)arguments+(uint32_t)count*4u,&count,&characters);
    *c->argumentVector = arguments;
    *c->argumentCount = (int32_t)((uint32_t)count-1u);
}
