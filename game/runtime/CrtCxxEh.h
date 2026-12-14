#pragma once

#include <stdint.h>

#include "core/MemoryStrings.h"
#include "runtime/CrtUnwindState.h"

/* MSVC 6 C++ exception-handling data (magic 0x19930520). */
#define CrtEhExceptionCode UINT32_C(0xE06D7363)
#define CrtEhMagic UINT32_C(0x19930520)

typedef struct CrtEhTypeDescriptor {
    uintptr_t vftable;
    uint32_t spare;
    char name[1];
} CrtEhTypeDescriptor;

typedef struct CrtEhCatchableType {
    uint32_t properties;                       /* 1 simple, 4 virtual base */
    const CrtEhTypeDescriptor *type;
    CrtPmd thisDisplacement;           /* 0x08 */
    int32_t sizeOrOffset;                    /* 0x14 */
    void *copyFunction;                       /* 0x18 */
} CrtEhCatchableType;

typedef struct CrtEhCatchableTypeArray {
    int32_t count;
    const CrtEhCatchableType *types[1];
} CrtEhCatchableTypeArray;

typedef struct CrtEhRegistration CrtEhRegistration;
typedef struct CrtEhRecord CrtEhRecord;
typedef struct CrtEhFuncInfo CrtEhFuncInfo;

typedef uint32_t (*CrtEhForwardHandler)(CrtEhRecord *record,
    CrtEhRegistration *frame, void *context, void *dispatcher,
    const CrtEhFuncInfo *info, int32_t catchDepth,
    CrtEhRegistration *marker, uint32_t recursive);

typedef struct CrtEhThrowInfo {
    uint32_t attributes;
    void *unwindFunction;                     /* 0x04 */
    CrtEhForwardHandler forwardCompat; /* 0x08 */
    const CrtEhCatchableTypeArray *catchableTypes; /* 0x0C */
} CrtEhThrowInfo;

struct CrtEhRecord {                     /* EXCEPTION_RECORD prefix */
    uint32_t code;
    uint32_t flags;                             /* 0x04, 0x66 = unwinding */
    CrtEhRecord *nested;
    void *address;
    uint32_t parameterCount;                   /* 0x10 */
    uint32_t magic;                             /* 0x14 */
    void *object;                               /* 0x18 */
    const CrtEhThrowInfo *throwInfo;    /* 0x1C */
};

typedef struct CrtEhUnwindEntry {
    int32_t toState;
    void *action;
} CrtEhUnwindEntry;

typedef struct CrtEhHandlerType {
    uint32_t adjectives;                        /* 8 = reference */
    const CrtEhTypeDescriptor *type;
    int32_t catchObjectDisplacement;          /* 0x08 */
    void *handler;                              /* 0x0C */
} CrtEhHandlerType;

typedef struct CrtEhTryBlock {
    int32_t tryLow;
    int32_t tryHigh;
    int32_t catchHigh;
    int32_t catchCount;
    const CrtEhHandlerType *handlers;
} CrtEhTryBlock;

struct CrtEhFuncInfo {
    uint32_t magic;
    int32_t maxState;
    const CrtEhUnwindEntry *unwindMap;
    uint32_t tryBlockCount;
    const CrtEhTryBlock *tryBlocks;
};

struct CrtEhRegistration {               /* frame base is +0x0C */
    CrtEhRegistration *next;
    void *handler;
    int32_t state;
};

typedef struct CrtEhCatchGuard {
    CrtEhRegistration *next;
    void *handler;
    const CrtEhFuncInfo *info;          /* 0x08 */
    CrtEhRegistration *frame;           /* 0x0C */
    int32_t catchDepth;                       /* 0x10 */
} CrtEhCatchGuard;

/* Assembly helpers and globals bound by the host. */
/* A cell holding the installed terminate or inconsistency handler. */
typedef void (*CrtHandlerCell)(void);

typedef struct CrtEhHost {
    void *context;
    CrtEhRecord **currentException;                 /* 0x01266418 */
    void **currentContext;                                 /* 0x0126641C */
    void *const *seTranslator;                             /* 0x01266410 */
    CrtHandlerCell const *terminateHandler;         /* 0x01266414 */
    CrtHandlerCell const *inconsistencyHandler;     /* 0x00604C24 */
    void (*abort)(void *context);                           /* 0x005686F4 */
    void (*callSettingFrame)(void *context, void *funclet,
        CrtEhRegistration *frame, uint32_t code);    /* 0x005640A0 */
    void *(*callCatchBlock2)(void *context, CrtEhRegistration *frame,
        const CrtEhFuncInfo *info, void *handler, int32_t catchDepth,
        uint32_t code);                                     /* 0x0056158A */
    int32_t (*callSeTranslator)(void *context, CrtEhRecord *record,
        CrtEhRegistration *frame, void *exceptionContext, void *dispatcher,
        const CrtEhFuncInfo *info, int32_t catchDepth,
        CrtEhRegistration *marker);                  /* 0x00561603 */
    void (*unwindNestedFrames)(void *context, CrtEhRegistration *frame,
        CrtEhRecord *record);                        /* 0x00561505 */
    void (*jumpToContinuation)(void *context, void *target,
        CrtEhRegistration *frame);                   /* 0x005614C3 */
    void (*callMember0)(void *context, void *self, void *function);      /* 0x005614F7 */
    void (*callMember1)(void *context, void *self, void *function,
        uintptr_t argument);                                /* 0x005614F7 */
    void (*callMember2)(void *context, void *self, void *function,
        uintptr_t argument, uint32_t virtualBase);         /* 0x005614FE */
    int32_t (*rethrowFilter)(void *context, void *exceptionPointers);   /* 0x00563E1C */
    int32_t (*unwindFilter)(void *context, void *exceptionPointers);    /* 0x00563C7F */
} CrtEhHost;

/* The handler search, catch and unwind owners take the live contexts of
   CrtEhControlLive.h, CrtEhSearchLive.h and EhDispatchLive.h. */
