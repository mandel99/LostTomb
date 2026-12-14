#pragma once
#include <stdint.h>
#include <stddef.h>
/* Exact STARTUPINFOA field order (x86); the native function initializes only flags. */
typedef struct StartupInfoLive {
    uint32_t cb;
    char *reserved,*desktop,*title;
    uint32_t x,y,xSize,ySize,xCountChars,yCountChars,fillAttribute,flags;
    uint16_t showWindow,reservedBytes;
    uint8_t *reserved2;
    void *stdInput,*stdOutput,*stdError;
} StartupInfoLive;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(StartupInfoLive)==0x44 && offsetof(StartupInfoLive,flags)==0x2c && offsetof(StartupInfoLive,showWindow)==0x30,"STARTUPINFOA x86");
#endif
typedef struct CrtEntryLiveState {
    void *user;
    uint32_t *minorVersion; /* 0x01266448 */
    uint32_t *majorVersion; /* 0x01266444 */
    uint32_t *combinedVersion; /* 0x01266440 */
    uint32_t *platform; /* 0x0126643C */
    char **commandLine; /* 0x01267AA4 */
    void **environment; /* 0x01266400 */
    uint32_t (*getVersion)(void *userData); /* GetVersion, IAT 0x0056F068 */
    int32_t (*heapInit)(void *userData,int32_t multithreaded); /* 0x005653EB */
    void (*startupError)(void *userData,int32_t code); /* 0x00563105 */
    void (*initMultibyte)(void *userData); /* 0x00566A03 */
    char *(*getCommandLine)(void *userData); /* GetCommandLineA, IAT 0x0056F0A8 */
    void *(*getEnvironment)(void *userData); /* 0x00567C9A */
    void (*initArgv)(void *userData); /* 0x00567A4D */
    void (*initEnvp)(void *userData); /* 0x00567994 */
    void (*initCrt)(void *userData); /* 0x005646C0 */
    void (*getStartupInfo)(void *userData,StartupInfoLive *info); /* GetStartupInfoA, IAT 0x0056F098 */
    char *(*winmainTail)(void *userData); /* 0x0056793C */
    void *(*moduleHandle)(void *userData,const char *name); /* GetModuleHandleA, IAT 0x0056F104 */
    int32_t (*winmain)(void *userData,void *instance,void *previous,char *commandTail,int32_t show); /* 0x00413ED0 */
    void (*exitNormal)(void *userData,int32_t status); /* 0x005646ED, normally nonreturning */
    int32_t (*exceptionFilter)(void *userData,uint32_t code,void *pointers); /* 0x005677B8 */
    void (*exitException)(void *userData,uint32_t code); /* 0x005646FE */
    /* Native scope 00570620 activates only after heap init; the binding must
       supply real EXCEPTION_POINTERS to filter, and perform global/local unwind.
       If exitNormal unexpectedly returns, use actual frame exception pointers,
       not synthesized ones. The native normal path is nonreturning. */
    void (*runStartupScope)(void *,void (*)(void *),int32_t (*)(void *,uint32_t,void *),void (*)(void *,uint32_t),void *);
    void *(*frameExceptionPointers)(void *,uint32_t *);
} CrtEntryLiveState;
void CrtEntryLive(const CrtEntryLiveState *c); /* 00562FEA */
